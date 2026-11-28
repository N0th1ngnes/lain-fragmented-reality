#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "input.h"
#include "story.h"
#include "world.h"

typedef enum {
    INPUT_SCRIPT_NONE,
    INPUT_SCRIPT_FINAL_VICTORY,
    INPUT_SCRIPT_FINAL_DEFEAT,
    INPUT_SCRIPT_FINAL_AFTER_MESSAGE_TURN_IN
} InputScript;

static InputScript active_script;
static size_t next_action;
static GameState *tested_game;

static bool record_fact(PersistentState *persistent, StoryFactId fact)
{
    return story_record_fact(persistent, fact);
}

static bool prepare_final_progress(GameState *game, bool archive_search,
                                   bool message_decoded,
                                   bool claim_message_reward,
                                   bool message_terminal_position)
{
    static const StoryFactId facts[] = {
        STORY_FACT_ID_ABANDONED_ARRIVAL,
        STORY_FACT_ID_STATIC_FRAGMENT_DEFEATED,
        STORY_FACT_ID_LABYRINTH_FRAGMENT,
        STORY_FACT_ID_MEMORY_PARASITE_DEFEATED,
        STORY_FACT_ID_WIRED_PULSE,
        STORY_FACT_ID_DISTORTED_MEMORY,
        STORY_FACT_ID_DISTORTED_HUMAN_DEFEATED
    };
    const MapDefinition *map;

    if (!game_init(game)) {
        return false;
    }

    game->mode = GAME_MODE_EXPLORATION;
    map = world_get_map(MAP_DISTORTED_REALITY);
    if (map == NULL) {
        return false;
    }
    game->persistent.world.current_map = MAP_DISTORTED_REALITY;
    game->persistent.world.position = message_terminal_position
                                         ? (Position){5, 7}
                                         : map->spawn;
    if (!world_state_validate(&game->persistent.world)) {
        return false;
    }

    for (size_t i = 0; i < sizeof(facts) / sizeof(facts[0]); ++i) {
        if (!record_fact(&game->persistent, facts[i])) {
            return false;
        }
    }

    if (archive_search) {
        if (story_apply_dialogue_choice(
                &game->persistent, DIALOGUE_ARCHIVE_TERMINAL,
                DIALOGUE_CHOICE_ACCEPT_ARCHIVE_SEARCH) != STORY_RESULT_OK ||
            !story_claim_quest_reward(&game->persistent,
                                      QUEST_LOST_MEMORY)) {
            return false;
        }
    } else if (story_apply_dialogue_choice(
                   &game->persistent, DIALOGUE_ARCHIVE_TERMINAL,
                   DIALOGUE_CHOICE_DELETE_ARCHIVE_TRACE) !=
               STORY_RESULT_OK) {
        return false;
    }

    if (story_apply_dialogue_choice(
            &game->persistent, DIALOGUE_RELAY_TERMINAL,
            DIALOGUE_CHOICE_RESTORE_RELAY) != STORY_RESULT_OK ||
        story_apply_dialogue_choice(
            &game->persistent, DIALOGUE_UNKNOWN_MESSAGE,
            message_decoded ? DIALOGUE_CHOICE_DECRYPT_MESSAGE
                            : DIALOGUE_CHOICE_PRESERVE_MESSAGE) !=
            STORY_RESULT_OK) {
        return false;
    }

    if (claim_message_reward &&
        !story_claim_quest_reward(&game->persistent,
                                  QUEST_UNKNOWN_MESSAGE)) {
        return false;
    }

    game->persistent.narrative.story_flags |=
        STORY_FLAG_WIRED_PHANTOM_ENCOUNTER_STARTED;
    if (story_mark_wired_phantom_defeated(&game->persistent) !=
        STORY_RESULT_OK) {
        return false;
    }

    return story_validate(&game->persistent.narrative);
}

InputAction get_input(void)
{
    switch (active_script) {
    case INPUT_SCRIPT_FINAL_VICTORY:
        assert(next_action == 0);
        assert(tested_game->mode == GAME_MODE_COMBAT);
        assert(tested_game->combat.enemy.enemy_id == ENEMY_CYBERNETIC_LAIN);
        tested_game->combat.enemy.current_hp = 1;
        ++next_action;
        return INPUT_ACTION_COMBAT_ATTACK;
    case INPUT_SCRIPT_FINAL_DEFEAT:
        if (next_action == 0) {
            assert(tested_game->mode == GAME_MODE_COMBAT);
            assert(tested_game->combat.enemy.enemy_id ==
                   ENEMY_CYBERNETIC_LAIN);
            ++next_action;
            return INPUT_ACTION_COMBAT_ATTACK;
        }
        assert(next_action == 1);
        assert(tested_game->mode == GAME_MODE_EXPLORATION);
        ++next_action;
        return INPUT_ACTION_EXIT;
    case INPUT_SCRIPT_FINAL_AFTER_MESSAGE_TURN_IN:
        if (next_action == 0) {
            QuestView view;

            assert(tested_game->mode == GAME_MODE_EXPLORATION);
            assert(story_get_quest_view(&tested_game->persistent,
                                        QUEST_UNKNOWN_MESSAGE, &view));
            assert(view.ready_to_complete);
            ++next_action;
            return INPUT_ACTION_INTERACT;
        }
        assert(next_action == 1);
        assert(tested_game->mode == GAME_MODE_COMBAT);
        assert(tested_game->combat.enemy.enemy_id == ENEMY_CYBERNETIC_LAIN);
        tested_game->combat.enemy.current_hp = 1;
        ++next_action;
        return INPUT_ACTION_COMBAT_ATTACK;
    case INPUT_SCRIPT_NONE:
        break;
    }

    fputs("Unexpected input request in ending test.\n", stderr);
    exit(EXIT_FAILURE);
}

static void test_final_gate_and_transactional_start(void)
{
    GameState game;
    GameState before;
    const MapDefinition *map;
    const MapDefinition *wired_map;

    assert(game_init(&game));
    game.mode = GAME_MODE_EXPLORATION;
    map = world_get_map(MAP_DISTORTED_REALITY);
    assert(map != NULL);
    game.persistent.world.current_map = MAP_DISTORTED_REALITY;
    game.persistent.world.position = map->spawn;
    assert(world_state_validate(&game.persistent.world));
    assert(!story_final_encounter_available(&game.persistent));
    before = game;
    assert(game_start_combat(&game, ENEMY_CYBERNETIC_LAIN) ==
           COMBAT_RESULT_INVALID_ACTION);
    assert(game.mode == before.mode);
    assert(game.combat.outcome == before.combat.outcome);
    assert(game.persistent.narrative.story_flags ==
           before.persistent.narrative.story_flags);
    assert(story_mark_final_encounter_started(&game.persistent) ==
           STORY_RESULT_PROGRESS_UNAVAILABLE);
    assert(story_complete_ending(&game.persistent) ==
           STORY_RESULT_PROGRESS_UNAVAILABLE);
    assert(game.persistent.narrative.story_flags ==
           before.persistent.narrative.story_flags);

    assert(prepare_final_progress(&game, true, true, true, false));
    assert(story_final_encounter_available(&game.persistent));
    wired_map = world_get_map(MAP_WIRED);
    assert(wired_map != NULL);
    game.persistent.world.current_map = MAP_WIRED;
    game.persistent.world.position = wired_map->spawn;
    assert(!story_final_encounter_available(&game.persistent));
    assert(game_start_combat(&game, ENEMY_CYBERNETIC_LAIN) ==
           COMBAT_RESULT_INVALID_ACTION);
    assert((game.persistent.narrative.story_flags &
            STORY_FLAG_FINAL_ENCOUNTER_STARTED) == 0);
    game.persistent.world.current_map = MAP_DISTORTED_REALITY;
    game.persistent.world.position = map->spawn;
    assert(story_final_encounter_available(&game.persistent));
    assert(game_start_combat(&game, ENEMY_CYBERNETIC_LAIN) ==
           COMBAT_RESULT_OK);
    assert(game.mode == GAME_MODE_COMBAT);
    assert(game.combat.enemy.enemy_id == ENEMY_CYBERNETIC_LAIN);
    assert((game.persistent.narrative.story_flags &
            STORY_FLAG_FINAL_ENCOUNTER_STARTED) != 0);
    assert(!story_final_encounter_available(&game.persistent));
    assert(combat_escape(&game.combat) == COMBAT_RESULT_CANNOT_ESCAPE);
    assert(story_complete_ending(&game.persistent) ==
           STORY_RESULT_PROGRESS_UNAVAILABLE);
    assert((game.persistent.narrative.story_flags &
            STORY_FLAG_ENDING_TRIGGERED) == 0);
    assert(story_mark_final_encounter_started(&game.persistent) ==
           STORY_RESULT_ALREADY_COMPLETED);

    before = game;
    game.mode = GAME_MODE_EXPLORATION;
    before.mode = GAME_MODE_EXPLORATION;
    assert(game_start_combat(&game, ENEMY_CYBERNETIC_LAIN) ==
           COMBAT_RESULT_INVALID_ACTION);
    assert(game.combat.outcome == before.combat.outcome);
    assert(game.combat.enemy.enemy_id == before.combat.enemy.enemy_id);
    assert(game.persistent.narrative.story_flags ==
           before.persistent.narrative.story_flags);
}

static void complete_ending(PersistentState *persistent,
                            StoryEndingView *view)
{
    assert(story_mark_final_encounter_started(persistent) ==
           STORY_RESULT_OK);
    assert(story_record_fact(
        persistent, STORY_FACT_ID_CYBERNETIC_LAIN_DEFEATED));
    assert(story_complete_ending(persistent) == STORY_RESULT_OK);
    assert(story_get_ending_view(persistent, view) == STORY_RESULT_OK);
}

static void test_ending_variations_and_exactly_once(void)
{
    GameState search_decode;
    GameState erase_preserve;
    StoryEndingView first_view;
    StoryEndingView second_view;
    uint64_t completed_flags;

    assert(prepare_final_progress(&search_decode, true, true, true, false));
    assert(prepare_final_progress(&erase_preserve, false, false, true, false));
    complete_ending(&search_decode.persistent, &first_view);
    complete_ending(&erase_preserve.persistent, &second_view);

    assert(strcmp(first_view.title, "The Last Unthreading") == 0);
    assert(strcmp(first_view.archive_reflection,
                  second_view.archive_reflection) != 0);
    assert(strcmp(first_view.message_reflection,
                  second_view.message_reflection) != 0);
    assert(strstr(first_view.phantom_reflection, "guardian") != NULL);
    assert(strstr(first_view.revelation, "second self") != NULL);
    assert(strstr(first_view.erasure, "erase yourself") != NULL);

    completed_flags = search_decode.persistent.narrative.story_flags;
    assert(story_complete_ending(&search_decode.persistent) ==
           STORY_RESULT_ALREADY_COMPLETED);
    assert(search_decode.persistent.narrative.story_flags == completed_flags);
}

static void test_victory_triggers_ending_after_reward_claim(void)
{
    const InputAction action[] = {INPUT_ACTION_COMBAT_ATTACK};
    GameState game;
    StoryEndingView view;

    assert(prepare_final_progress(&game, true, true, true, false));
    assert(game_start_combat(&game, ENEMY_CYBERNETIC_LAIN) ==
           COMBAT_RESULT_OK);
    tested_game = &game;
    active_script = INPUT_SCRIPT_FINAL_VICTORY;
    next_action = 0;
    assert(game_run(&game));

    assert(next_action == sizeof(action) / sizeof(action[0]));
    assert(game.mode == GAME_MODE_EXIT);
    assert(game.combat.outcome == COMBAT_OUTCOME_VICTORY);
    assert(game.combat.reward_claimed);
    assert((game.persistent.narrative.known_facts &
            STORY_FACT_CYBERNETIC_LAIN_DEFEATED) != 0);
    assert((game.persistent.narrative.story_flags &
            STORY_FLAG_ENDING_TRIGGERED) != 0);
    assert(story_get_ending_view(&game.persistent, &view) == STORY_RESULT_OK);
    assert(story_complete_ending(&game.persistent) ==
           STORY_RESULT_ALREADY_COMPLETED);
}

static void test_defeat_does_not_trigger_ending(void)
{
    GameState game;

    assert(prepare_final_progress(&game, true, true, true, false));
    assert(game_start_combat(&game, ENEMY_CYBERNETIC_LAIN) ==
           COMBAT_RESULT_OK);
    game.persistent.player.current_hp = 1;
    tested_game = &game;
    active_script = INPUT_SCRIPT_FINAL_DEFEAT;
    next_action = 0;
    assert(game_run(&game));

    assert(next_action == 2);
    assert(game.combat.outcome == COMBAT_OUTCOME_DEFEAT);
    assert(!game.combat.reward_claimed);
    assert((game.persistent.narrative.story_flags &
            STORY_FLAG_ENDING_TRIGGERED) == 0);
    assert((game.persistent.narrative.known_facts &
            STORY_FACT_CYBERNETIC_LAIN_DEFEATED) == 0);
}

static void test_message_turn_in_starts_final_encounter(void)
{
    GameState game;
    StoryEndingView view;

    assert(prepare_final_progress(&game, true, false, false, true));
    assert(!story_final_encounter_available(&game.persistent));
    tested_game = &game;
    active_script = INPUT_SCRIPT_FINAL_AFTER_MESSAGE_TURN_IN;
    next_action = 0;
    assert(game_run(&game));

    assert(next_action == 2);
    assert(game.mode == GAME_MODE_EXIT);
    assert(game.combat.enemy.enemy_id == ENEMY_CYBERNETIC_LAIN);
    assert(game.combat.reward_claimed);
    assert(game.persistent.narrative.quests[QUEST_UNKNOWN_MESSAGE].status ==
           QUEST_STATUS_COMPLETED);
    assert((game.persistent.narrative.story_flags &
            STORY_FLAG_FINAL_ENCOUNTER_STARTED) != 0);
    assert((game.persistent.narrative.story_flags &
            STORY_FLAG_ENDING_TRIGGERED) != 0);
    assert(story_get_ending_view(&game.persistent, &view) == STORY_RESULT_OK);
    assert(strstr(view.message_reflection, "unread") != NULL);
}

static void test_final_story_flag_validation(void)
{
    NarrativeState narrative;

    assert(story_initialize(&narrative));
    narrative.story_flags = STORY_FLAG_WIRED_PHANTOM_DEFEATED;
    assert(!story_validate(&narrative));
    assert(story_initialize(&narrative));
    narrative.story_flags = STORY_FLAG_FINAL_ENCOUNTER_STARTED;
    assert(!story_validate(&narrative));
    assert(story_initialize(&narrative));
    narrative.story_flags = STORY_FLAG_ENDING_TRIGGERED;
    assert(!story_validate(&narrative));
    assert(story_initialize(&narrative));
    narrative.known_facts = STORY_FACT_CYBERNETIC_LAIN_DEFEATED;
    assert(!story_validate(&narrative));
}

int main(void)
{
    test_final_gate_and_transactional_start();
    test_ending_variations_and_exactly_once();
    test_victory_triggers_ending_after_reward_claim();
    test_defeat_does_not_trigger_ending();
    test_message_turn_in_starts_final_encounter();
    test_final_story_flag_validation();

    puts("Final story integration tests passed.");
    return EXIT_SUCCESS;
}
