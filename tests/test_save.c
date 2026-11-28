#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "combat.h"
#include "game.h"
#include "save.h"
#include "story.h"
#include "world.h"

static const char *PRIMARY = "tests/save_test.sav";
static const char *BACKUP = "tests/save_test.bak";
static const char *TEMPORARY = "tests/save_test.tmp";

static void cleanup_files(void)
{
    remove(PRIMARY);
    remove(BACKUP);
    remove(TEMPORARY);
}

static bool persistent_equal(const PersistentState *left,
                             const PersistentState *right)
{
    if (strcmp(left->player.name, right->player.name) != 0 ||
        left->player.base_attributes.max_hp !=
            right->player.base_attributes.max_hp ||
        left->player.base_attributes.max_energy !=
            right->player.base_attributes.max_energy ||
        left->player.base_attributes.attack !=
            right->player.base_attributes.attack ||
        left->player.base_attributes.defense !=
            right->player.base_attributes.defense ||
        left->player.current_hp != right->player.current_hp ||
        left->player.current_energy != right->player.current_energy ||
        left->player.level != right->player.level ||
        left->player.experience != right->player.experience ||
        left->world.current_map != right->world.current_map ||
        left->world.position.x != right->world.position.x ||
        left->world.position.y != right->world.position.y ||
        left->inventory.slot_count != right->inventory.slot_count ||
        left->narrative.instability != right->narrative.instability ||
        left->narrative.story_flags != right->narrative.story_flags ||
        left->narrative.known_facts != right->narrative.known_facts) {
        return false;
    }
    for (size_t i = 0; i < WORLD_EVENT_COUNT; ++i) {
        if (left->world.triggered_events[i] !=
            right->world.triggered_events[i]) {
            return false;
        }
    }
    for (size_t i = 0; i < WORLD_OBJECT_COUNT; ++i) {
        if (left->world.discovered_objects[i] !=
                right->world.discovered_objects[i] ||
            left->world.interacted_objects[i] !=
                right->world.interacted_objects[i]) {
            return false;
        }
    }
    for (size_t i = 0; i < INVENTORY_SLOT_CAPACITY; ++i) {
        if (left->inventory.slots[i].item_id !=
                right->inventory.slots[i].item_id ||
            left->inventory.slots[i].quantity !=
                right->inventory.slots[i].quantity) {
            return false;
        }
    }
    for (size_t i = 0; i < EQUIPMENT_SLOT_COUNT; ++i) {
        if (left->equipment.item_ids[i] != right->equipment.item_ids[i]) {
            return false;
        }
    }
    for (size_t i = 0; i < QUEST_COUNT; ++i) {
        if (left->narrative.quests[i].status !=
                right->narrative.quests[i].status ||
            left->narrative.quests[i].completed_stage !=
                right->narrative.quests[i].completed_stage ||
            left->narrative.quests[i].reward_issued !=
                right->narrative.quests[i].reward_issued) {
            return false;
        }
    }
    return true;
}

static void write_text(const char *path, const char *text)
{
    FILE *file = fopen(path, "wb");

    assert(file != NULL);
    assert(fputs(text, file) >= 0);
    assert(fclose(file) == 0);
}

static void test_initial_save_load(void)
{
    GameState original;
    GameState loaded;
    PersistentState before;

    cleanup_files();
    assert(game_init(&original));
    original.mode = GAME_MODE_EXPLORATION;
    assert(save_write(&original, PRIMARY) == SAVE_RESULT_OK);
    assert(save_validate_file(PRIMARY) == SAVE_RESULT_OK);
    {
        FILE *saved_file = fopen(PRIMARY, "rb");

        assert(saved_file != NULL);
        assert(fclose(saved_file) == 0);
    }

    assert(game_init(&loaded));
    before = loaded.persistent;
    assert(save_load(&loaded, PRIMARY) == SAVE_RESULT_OK);
    assert(persistent_equal(&loaded.persistent,
                            &original.persistent));
    assert(loaded.combat.outcome == COMBAT_OUTCOME_NOT_STARTED);
    assert(before.world.current_map != loaded.persistent.world.current_map ||
           before.world.position.x == loaded.persistent.world.position.x);
}

static void test_progress_save_load(void)
{
    GameState original;
    GameState loaded;
    const MapDefinition *map;

    cleanup_files();
    assert(game_init(&original));
    original.mode = GAME_MODE_EXPLORATION;
    (void)snprintf(original.persistent.player.name,
                   sizeof(original.persistent.player.name), "Test Wanderer");
    original.persistent.player.base_attributes.max_hp = 125;
    original.persistent.player.base_attributes.max_energy = 60;
    original.persistent.player.base_attributes.attack = 14;
    original.persistent.player.base_attributes.defense = 8;
    original.persistent.player.current_hp = 90;
    original.persistent.player.current_energy = 45;
    original.persistent.player.level = 3;
    original.persistent.player.experience = 300;

    map = world_get_map(MAP_ABANDONED_CITY);
    assert(map != NULL);
    original.persistent.world.current_map = MAP_ABANDONED_CITY;
    original.persistent.world.position = (Position){3, 3};
    original.persistent.world.triggered_events[
        WORLD_EVENT_ABANDONED_ARRIVAL] = true;
    original.persistent.world.discovered_objects[
        WORLD_OBJECT_ABANDONED_TERMINAL] = true;
    original.persistent.world.interacted_objects[
        WORLD_OBJECT_ABANDONED_TERMINAL] = true;

    assert(inventory_add_item(&original.persistent.inventory,
                              ITEM_MEDICAL_KIT, 3) == INVENTORY_RESULT_OK);
    assert(inventory_add_item(&original.persistent.inventory,
                              ITEM_PROTECTIVE_JACKET, 1) ==
           INVENTORY_RESULT_OK);
    assert(inventory_equip_item(&original.persistent.inventory,
                                &original.persistent.equipment,
                                &original.persistent.player,
                                ITEM_PROTECTIVE_JACKET) ==
           INVENTORY_RESULT_OK);
    assert(story_start_quest(&original.persistent,
                             QUEST_LOST_MEMORY));
    assert(story_record_fact(&original.persistent,
                             STORY_FACT_ID_ABANDONED_ARRIVAL));
    original.persistent.narrative.instability = 68;
    original.persistent.narrative.story_flags =
        STORY_FLAG_ARCHIVE_SEARCH_ACCEPTED;

    assert(save_write(&original, PRIMARY) == SAVE_RESULT_OK);
    assert(game_init(&loaded));
    loaded.mode = GAME_MODE_EXPLORATION;
    assert(save_load(&loaded, PRIMARY) == SAVE_RESULT_OK);
    assert(persistent_equal(&loaded.persistent,
                            &original.persistent));
}

static void test_active_combat_and_transaction(void)
{
    GameState game;
    GameState before;
    PersistentState before_persistent;

    cleanup_files();
    assert(game_init(&game));
    game.mode = GAME_MODE_COMBAT;
    assert(combat_start(&game.combat, ENEMY_STATIC_FRAGMENT) ==
           COMBAT_RESULT_OK);
    assert(save_write(&game, PRIMARY) == SAVE_RESULT_ACTIVE_COMBAT);
    assert(game_init(&game));
    game.mode = GAME_MODE_EXPLORATION;
    assert(save_write(&game, PRIMARY) == SAVE_RESULT_OK);

    before = game;
    before_persistent = game.persistent;
    write_text(PRIMARY,
               "SIGNATURE=LAIN_SAVE\nVERSION=1\nBROKEN_FIELD=1\n");
    assert(save_load(&game, PRIMARY) ==
           SAVE_RESULT_BACKUP_RECOVERY_FAILED);
    assert(persistent_equal(&game.persistent, &before_persistent));
    assert(game.mode == before.mode);
}

static void test_invalid_load_cases(void)
{
    static const char *invalid[] = {
        "",
        "SIGNATURE=WRONG\n",
        "SIGNATURE=LAIN_SAVE\nVERSION=99\n",
        "SIGNATURE=LAIN_SAVE\nVERSION=1\nPLAYER_NAME=Test\n",
        "SIGNATURE=LAIN_SAVE\nVERSION=1\nSIGNATURE=LAIN_SAVE\n",
        "SIGNATURE=LAIN_SAVE\nVERSION=1\nUNKNOWN_FIELD=1\n",
        "SIGNATURE=LAIN_SAVE\nVERSION=1\nPLAYER_LEVEL=-1\n",
        "SIGNATURE=LAIN_SAVE\nVERSION=1\nSTORY_FLAGS=18446744073709551616\n"
    };
    GameState game;

    cleanup_files();
    for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
        PersistentState before;

        assert(game_init(&game));
        game.mode = GAME_MODE_EXPLORATION;
        before = game.persistent;
        write_text(PRIMARY, invalid[i]);
        assert(save_load(&game, PRIMARY) != SAVE_RESULT_OK);
        assert(persistent_equal(&game.persistent, &before));
    }

    write_text(PRIMARY,
               "SIGNATURE=LAIN_SAVE\nVERSION=1\n"
               "OVERLONG=AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"
               "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"
               "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"
               "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"
               "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"
               "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA\n");
    assert(save_load(&game, PRIMARY) ==
           SAVE_RESULT_BACKUP_RECOVERY_FAILED);
}

static void test_backup_recovery(void)
{
    GameState original;
    GameState loaded;

    cleanup_files();
    assert(game_init(&original));
    original.mode = GAME_MODE_EXPLORATION;
    assert(save_write(&original, PRIMARY) == SAVE_RESULT_OK);
    original.persistent.player.current_hp = 77;
    assert(save_write(&original, PRIMARY) == SAVE_RESULT_OK);

    write_text(PRIMARY, "SIGNATURE=WRONG\n");
    assert(game_init(&loaded));
    assert(save_load(&loaded, PRIMARY) == SAVE_RESULT_OK);
    assert(loaded.persistent.player.current_hp == 65);

    write_text(BACKUP, "SIGNATURE=WRONG\n");
    assert(save_load(&loaded, PRIMARY) ==
           SAVE_RESULT_BACKUP_RECOVERY_FAILED);
    assert(loaded.persistent.player.current_hp == 65);
}

static void test_active_combat_save_rejection(void)
{
    GameState game;
    GameState before;

    assert(game_init(&game));
    game.mode = GAME_MODE_COMBAT;
    assert(combat_start(&game.combat, ENEMY_STATIC_FRAGMENT) ==
           COMBAT_RESULT_OK);
    before = game;
    assert(save_load(&game, PRIMARY) == SAVE_RESULT_ACTIVE_COMBAT);
    assert(game.mode == before.mode);
    assert(game.combat.outcome == before.combat.outcome);
    assert(persistent_equal(&game.persistent, &before.persistent));
    cleanup_files();
}

int main(void)
{
    test_initial_save_load();
    test_progress_save_load();
    test_active_combat_and_transaction();
    test_invalid_load_cases();
    test_backup_recovery();
    test_active_combat_save_rejection();
    cleanup_files();
    puts("Save/load tests passed.");
    return 0;
}
