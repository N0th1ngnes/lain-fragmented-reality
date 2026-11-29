#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#else
#include <unistd.h>
#endif

#ifndef ARRAY_COUNT
#define ARRAY_COUNT(array) (sizeof(array) / sizeof((array)[0]))
#endif

#include "combat.h"
#include "echo_save.h"
#include "game.h"
#include "save.h"
#include "story.h"
#include "world.h"

static void cleanup_slot_files(unsigned int slot)
{
    char path[128];
    char backup_path[128];
    char temporary_path[128];

    assert(save_slot_path(slot, path, sizeof(path)));
    assert(save_build_aux_path(path, ".bak", backup_path, sizeof(backup_path)));
    assert(save_build_aux_path(path, ".tmp", temporary_path, sizeof(temporary_path)));

    remove(path);
    remove(backup_path);
    remove(temporary_path);
}

static void cleanup_all_slots(void)
{
    for (unsigned int i = 1; i <= SAVE_SLOT_COUNT; ++i) {
        cleanup_slot_files(i);
    }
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

static uint32_t level_to_experience(unsigned int level)
{
    static const uint32_t thresholds[] = {0U, 0U, 100U, 250U, 450U, 700U};
    if (level < ARRAY_COUNT(thresholds)) {
        return thresholds[level];
    }
    return 0;
}

static void make_game_state(GameState *game, const char *name, unsigned int level,
                            MapId map, int hp, int energy)
{
    const MapDefinition *map_def;

    assert(game_init(game));
    game->mode = GAME_MODE_EXPLORATION;
    (void)snprintf(game->persistent.player.name,
                   sizeof(game->persistent.player.name), "%s", name);
    game->persistent.player.level = level;
    game->persistent.player.experience = level_to_experience(level);
    game->persistent.player.current_hp = hp;
    game->persistent.player.current_energy = energy;
    game->persistent.world.current_map = map;
    map_def = world_get_map(map);
    assert(map_def != NULL);
    game->persistent.world.position = map_def->spawn;
}

static void test_save_load_multiple_slots(void)
{
    GameState original[SAVE_SLOT_COUNT];
    GameState loaded;
    char path[128];
    SaveResult result;

    cleanup_all_slots();

    for (unsigned int i = 0; i < SAVE_SLOT_COUNT; ++i) {
        char name[32];
        (void)snprintf(name, sizeof(name), "Player%u", i + 1);
        make_game_state(&original[i], name, i + 1,
                        (MapId)(MAP_RESIDENTIAL_DISTRICT + (i % MAP_COUNT)),
                        50 + (int)i * 10, 20 + (int)i * 5);

        assert(save_slot_path(i + 1, path, sizeof(path)));
        result = save_write(&original[i], path);
        assert(result == SAVE_RESULT_OK);
    }

    for (unsigned int i = 0; i < SAVE_SLOT_COUNT; ++i) {
        assert(game_init(&loaded));
        loaded.mode = GAME_MODE_EXPLORATION;

        assert(save_slot_path(i + 1, path, sizeof(path)));
        assert(save_load(&loaded, path) == SAVE_RESULT_OK);

        assert(persistent_equal(&loaded.persistent, &original[i].persistent));
    }

    cleanup_all_slots();
    puts("test_save_load_multiple_slots passed.");
}

static void test_overwrite_slot_independent(void)
{
    GameState original;
    GameState loaded;
    GameState overwrite;
    char path[128];

    cleanup_all_slots();

    make_game_state(&original, "Original", 2, MAP_ABANDONED_CITY, 80, 40);
    assert(save_slot_path(1, path, sizeof(path)));
    assert(save_write(&original, path) == SAVE_RESULT_OK);

    make_game_state(&overwrite, "Overwrite", 5, MAP_DISTORTED_REALITY, 100, 50);
    assert(save_write(&overwrite, path) == SAVE_RESULT_OK);

    assert(game_init(&loaded));
    loaded.mode = GAME_MODE_EXPLORATION;
    assert(save_load(&loaded, path) == SAVE_RESULT_OK);
    assert(persistent_equal(&loaded.persistent, &overwrite.persistent));

    assert(game_init(&loaded));
    loaded.mode = GAME_MODE_EXPLORATION;
    make_game_state(&loaded, "Slot2", 3, MAP_WIRED, 70, 35);
    assert(save_slot_path(2, path, sizeof(path)));
    assert(save_write(&loaded, path) == SAVE_RESULT_OK);

    assert(game_init(&loaded));
    loaded.mode = GAME_MODE_EXPLORATION;
    assert(save_slot_path(1, path, sizeof(path)));
    assert(save_load(&loaded, path) == SAVE_RESULT_OK);
    assert(persistent_equal(&loaded.persistent, &overwrite.persistent));

    assert(game_init(&loaded));
    loaded.mode = GAME_MODE_EXPLORATION;
    assert(save_slot_path(2, path, sizeof(path)));
    assert(save_load(&loaded, path) == SAVE_RESULT_OK);
    assert(strcmp(loaded.persistent.player.name, "Slot2") == 0);

    cleanup_all_slots();
    puts("test_overwrite_slot_independent passed.");
}

static bool test_file_exists(const char *path)
{
    FILE *file = fopen(path, "rb");
    if (file == NULL) {
        return false;
    }
    fclose(file);
    return true;
}

static void test_empty_slot_handling(void)
{
    GameState game;
    SaveSlotInfo info;
    char path[128];
    char backup_path[128];
    char temporary_path[128];

    cleanup_all_slots();

    for (unsigned int i = 1; i <= SAVE_SLOT_COUNT; ++i) {
        assert(save_get_slot_info(i, &info) == SAVE_RESULT_OK);
        assert(info.status == SAVE_SLOT_EMPTY);
    }

    assert(game_init(&game));
    game.mode = GAME_MODE_EXPLORATION;
    assert(save_slot_path(3, path, sizeof(path)));
    assert(save_build_aux_path(path, ".bak", backup_path, sizeof(backup_path)));
    assert(save_build_aux_path(path, ".tmp", temporary_path, sizeof(temporary_path)));
    printf("Testing empty slot load: path=%s, backup=%s, tmp=%s\n", path, backup_path, temporary_path);
    printf("Primary exists: %d, Backup exists: %d, Temp exists: %d\n",
           test_file_exists(path), test_file_exists(backup_path), test_file_exists(temporary_path));
    SaveResult result = save_load(&game, path);
    printf("save_load result: %d\n", result);
    assert(result == SAVE_RESULT_FILE_NOT_FOUND);

    cleanup_all_slots();
    puts("test_empty_slot_handling passed.");
}

static void test_corrupted_save_handling(void)
{
    GameState game;
    SaveSlotInfo info;
    char path[128];

    cleanup_all_slots();

    assert(game_init(&game));
    game.mode = GAME_MODE_EXPLORATION;
    assert(save_slot_path(1, path, sizeof(path)));
    assert(save_write(&game, path) == SAVE_RESULT_OK);

    FILE *f = fopen(path, "wb");
    assert(f != NULL);
    assert(fputs("SIGNATURE=LAIN_SAVE\nVERSION=1\nCORRUPTED\n", f) >= 0);
    assert(fclose(f) == 0);

    assert(game_init(&game));
    game.mode = GAME_MODE_EXPLORATION;
    assert(save_load(&game, path) == SAVE_RESULT_BACKUP_RECOVERY_FAILED);

    assert(save_get_slot_info(1, &info) == SAVE_RESULT_OK);
    assert(info.status == SAVE_SLOT_CORRUPTED);

    cleanup_all_slots();
    puts("test_corrupted_save_handling passed.");
}

static void test_backup_recovery_per_slot(void)
{
    GameState original;
    GameState loaded;
    char path[128];
    char backup_path[128];

    cleanup_all_slots();

    make_game_state(&original, "Original", 1, MAP_RESIDENTIAL_DISTRICT, 65, 20);
    assert(save_slot_path(1, path, sizeof(path)));
    assert(save_write(&original, path) == SAVE_RESULT_OK);

    original.persistent.player.current_hp = 77;
    assert(save_write(&original, path) == SAVE_RESULT_OK);

    assert(save_build_aux_path(path, ".bak", backup_path, sizeof(backup_path)));

    FILE *f = fopen(path, "wb");
    assert(f != NULL);
    assert(fputs("SIGNATURE=WRONG\n", f) >= 0);
    assert(fclose(f) == 0);

    assert(game_init(&loaded));
    loaded.mode = GAME_MODE_EXPLORATION;
    assert(save_load(&loaded, path) == SAVE_RESULT_OK);
    assert(loaded.persistent.player.current_hp == 65);

    assert(save_write(&original, path) == SAVE_RESULT_OK);
    assert(save_load(&loaded, path) == SAVE_RESULT_OK);
    assert(loaded.persistent.player.current_hp == 77);
    assert(remove(path) == 0);
    assert(save_load(&loaded, path) == SAVE_RESULT_OK);
    assert(loaded.persistent.player.current_hp == 65);

    f = fopen(backup_path, "wb");
    assert(f != NULL);
    assert(fputs("SIGNATURE=WRONG\n", f) >= 0);
    assert(fclose(f) == 0);

    assert(game_init(&loaded));
    loaded.mode = GAME_MODE_EXPLORATION;
    assert(save_load(&loaded, path) == SAVE_RESULT_BACKUP_RECOVERY_FAILED);
    assert(loaded.persistent.player.current_hp == 65);

    cleanup_all_slots();
    puts("test_backup_recovery_per_slot passed.");
}

static void test_delete_slot(void)
{
    GameState game;
    SaveSlotInfo info;
    char path[128];
    char backup_path[128];
    char temporary_path[128];

    cleanup_all_slots();

    assert(game_init(&game));
    game.mode = GAME_MODE_EXPLORATION;
    assert(save_slot_path(1, path, sizeof(path)));
    assert(save_write(&game, path) == SAVE_RESULT_OK);

    assert(save_get_slot_info(1, &info) == SAVE_RESULT_OK);
    assert(info.status == SAVE_SLOT_OCCUPIED);

    assert(save_delete_slot(1) == SAVE_RESULT_OK);

    assert(save_get_slot_info(1, &info) == SAVE_RESULT_OK);
    assert(info.status == SAVE_SLOT_EMPTY);

    assert(save_slot_path(1, path, sizeof(path)));
    assert(save_build_aux_path(path, ".bak", backup_path, sizeof(backup_path)));
    assert(save_build_aux_path(path, ".tmp", temporary_path, sizeof(temporary_path)));

    FILE *f = fopen(path, "rb");
    assert(f == NULL);
    f = fopen(backup_path, "rb");
    assert(f == NULL);
    f = fopen(temporary_path, "rb");
    assert(f == NULL);

    cleanup_all_slots();
    puts("test_delete_slot passed.");
}

static void test_delete_filesystem_error(void)
{
    GameState game;
    GameState loaded;
    char path[128];
    char backup_path[128];
    char temporary_path[128];

    cleanup_all_slots();
    make_game_state(&game, "Original", 1, MAP_RESIDENTIAL_DISTRICT, 65, 20);
    assert(save_slot_path(1, path, sizeof(path)));
    assert(save_build_aux_path(path, ".bak", backup_path, sizeof(backup_path)));
    assert(save_build_aux_path(path, ".tmp", temporary_path, sizeof(temporary_path)));
    assert(save_write(&game, path) == SAVE_RESULT_OK);
    game.persistent.player.current_hp = 77;
    assert(save_write(&game, path) == SAVE_RESULT_OK);

#ifdef _WIN32
    assert(_mkdir(temporary_path) == 0);
#else
    assert(mkdir(temporary_path, 0700) == 0);
#endif
    assert(save_delete_slot(1) == SAVE_RESULT_FILE_WRITE_ERROR);
    assert(save_validate_file(backup_path) == SAVE_RESULT_OK);
    assert(game_init(&loaded));
    assert(save_load(&loaded, path) == SAVE_RESULT_OK);
    assert(persistent_equal(&loaded.persistent, &game.persistent));
#ifdef _WIN32
    assert(_rmdir(temporary_path) == 0);

    // Windows refuses to remove a read-only file, after removing the backup.
    assert(_chmod(path, _S_IREAD) == 0);
    assert(save_delete_slot(1) == SAVE_RESULT_FILE_WRITE_ERROR);
    assert(save_validate_file(backup_path) == SAVE_RESULT_FILE_NOT_FOUND);
    assert(save_load(&loaded, path) == SAVE_RESULT_OK);
    assert(persistent_equal(&loaded.persistent, &game.persistent));
    assert(_chmod(path, _S_IREAD | _S_IWRITE) == 0);
#else
    assert(rmdir(temporary_path) == 0);
#endif
    assert(save_delete_slot(1) == SAVE_RESULT_OK);
    puts("test_delete_filesystem_error passed.");
}

static void test_delete_empty_slot(void)
{
    SaveSlotInfo info;

    cleanup_all_slots();

    assert(save_delete_slot(1) == SAVE_RESULT_FILE_NOT_FOUND);

    assert(save_get_slot_info(1, &info) == SAVE_RESULT_OK);
    assert(info.status == SAVE_SLOT_EMPTY);

    cleanup_all_slots();
    puts("test_delete_empty_slot passed.");
}

static void test_delete_preserves_other_slots(void)
{
    GameState game;
    GameState loaded;
    SaveSlotInfo info;
    char path[128];

    cleanup_all_slots();

    assert(game_init(&game));
    game.mode = GAME_MODE_EXPLORATION;
    make_game_state(&game, "Slot1", 1, MAP_RESIDENTIAL_DISTRICT, 65, 20);
    assert(save_slot_path(1, path, sizeof(path)));
    assert(save_write(&game, path) == SAVE_RESULT_OK);

    make_game_state(&game, "Slot2", 2, MAP_ABANDONED_CITY, 70, 30);
    assert(save_slot_path(2, path, sizeof(path)));
    assert(save_write(&game, path) == SAVE_RESULT_OK);

    assert(save_delete_slot(1) == SAVE_RESULT_OK);

    assert(save_get_slot_info(1, &info) == SAVE_RESULT_OK);
    assert(info.status == SAVE_SLOT_EMPTY);

    assert(save_get_slot_info(2, &info) == SAVE_RESULT_OK);
    assert(info.status == SAVE_SLOT_OCCUPIED);
    assert(strcmp(info.player_name, "Slot2") == 0);

    assert(game_init(&loaded));
    loaded.mode = GAME_MODE_EXPLORATION;
    assert(save_slot_path(2, path, sizeof(path)));
    assert(save_load(&loaded, path) == SAVE_RESULT_OK);
    assert(strcmp(loaded.persistent.player.name, "Slot2") == 0);

    cleanup_all_slots();
    puts("test_delete_preserves_other_slots passed.");
}

static void test_echo_save_shared_across_slots(void)
{
    GameState game;
    char path[128];

    cleanup_all_slots();

    assert(game_init(&game));
    game.mode = GAME_MODE_EXPLORATION;
    make_game_state(&game, "Player1", 1, MAP_RESIDENTIAL_DISTRICT, 65, 20);
    // Set echo memories directly (like test_echo_save.c does)
    game.echo.memories = ECHO_MEMORY_ARCHIVE_SEARCH;
    assert(echo_state_validate(&game.echo));

    assert(save_slot_path(1, path, sizeof(path)));
    assert(save_write(&game, path) == SAVE_RESULT_OK);

    assert(echo_save_write(&game.echo, "tests/echo_multi_slot_test.dat") == ECHO_RESULT_OK);

    assert(game_init(&game));
    game.mode = GAME_MODE_EXPLORATION;
    make_game_state(&game, "Player2", 2, MAP_ABANDONED_CITY, 80, 40);
    assert(save_slot_path(2, path, sizeof(path)));
    assert(save_write(&game, path) == SAVE_RESULT_OK);

    assert(echo_save_load(&game.echo, "tests/echo_multi_slot_test.dat") == ECHO_RESULT_OK);
    assert(save_slot_path(1, path, sizeof(path)));
    assert(save_load(&game, path) == SAVE_RESULT_OK);
    assert(game.echo.memories == ECHO_MEMORY_ARCHIVE_SEARCH);
    assert(strcmp(game.persistent.player.name, "Player1") == 0);

    assert(save_slot_path(2, path, sizeof(path)));
    assert(save_load(&game, path) == SAVE_RESULT_OK);
    assert(game.echo.memories == ECHO_MEMORY_ARCHIVE_SEARCH);
    assert(strcmp(game.persistent.player.name, "Player2") == 0);

    cleanup_all_slots();
    remove("tests/echo_multi_slot_test.dat");
    remove("tests/echo_multi_slot_test.bak");
    remove("tests/echo_multi_slot_test.tmp");
    puts("test_echo_save_shared_across_slots passed.");
}

static void test_echo_save_survives_normal_save_deletion(void)
{
    GameState game;
    char path[128];

    cleanup_all_slots();

    assert(game_init(&game));
    game.mode = GAME_MODE_EXPLORATION;
    make_game_state(&game, "Player1", 1, MAP_RESIDENTIAL_DISTRICT, 65, 20);
    // Set echo memories directly (like test_echo_save.c does)
    game.echo.memories = ECHO_MEMORY_ARCHIVE_SEARCH | ECHO_MEMORY_SIGNAL_REPAIRED;
    assert(echo_state_validate(&game.echo));

    assert(save_slot_path(1, path, sizeof(path)));
    assert(save_write(&game, path) == SAVE_RESULT_OK);
    assert(echo_save_write(&game.echo, "tests/echo_multi_slot_test.dat") == ECHO_RESULT_OK);

    assert(save_delete_slot(1) == SAVE_RESULT_OK);

    EchoState loaded_echo = {0};
    assert(echo_save_load(&loaded_echo, "tests/echo_multi_slot_test.dat") == ECHO_RESULT_OK);
    assert((loaded_echo.memories & ECHO_MEMORY_ARCHIVE_SEARCH) != 0);
    assert((loaded_echo.memories & ECHO_MEMORY_SIGNAL_REPAIRED) != 0);

    cleanup_all_slots();
    remove("tests/echo_multi_slot_test.dat");
    remove("tests/echo_multi_slot_test.bak");
    remove("tests/echo_multi_slot_test.tmp");
    puts("test_echo_save_survives_normal_save_deletion passed.");
}

static void test_failed_operations_preserve_state(void)
{
    GameState game;
    GameState before;
    char path[128];

    cleanup_all_slots();

    assert(game_init(&game));
    game.mode = GAME_MODE_EXPLORATION;
    make_game_state(&game, "Player", 3, MAP_WIRED, 85, 45);
    assert(save_slot_path(1, path, sizeof(path)));
    assert(save_write(&game, path) == SAVE_RESULT_OK);

    before = game;

    FILE *f = fopen(path, "wb");
    assert(f != NULL);
    assert(fputs("SIGNATURE=LAIN_SAVE\nVERSION=1\nPLAYER_NAME=Test\n", f) >= 0);
    assert(fclose(f) == 0);

    assert(save_load(&game, path) != SAVE_RESULT_OK);
    assert(persistent_equal(&game.persistent, &before.persistent));
    assert(game.mode == before.mode);

    cleanup_all_slots();
    puts("test_failed_operations_preserve_state passed.");
}

static void test_slot_info_recoverable(void)
{
    GameState game;
    SaveSlotInfo info;
    char path[128];
    char backup_path[128];

    cleanup_all_slots();

    assert(game_init(&game));
    game.mode = GAME_MODE_EXPLORATION;
    assert(save_slot_path(1, path, sizeof(path)));
    // First save - creates primary
    assert(save_write(&game, path) == SAVE_RESULT_OK);
    // Second save - creates backup from primary
    assert(save_write(&game, path) == SAVE_RESULT_OK);

    assert(save_build_aux_path(path, ".bak", backup_path, sizeof(backup_path)));

    FILE *f = fopen(path, "wb");
    assert(f != NULL);
    assert(fputs("SIGNATURE=WRONG\n", f) >= 0);
    assert(fclose(f) == 0);

    assert(save_get_slot_info(1, &info) == SAVE_RESULT_OK);
    assert(info.status == SAVE_SLOT_RECOVERABLE);
    assert(strcmp(info.player_name, "Wanderer") == 0);

    f = fopen(backup_path, "wb");
    assert(f != NULL);
    assert(fputs("SIGNATURE=WRONG\n", f) >= 0);
    assert(fclose(f) == 0);

    assert(save_get_slot_info(1, &info) == SAVE_RESULT_OK);
    assert(info.status == SAVE_SLOT_CORRUPTED);

    cleanup_all_slots();
    puts("test_slot_info_recoverable passed.");
}

static void test_save_during_combat_rejected(void)
{
    GameState game;
    char path[128];

    cleanup_all_slots();

    assert(game_init(&game));
    game.mode = GAME_MODE_COMBAT;
    assert(combat_start(&game.combat, ENEMY_STATIC_FRAGMENT) == COMBAT_RESULT_OK);

    assert(save_slot_path(1, path, sizeof(path)));
    assert(save_write(&game, path) == SAVE_RESULT_ACTIVE_COMBAT);

    assert(save_load(&game, path) == SAVE_RESULT_ACTIVE_COMBAT);

    cleanup_all_slots();
    puts("test_save_during_combat_rejected passed.");
}

int main(void)
{
    test_save_load_multiple_slots();
    test_overwrite_slot_independent();
    test_empty_slot_handling();
    test_corrupted_save_handling();
    test_backup_recovery_per_slot();
    test_delete_slot();
    test_delete_empty_slot();
    test_delete_filesystem_error();
    test_delete_preserves_other_slots();
    test_echo_save_shared_across_slots();
    test_echo_save_survives_normal_save_deletion();
    test_failed_operations_preserve_state();
    test_slot_info_recoverable();
    test_save_during_combat_rejected();

    puts("All multi-slot save tests passed.");
    return 0;
}