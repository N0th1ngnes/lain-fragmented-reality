#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "input.h"
#include "story.h"
#include "ui.h"
#include "world.h"

static const InputAction actions[] = {
    INPUT_ACTION_INTERACT,
    INPUT_ACTION_NEXT_SELECTION,
    INPUT_ACTION_PREVIOUS_SELECTION,
    INPUT_ACTION_USE_ABILITY,
    INPUT_ACTION_OPEN_QUEST_LOG,
    INPUT_ACTION_NEXT_SELECTION,
    INPUT_ACTION_PREVIOUS_SELECTION,
    INPUT_ACTION_RETURN_TO_MENU,
    INPUT_ACTION_INTERACT,
    INPUT_ACTION_USE_ABILITY,
    INPUT_ACTION_RETURN_TO_MENU,
    INPUT_ACTION_EXIT
};
static const InputAction delete_choice_actions[] = {
    INPUT_ACTION_INTERACT,
    INPUT_ACTION_NEXT_SELECTION,
    INPUT_ACTION_USE_ABILITY,
    INPUT_ACTION_EXIT
};

static size_t next_action;
static GameState *tested_game;
static PersistentState initial_state;
static PersistentState quest_log_state;
static PersistentState delete_choice_initial_state;
static bool testing_next_choice;

static bool attributes_equal(const BaseAttributes *left,
                             const BaseAttributes *right)
{
    return left->max_hp == right->max_hp &&
           left->max_energy == right->max_energy &&
           left->attack == right->attack &&
           left->defense == right->defense;
}

static bool persistent_states_equal(const PersistentState *left,
                                    const PersistentState *right)
{
    if (strcmp(left->player.name, right->player.name) != 0 ||
        !attributes_equal(&left->player.base_attributes,
                          &right->player.base_attributes) ||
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

InputAction get_input(void)
{
    if (testing_next_choice) {
        switch (next_action) {
        case 0:
            assert(tested_game->mode == GAME_MODE_EXPLORATION);
            assert(persistent_states_equal(
                &tested_game->persistent, &delete_choice_initial_state));
            break;
        case 1:
        case 2:
            assert(tested_game->mode == GAME_MODE_DIALOGUE);
            assert(persistent_states_equal(
                &tested_game->persistent, &delete_choice_initial_state));
            break;
        case 3:
            assert(tested_game->mode == GAME_MODE_EXPLORATION);
            assert((tested_game->persistent.narrative.story_flags &
                    STORY_FLAG_ARCHIVE_ERASED) != 0);
            assert((tested_game->persistent.narrative.story_flags &
                    STORY_FLAG_ARCHIVE_SEARCH_ACCEPTED) == 0);
            assert(tested_game->persistent.narrative.instability == 20);
            break;
        default:
            assert(false);
        }
        return delete_choice_actions[next_action++];
    }

    if (next_action >= sizeof(actions) / sizeof(actions[0])) {
        fputs("Game loop requested more test input than expected.\n", stderr);
        exit(EXIT_FAILURE);
    }

    switch (next_action) {
    case 0:
        assert(tested_game->mode == GAME_MODE_EXPLORATION);
        assert(persistent_states_equal(&tested_game->persistent,
                                       &initial_state));
        break;
    case 1:
    case 2:
        assert(tested_game->mode == GAME_MODE_DIALOGUE);
        assert(persistent_states_equal(&tested_game->persistent,
                                       &initial_state));
        break;
    case 3:
        assert(tested_game->mode == GAME_MODE_DIALOGUE);
        assert(persistent_states_equal(&tested_game->persistent,
                                       &initial_state));
        break;
    case 4:
        assert(tested_game->mode == GAME_MODE_EXPLORATION);
        assert((tested_game->persistent.narrative.story_flags &
                STORY_FLAG_ARCHIVE_SEARCH_ACCEPTED) != 0);
        assert(tested_game->persistent.narrative.instability == 5);
        assert(tested_game->persistent.narrative.quests[QUEST_LOST_MEMORY]
                   .status == QUEST_STATUS_ACTIVE);
        quest_log_state = tested_game->persistent;
        break;
    case 5:
    case 6:
    case 7:
        assert(tested_game->mode == GAME_MODE_QUEST_LOG);
        assert(persistent_states_equal(&tested_game->persistent,
                                       &quest_log_state));
        break;
    case 8:
        assert(tested_game->mode == GAME_MODE_EXPLORATION);
        assert(persistent_states_equal(&tested_game->persistent,
                                       &quest_log_state));
        break;
    case 9:
        assert(tested_game->mode == GAME_MODE_DIALOGUE);
        assert(persistent_states_equal(&tested_game->persistent,
                                       &quest_log_state));
        break;
    case 10:
        assert(tested_game->mode == GAME_MODE_DIALOGUE);
        assert(persistent_states_equal(&tested_game->persistent,
                                       &quest_log_state));
        break;
    case 11:
        assert(tested_game->mode == GAME_MODE_EXPLORATION);
        assert(persistent_states_equal(&tested_game->persistent,
                                       &quest_log_state));
        break;
    default:
        assert(false);
    }

    return actions[next_action++];
}

int main(void)
{
    GameState game;
    DialogueView dialogue_view;
    PersistentState before_screens;

    assert(game_init(&game));
    game.mode = GAME_MODE_EXPLORATION;
    game.persistent.world.current_map = MAP_ABANDONED_CITY;
    game.persistent.world.position = (Position){3, 3};
    assert(world_state_validate(&game.persistent.world));
    assert(story_get_dialogue_view(&game.persistent,
                                   DIALOGUE_ARCHIVE_TERMINAL,
                                   &dialogue_view) == STORY_RESULT_OK);
    assert(dialogue_view.choice_count == 2);

    before_screens = game.persistent;
    assert(ui_show_dialogue_screen(
               &game.persistent, &game.echo,
               DIALOGUE_ARCHIVE_TERMINAL,
               0, &dialogue_view) == STORY_RESULT_OK);
    ui_show_quest_log(&game.persistent, 0);
    assert(persistent_states_equal(&game.persistent,
                                   &before_screens));

    game.mode = GAME_MODE_DIALOGUE;
    {
        GameState before_failed_choice = game;

        assert(game_apply_dialogue_choice(
                   &game, DIALOGUE_RELAY_TERMINAL,
                   DIALOGUE_CHOICE_RESTORE_RELAY) ==
               STORY_RESULT_CHOICE_UNAVAILABLE);
        assert(game.mode == before_failed_choice.mode);
        assert(persistent_states_equal(&game.persistent,
                                       &before_failed_choice.persistent));
    }
    game.mode = GAME_MODE_EXPLORATION;
    initial_state = game.persistent;
    tested_game = &game;

    assert(game_run(&game));
    assert(next_action == sizeof(actions) / sizeof(actions[0]));
    assert(game.mode == GAME_MODE_EXIT);
    assert(game.persistent.world.position.x == 3);
    assert(game.persistent.world.position.y == 3);
    assert(!game.persistent.world.discovered_objects[
        WORLD_OBJECT_ABANDONED_TERMINAL]);
    assert(!game.persistent.world.interacted_objects[
        WORLD_OBJECT_ABANDONED_TERMINAL]);
    assert(game.persistent.narrative.quests[QUEST_LOST_MEMORY].status ==
           QUEST_STATUS_ACTIVE);

    assert(game_init(&game));
    game.mode = GAME_MODE_EXPLORATION;
    game.persistent.world.current_map = MAP_ABANDONED_CITY;
    game.persistent.world.position = (Position){3, 3};
    assert(world_state_validate(&game.persistent.world));
    delete_choice_initial_state = game.persistent;
    tested_game = &game;
    next_action = 0;
    testing_next_choice = true;
    assert(game_run(&game));
    assert(next_action ==
           sizeof(delete_choice_actions) / sizeof(delete_choice_actions[0]));
    assert(game.mode == GAME_MODE_EXIT);

    puts("Dialogue and quest UI tests passed.");
    return EXIT_SUCCESS;
}
