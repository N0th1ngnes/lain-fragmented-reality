#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "game.h"
#include "input.h"
#include "inventory.h"
#include "story.h"
#include "ui.h"
#include "world.h"

bool game_test_record_world_events(PersistentState *persistent,
                                   const WorldActionResult *result);

static const InputAction test_actions[] = {
    INPUT_ACTION_START_NEW_GAME,
    INPUT_ACTION_MOVE_UP,
    INPUT_ACTION_MOVE_RIGHT,
    INPUT_ACTION_MOVE_RIGHT,
    INPUT_ACTION_MOVE_RIGHT,
    INPUT_ACTION_MOVE_RIGHT,
    INPUT_ACTION_MOVE_RIGHT,
    INPUT_ACTION_MOVE_RIGHT,
    INPUT_ACTION_MOVE_RIGHT,
    INPUT_ACTION_MOVE_RIGHT,
    INPUT_ACTION_MOVE_DOWN,
    INPUT_ACTION_MOVE_DOWN,
    INPUT_ACTION_MOVE_DOWN,
    INPUT_ACTION_MOVE_DOWN,
    INPUT_ACTION_MOVE_RIGHT,
    INPUT_ACTION_OPEN_INVENTORY,
    INPUT_ACTION_USE_ITEM,
    INPUT_ACTION_OPEN_INVENTORY,
    INPUT_ACTION_PREVIOUS_SELECTION,
    INPUT_ACTION_USE_ITEM,
    INPUT_ACTION_RETURN_TO_MENU,
    INPUT_ACTION_OPEN_ABILITIES,
    INPUT_ACTION_USE_ABILITY,
    INPUT_ACTION_COMBAT_ATTACK,
    INPUT_ACTION_MOVE_LEFT,
    INPUT_ACTION_MOVE_RIGHT,
    INPUT_ACTION_EXIT
};

static size_t next_action;
static GameState *tested_game;
static const InputAction *active_actions = test_actions;
static size_t active_action_count =
    sizeof(test_actions) / sizeof(test_actions[0]);
static bool verify_original_flow = true;
static bool repair_combat_after_failed_encounter;
static bool verify_unclaimed_reward_mode;

static size_t item_quantity(ItemId id)
{
    size_t quantity = 0;

    assert(inventory_get_quantity(&tested_game->persistent.inventory, id,
                                  &quantity) ==
           INVENTORY_RESULT_OK);
    return quantity;
}

InputAction get_input(void)
{
    if (verify_unclaimed_reward_mode && next_action > 0) {
        assert(tested_game->mode == GAME_MODE_COMBAT);
        assert(tested_game->combat.outcome == COMBAT_OUTCOME_VICTORY);
        assert(!tested_game->combat.reward_claimed);
    }

    if (repair_combat_after_failed_encounter) {
        assert(tested_game->mode == GAME_MODE_EXPLORATION);
        assert(tested_game->persistent.world.current_map == MAP_WIRED);
        assert((tested_game->persistent.narrative.story_flags &
                STORY_FLAG_WIRED_PHANTOM_ENCOUNTER_STARTED) == 0);
        assert(tested_game->combat.outcome == COMBAT_OUTCOME_ACTIVE);
        assert(tested_game->combat.enemy.enemy_id == ENEMY_STATIC_FRAGMENT);
        tested_game->combat = (CombatState){0};
        repair_combat_after_failed_encounter = false;
    }

    if (next_action >= active_action_count) {
        fputs("Game loop requested more test input than expected.\n", stderr);
        exit(EXIT_FAILURE);
    }

    if (verify_original_flow) {
        switch (next_action) {
    case 0:
        assert(tested_game->mode == GAME_MODE_MAIN_MENU);
        break;
    case 15:
        assert(tested_game->mode == GAME_MODE_COMBAT);
        assert(tested_game->combat.enemy.enemy_id == ENEMY_STATIC_FRAGMENT);
        assert(tested_game->persistent.world.current_map == MAP_ABANDONED_CITY);
        assert(tested_game->persistent.world.triggered_events[
                   WORLD_EVENT_ABANDONED_ARRIVAL]);
        assert(!tested_game->combat.enemy_turn_pending);
        assert(tested_game->combat.enemy_turn_count == 0);
        break;
    case 16:
        assert(tested_game->mode == GAME_MODE_COMBAT_ITEMS);
        assert(tested_game->persistent.player.current_hp == 65);
        assert(item_quantity(ITEM_SMALL_MEDICAL_PACK) == 2);
        break;
    case 17:
        assert(tested_game->mode == GAME_MODE_COMBAT);
        assert(tested_game->persistent.player.current_hp == 88);
        assert(item_quantity(ITEM_SMALL_MEDICAL_PACK) == 1);
        assert(item_quantity(ITEM_ENERGY_DRINK) == 1);
        assert(tested_game->combat.enemy_turn_count == 1);
        assert(!tested_game->combat.enemy_turn_pending);
        break;
    case 18:
        assert(tested_game->mode == GAME_MODE_COMBAT_ITEMS);
        break;
    case 19:
        assert(tested_game->mode == GAME_MODE_COMBAT_ITEMS);
        assert(tested_game->combat.enemy_turn_count == 1);
        assert(tested_game->persistent.player.current_energy == 20);
        assert(item_quantity(ITEM_MEMORY_FRAGMENT) == 1);
        break;
    case 20:
        assert(tested_game->mode == GAME_MODE_COMBAT_ITEMS);
        assert(tested_game->combat.enemy_turn_count == 1);
        assert(!tested_game->combat.enemy_turn_pending);
        assert(tested_game->persistent.player.current_hp == 88);
        assert(tested_game->persistent.player.current_energy == 20);
        assert(item_quantity(ITEM_MEMORY_FRAGMENT) == 1);
        break;
    case 21:
        assert(tested_game->mode == GAME_MODE_COMBAT);
        assert(tested_game->combat.enemy_turn_count == 1);
        break;
    case 22:
        assert(tested_game->mode == GAME_MODE_COMBAT_ABILITIES);
        break;
    case 23:
        assert(tested_game->mode == GAME_MODE_COMBAT);
        assert(tested_game->combat.enemy.current_hp == 7);
        assert(tested_game->combat.enemy_turn_count == 2);
        assert(tested_game->persistent.player.current_energy == 12);
        break;
    case 24:
        assert(tested_game->mode == GAME_MODE_EXPLORATION);
        assert(tested_game->combat.outcome == COMBAT_OUTCOME_VICTORY);
        assert(tested_game->combat.reward_claimed);
        assert(!tested_game->combat.enemy_turn_pending);
        assert(tested_game->persistent.player.experience == 30);
        assert(tested_game->persistent.world.current_map == MAP_ABANDONED_CITY);
        assert(tested_game->persistent.world.position.x == 1);
        assert(tested_game->persistent.world.position.y == 5);
        break;
    case 25:
        assert(tested_game->mode == GAME_MODE_EXPLORATION);
        assert(tested_game->persistent.world.current_map ==
               MAP_RESIDENTIAL_DISTRICT);
        assert(tested_game->persistent.world.position.x == 10);
        assert(tested_game->persistent.world.position.y == 5);
        break;
    case 26:
        assert(tested_game->mode == GAME_MODE_EXPLORATION);
        assert(tested_game->persistent.world.current_map == MAP_ABANDONED_CITY);
        assert(tested_game->persistent.world.position.x == 1);
        assert(tested_game->persistent.world.position.y == 5);
        assert(tested_game->combat.outcome == COMBAT_OUTCOME_VICTORY);
        assert(tested_game->combat.enemy_turn_count == 2);
        break;
    default:
        break;
        }
    }

    return active_actions[next_action++];
}

static void run_script(GameState *game, const InputAction *actions,
                       size_t action_count)
{
    tested_game = game;
    active_actions = actions;
    active_action_count = action_count;
    next_action = 0;
    verify_original_flow = false;
    assert(game_run(game));
    assert(next_action == action_count);
}

static void test_story_combat_start_hook(void)
{
    GameState game;
    GameState before;

    assert(game_init(&game));
    assert(game_start_combat(&game, ENEMY_STATIC_FRAGMENT) ==
           COMBAT_RESULT_INVALID_ACTION);
    game.mode = GAME_MODE_EXPLORATION;
    before = game;
    assert(game_start_combat(&game, ENEMY_CYBERNETIC_LAIN) ==
           COMBAT_RESULT_INVALID_ACTION);
    assert(game.mode == before.mode);
    assert(game.combat.outcome == before.combat.outcome);
    assert(game.combat.enemy.enemy_id == before.combat.enemy.enemy_id);
    assert((game.persistent.narrative.story_flags &
            STORY_FLAG_FINAL_ENCOUNTER_STARTED) == 0);

    assert(game_start_combat(&game, ENEMY_STATIC_FRAGMENT) ==
           COMBAT_RESULT_OK);
    assert(game.mode == GAME_MODE_COMBAT);
    assert(game.combat.enemy.enemy_id == ENEMY_STATIC_FRAGMENT);
    assert(!game.combat.enemy_turn_pending);
    before = game;
    assert(game_start_combat(&game, ENEMY_STATIC_FRAGMENT) ==
           COMBAT_RESULT_INVALID_ACTION);
    assert(game.combat.outcome == before.combat.outcome);
    assert(game.combat.enemy.enemy_id == before.combat.enemy.enemy_id);
    assert(game.combat.enemy.current_hp == before.combat.enemy.current_hp);
    assert(game.combat.enemy_turn_pending ==
           before.combat.enemy_turn_pending);
}

static void test_combat_start_rejects_invalid_game_state(void)
{
    GameState game;
    GameState before;

    assert(game_init(&game));
    game.mode = GAME_MODE_EXPLORATION;
    game.persistent.player.current_hp = -1;
    before = game;

    assert(game_start_combat(&game, ENEMY_STATIC_FRAGMENT) ==
           COMBAT_RESULT_INVALID_STATE);
    assert(game.mode == before.mode);
    assert(game.combat.outcome == before.combat.outcome);
    assert(game.combat.enemy.enemy_id == before.combat.enemy.enemy_id);
}

static InputAction move_action(Direction direction)
{
    switch (direction) {
    case DIRECTION_NORTH:
        return INPUT_ACTION_MOVE_UP;
    case DIRECTION_EAST:
        return INPUT_ACTION_MOVE_RIGHT;
    case DIRECTION_SOUTH:
        return INPUT_ACTION_MOVE_DOWN;
    case DIRECTION_WEST:
        return INPUT_ACTION_MOVE_LEFT;
    }
    assert(false);
    return INPUT_ACTION_INVALID;
}

static void test_world_event_fact(MapId map, Position position,
                                  Direction direction, WorldEventId event_id,
                                  StoryFactId fact,
                                  EnemyId expected_enemy)
{
    InputAction actions[] = {move_action(direction), INPUT_ACTION_EXIT};
    GameState game;
    WorldState probe;
    WorldActionResult probe_result;

    assert(game_init(&game));
    game.mode = GAME_MODE_EXPLORATION;
    game.persistent.world.current_map = map;
    game.persistent.world.position = position;
    probe = game.persistent.world;
    probe_result = world_move(&probe, direction);
    assert(probe_result.status == WORLD_ACTION_MOVED);
    assert(probe_result.event_count == 1);
    assert(probe_result.event_ids[0] == event_id);

    run_script(&game, actions, sizeof(actions) / sizeof(actions[0]));
    assert((game.persistent.narrative.known_facts & (UINT64_C(1) << fact)) !=
           0);
    assert(game.persistent.narrative.quests[QUEST_LOST_MEMORY].status ==
           QUEST_STATUS_INACTIVE);
    assert(game.persistent.narrative.quests[QUEST_BROKEN_SIGNAL].status ==
           QUEST_STATUS_INACTIVE);
    assert(game.persistent.narrative.quests[QUEST_UNKNOWN_MESSAGE].status ==
           QUEST_STATUS_INACTIVE);
    if (event_id == WORLD_EVENT_WIRED_PULSE) {
        assert(game.persistent.narrative.instability ==
               STORY_INSTABILITY_WIRED_PULSE);
        assert((game.persistent.narrative.story_flags &
                STORY_FLAG_WIRED_PHANTOM_ENCOUNTER_STARTED) != 0);
    }
    if (expected_enemy == ENEMY_NONE) {
        assert(game.combat.outcome == COMBAT_OUTCOME_NOT_STARTED);
    } else {
        assert(game.combat.outcome == COMBAT_OUTCOME_ACTIVE);
        assert(game.combat.enemy.enemy_id == expected_enemy);
    }
}

static void test_multiple_world_events(void)
{
    GameState game;
    PersistentState persistent;
    WorldActionResult result = {
        .status = WORLD_ACTION_TRANSITIONED,
        .event_count = 2,
        .event_ids = {WORLD_EVENT_ABANDONED_ARRIVAL,
                      WORLD_EVENT_LABYRINTH_FRAGMENT}
    };

    assert(game_init(&game));
    persistent = game.persistent;
    assert(game_test_record_world_events(&persistent, &result));
    assert((persistent.narrative.known_facts &
            STORY_FACT_ABANDONED_ARRIVAL) != 0);
    assert((persistent.narrative.known_facts &
            STORY_FACT_LABYRINTH_FRAGMENT) != 0);
}

static void test_transition_event_ordering(void)
{
    const InputAction actions[] = {
        INPUT_ACTION_MOVE_RIGHT,
        INPUT_ACTION_EXIT
    };
    GameState game;

    assert(game_init(&game));
    game.mode = GAME_MODE_EXPLORATION;
    game.persistent.world.current_map = MAP_RESIDENTIAL_DISTRICT;
    game.persistent.world.position = (Position){10, 5};
    run_script(&game, actions, sizeof(actions) / sizeof(actions[0]));

    assert(game.persistent.world.current_map == MAP_ABANDONED_CITY);
    assert(game.persistent.world.position.x == 1);
    assert(game.persistent.world.position.y == 5);
    assert(game.persistent.world.triggered_events[
        WORLD_EVENT_ABANDONED_ARRIVAL]);
    assert((game.persistent.narrative.known_facts &
            STORY_FACT_ABANDONED_ARRIVAL) != 0);
    assert(game.combat.outcome == COMBAT_OUTCOME_ACTIVE);
    assert(game.combat.enemy.enemy_id == ENEMY_STATIC_FRAGMENT);
}

static void test_world_event_transaction_rollback(void)
{
    const InputAction actions[] = {
        INPUT_ACTION_MOVE_DOWN,
        INPUT_ACTION_EXIT
    };
    GameState game;

    assert(game_init(&game));
    game.mode = GAME_MODE_EXPLORATION;
    game.persistent.world.current_map = MAP_ABANDONED_CITY;
    game.persistent.world.position = (Position){1, 4};
    game.persistent.narrative.known_facts |= UINT64_C(1) << 63;
    run_script(&game, actions, sizeof(actions) / sizeof(actions[0]));

    assert(game.persistent.world.position.x == 1);
    assert(game.persistent.world.position.y == 4);
    assert(!game.persistent.world.triggered_events[
        WORLD_EVENT_ABANDONED_ARRIVAL]);
    assert((game.persistent.narrative.known_facts &
            STORY_FACT_ABANDONED_ARRIVAL) == 0);
}

static void test_encounter_start_transaction_rollback(void)
{
    const InputAction actions[] = {
        INPUT_ACTION_MOVE_DOWN,
        INPUT_ACTION_EXIT
    };
    GameState game;

    assert(game_init(&game));
    game.mode = GAME_MODE_EXPLORATION;
    game.persistent.world.current_map = MAP_ABANDONED_CITY;
    game.persistent.world.position = (Position){1, 4};
    game.combat.outcome = (CombatOutcome)(COMBAT_OUTCOME_ESCAPED + 1);
    run_script(&game, actions, sizeof(actions) / sizeof(actions[0]));

    assert(game.persistent.world.position.x == 1);
    assert(game.persistent.world.position.y == 4);
    assert(!game.persistent.world.triggered_events[
        WORLD_EVENT_ABANDONED_ARRIVAL]);
    assert((game.persistent.narrative.known_facts &
            STORY_FACT_ABANDONED_ARRIVAL) == 0);
}

static void claim_test_victory(GameState *game, EnemyId enemy_id)
{
    const InputAction actions[] = {
        INPUT_ACTION_CLAIM_COMBAT_REWARD,
        INPUT_ACTION_EXIT
    };

    assert(game_init(game));
    game->mode = GAME_MODE_EXPLORATION;
    assert(game_start_combat(game, enemy_id) == COMBAT_RESULT_OK);
    game->combat.outcome = COMBAT_OUTCOME_VICTORY;
    game->combat.enemy.current_hp = 0;
    run_script(game, actions, sizeof(actions) / sizeof(actions[0]));
    assert(game->combat.reward_claimed);
}

static void test_combat_victory_facts(void)
{
    const struct {
        EnemyId enemy_id;
        uint64_t fact;
    } victories[] = {
        {ENEMY_STATIC_FRAGMENT, STORY_FACT_STATIC_FRAGMENT_DEFEATED},
        {ENEMY_MEMORY_PARASITE, STORY_FACT_MEMORY_PARASITE_DEFEATED},
        {ENEMY_DISTORTED_HUMAN, STORY_FACT_DISTORTED_HUMAN_DEFEATED}
    };

    for (size_t i = 0; i < sizeof(victories) / sizeof(victories[0]); ++i) {
        GameState game;
        uint32_t experience;
        uint64_t facts;
        const InputAction repeated_claim[] = {
            INPUT_ACTION_CLAIM_COMBAT_REWARD,
            INPUT_ACTION_EXIT
        };

        claim_test_victory(&game, victories[i].enemy_id);
        assert((game.persistent.narrative.known_facts & victories[i].fact) !=
               0);
        experience = game.persistent.player.experience;
        facts = game.persistent.narrative.known_facts;

        game.mode = GAME_MODE_COMBAT;
        run_script(&game, repeated_claim,
                   sizeof(repeated_claim) / sizeof(repeated_claim[0]));
        assert(game.persistent.player.experience == experience);
        assert(game.persistent.narrative.known_facts == facts);
    }
}

static void test_failed_victory_claim_does_not_record_fact(void)
{
    const InputAction actions[] = {
        INPUT_ACTION_CLAIM_COMBAT_REWARD,
        INPUT_ACTION_EXIT
    };
    GameState game;

    assert(game_init(&game));
    game.mode = GAME_MODE_EXPLORATION;
    assert(game_start_combat(&game, ENEMY_STATIC_FRAGMENT) ==
           COMBAT_RESULT_OK);
    game.combat.outcome = COMBAT_OUTCOME_VICTORY;
    game.combat.enemy.current_hp = 0;
    game.persistent.player.level = combat_max_level();
    game.persistent.player.experience = UINT32_MAX - 1;
    run_script(&game, actions, sizeof(actions) / sizeof(actions[0]));

    assert(!game.combat.reward_claimed);
    assert((game.persistent.narrative.known_facts &
            STORY_FACT_STATIC_FRAGMENT_DEFEATED) == 0);
    assert(game.persistent.player.experience == UINT32_MAX - 1);
}

static void test_unclaimed_reward_cannot_return_to_exploration(void)
{
    const InputAction actions[] = {
        INPUT_ACTION_CLAIM_COMBAT_REWARD,
        INPUT_ACTION_RETURN_TO_MENU,
        INPUT_ACTION_EXIT
    };
    GameState game;

    assert(game_init(&game));
    game.mode = GAME_MODE_EXPLORATION;
    assert(game_start_combat(&game, ENEMY_STATIC_FRAGMENT) ==
           COMBAT_RESULT_OK);
    game.combat.outcome = COMBAT_OUTCOME_VICTORY;
    game.combat.enemy.current_hp = 0;
    game.persistent.player.level = combat_max_level();
    game.persistent.player.experience = UINT32_MAX - 1;
    tested_game = &game;
    active_actions = actions;
    active_action_count = sizeof(actions) / sizeof(actions[0]);
    next_action = 0;
    verify_original_flow = false;
    verify_unclaimed_reward_mode = true;

    assert(game_run(&game));

    verify_unclaimed_reward_mode = false;
    assert(next_action == sizeof(actions) / sizeof(actions[0]));
    assert(game.mode == GAME_MODE_EXIT);
    assert(game.combat.outcome == COMBAT_OUTCOME_VICTORY);
    assert(!game.combat.reward_claimed);
    assert(game.persistent.player.experience == UINT32_MAX - 1);
}

static void test_victory_fact_failure_rolls_back_reward(void)
{
    const InputAction actions[] = {
        INPUT_ACTION_CLAIM_COMBAT_REWARD,
        INPUT_ACTION_EXIT
    };
    GameState game;

    assert(game_init(&game));
    game.mode = GAME_MODE_EXPLORATION;
    assert(game_start_combat(&game, ENEMY_STATIC_FRAGMENT) ==
           COMBAT_RESULT_OK);
    game.combat.outcome = COMBAT_OUTCOME_VICTORY;
    game.combat.enemy.current_hp = 0;
    game.persistent.narrative.known_facts |= UINT64_C(1) << 63;
    run_script(&game, actions, sizeof(actions) / sizeof(actions[0]));

    assert(!game.combat.reward_claimed);
    assert(game.persistent.player.experience == 0);
    assert((game.persistent.narrative.known_facts &
            STORY_FACT_STATIC_FRAGMENT_DEFEATED) == 0);
}

static void test_escape_and_defeat_do_not_record_victory_facts(void)
{
    const InputAction escape_actions[] = {
        INPUT_ACTION_ESCAPE_COMBAT,
        INPUT_ACTION_EXIT
    };
    const InputAction exit_actions[] = {INPUT_ACTION_EXIT};
    GameState escaped;
    GameState defeated;

    assert(game_init(&escaped));
    escaped.mode = GAME_MODE_EXPLORATION;
    assert(game_start_combat(&escaped, ENEMY_STATIC_FRAGMENT) ==
           COMBAT_RESULT_OK);
    run_script(&escaped, escape_actions,
               sizeof(escape_actions) / sizeof(escape_actions[0]));
    assert(escaped.combat.outcome == COMBAT_OUTCOME_ESCAPED);
    assert((escaped.persistent.narrative.known_facts &
            STORY_FACT_STATIC_FRAGMENT_DEFEATED) == 0);

    assert(game_init(&defeated));
    defeated.mode = GAME_MODE_EXPLORATION;
    assert(game_start_combat(&defeated, ENEMY_MEMORY_PARASITE) ==
           COMBAT_RESULT_OK);
    defeated.combat.outcome = COMBAT_OUTCOME_DEFEAT;
    run_script(&defeated, exit_actions,
               sizeof(exit_actions) / sizeof(exit_actions[0]));
    assert(defeated.combat.outcome == COMBAT_OUTCOME_DEFEAT);
    assert((defeated.persistent.narrative.known_facts &
            STORY_FACT_MEMORY_PARASITE_DEFEATED) == 0);
}

static void test_failed_combat_action_does_not_record_victory_fact(void)
{
    const InputAction actions[] = {
        INPUT_ACTION_OPEN_ABILITIES,
        INPUT_ACTION_NEXT_SELECTION,
        INPUT_ACTION_NEXT_SELECTION,
        INPUT_ACTION_NEXT_SELECTION,
        INPUT_ACTION_NEXT_SELECTION,
        INPUT_ACTION_USE_ABILITY,
        INPUT_ACTION_EXIT
    };
    GameState game;

    assert(game_init(&game));
    game.mode = GAME_MODE_EXPLORATION;
    assert(game_start_combat(&game, ENEMY_STATIC_FRAGMENT) ==
           COMBAT_RESULT_OK);
    run_script(&game, actions, sizeof(actions) / sizeof(actions[0]));

    assert(game.combat.outcome == COMBAT_OUTCOME_ACTIVE);
    assert(!game.combat.enemy_turn_pending);
    assert((game.persistent.narrative.known_facts &
            STORY_FACT_STATIC_FRAGMENT_DEFEATED) == 0);
    assert(game.persistent.player.experience == 0);
}

static void set_wired_critical(GameState *game, uint8_t instability)
{
    assert(game_init(game));
    game->mode = GAME_MODE_EXPLORATION;
    game->persistent.world.current_map = MAP_WIRED;
    game->persistent.world.position = (Position){7, 6};
    game->persistent.narrative.instability = instability;
}

static void test_wired_phantom_conditions(void)
{
    const InputAction exit_action[] = {INPUT_ACTION_EXIT};
    GameState outside_wired;
    GameState below_critical;

    set_wired_critical(&outside_wired, 100);
    outside_wired.persistent.world.current_map = MAP_ABANDONED_CITY;
    outside_wired.persistent.world.position = (Position){1, 5};
    run_script(&outside_wired, exit_action, 1);
    assert(outside_wired.combat.outcome == COMBAT_OUTCOME_NOT_STARTED);
    assert((outside_wired.persistent.narrative.story_flags &
            STORY_FLAG_WIRED_PHANTOM_ENCOUNTER_STARTED) == 0);

    set_wired_critical(&below_critical, 74);
    run_script(&below_critical, exit_action, 1);
    assert(below_critical.combat.outcome == COMBAT_OUTCOME_NOT_STARTED);
    assert((below_critical.persistent.narrative.story_flags &
            STORY_FLAG_WIRED_PHANTOM_ENCOUNTER_STARTED) == 0);
}

static void test_wired_phantom_starts_on_entry_and_cannot_escape(void)
{
    const InputAction actions[] = {
        INPUT_ACTION_MOVE_RIGHT,
        INPUT_ACTION_ESCAPE_COMBAT,
        INPUT_ACTION_EXIT
    };
    GameState game;

    assert(game_init(&game));
    game.mode = GAME_MODE_EXPLORATION;
    game.persistent.world.current_map = MAP_DIGITAL_LABYRINTH;
    game.persistent.world.position = (Position){10, 4};
    game.persistent.narrative.instability = 75;
    run_script(&game, actions, sizeof(actions) / sizeof(actions[0]));

    assert(game.persistent.world.current_map == MAP_WIRED);
    assert(game.combat.enemy.enemy_id == ENEMY_WIRED_PHANTOM);
    assert(game.combat.outcome == COMBAT_OUTCOME_ACTIVE);
    assert((game.persistent.narrative.story_flags &
            STORY_FLAG_WIRED_PHANTOM_ENCOUNTER_STARTED) != 0);

    game.mode = GAME_MODE_EXPLORATION;
    game.combat.outcome = COMBAT_OUTCOME_DEFEAT;
    run_script(&game, (const InputAction[]){INPUT_ACTION_EXIT}, 1);
    assert(game.combat.outcome == COMBAT_OUTCOME_DEFEAT);
    assert(game.combat.enemy.enemy_id == ENEMY_WIRED_PHANTOM);
    assert((game.persistent.narrative.story_flags &
            STORY_FLAG_WIRED_PHANTOM_ENCOUNTER_STARTED) != 0);
}

static void test_wired_phantom_starts_after_critical_dialogue_choice(void)
{
    GameState game;

    set_wired_critical(&game, 70);
    assert(game_apply_dialogue_choice(
               &game, DIALOGUE_UNKNOWN_MESSAGE,
               DIALOGUE_CHOICE_DECRYPT_MESSAGE) == STORY_RESULT_OK);
    assert(game.persistent.narrative.instability == 85);
    assert((game.persistent.narrative.story_flags &
            STORY_FLAG_MESSAGE_DECODED) != 0);
    assert(game.mode == GAME_MODE_COMBAT);
    assert(game.combat.outcome == COMBAT_OUTCOME_ACTIVE);
    assert(game.combat.enemy.enemy_id == ENEMY_WIRED_PHANTOM);
    assert((game.persistent.narrative.story_flags &
            STORY_FLAG_WIRED_PHANTOM_ENCOUNTER_STARTED) != 0);
    game.mode = GAME_MODE_EXPLORATION;
    assert(game_apply_dialogue_choice(
               &game, DIALOGUE_UNKNOWN_MESSAGE,
               DIALOGUE_CHOICE_DECRYPT_MESSAGE) ==
           STORY_RESULT_CHOICE_UNAVAILABLE);
    assert(game.persistent.narrative.instability == 85);
    assert(game.combat.outcome == COMBAT_OUTCOME_ACTIVE);
}

static void test_wired_phantom_retries_after_initialization_failure(void)
{
    const InputAction actions[] = {
        INPUT_ACTION_INVALID,
        INPUT_ACTION_EXIT
    };
    GameState game;

    set_wired_critical(&game, 75);
    assert(game_start_combat(&game, ENEMY_STATIC_FRAGMENT) ==
           COMBAT_RESULT_OK);
    game.mode = GAME_MODE_EXPLORATION;
    repair_combat_after_failed_encounter = true;
    run_script(&game, actions, sizeof(actions) / sizeof(actions[0]));

    assert(game.mode == GAME_MODE_EXIT);
    assert(game.combat.outcome == COMBAT_OUTCOME_ACTIVE);
    assert(game.combat.enemy.enemy_id == ENEMY_WIRED_PHANTOM);
    assert((game.persistent.narrative.story_flags &
            STORY_FLAG_WIRED_PHANTOM_ENCOUNTER_STARTED) != 0);
}

int main(void)
{
    GameState game;

    test_story_combat_start_hook();
    test_combat_start_rejects_invalid_game_state();
    test_world_event_fact(MAP_ABANDONED_CITY, (Position){1, 4},
                          DIRECTION_SOUTH, WORLD_EVENT_ABANDONED_ARRIVAL,
                          STORY_FACT_ID_ABANDONED_ARRIVAL,
                          ENEMY_STATIC_FRAGMENT);
    test_world_event_fact(MAP_DIGITAL_LABYRINTH, (Position){7, 4},
                          DIRECTION_EAST, WORLD_EVENT_LABYRINTH_FRAGMENT,
                          STORY_FACT_ID_LABYRINTH_FRAGMENT,
                          ENEMY_MEMORY_PARASITE);
    test_world_event_fact(MAP_DISTORTED_REALITY, (Position){5, 7},
                          DIRECTION_NORTH, WORLD_EVENT_DISTORTED_MEMORY,
                          STORY_FACT_ID_DISTORTED_MEMORY,
                          ENEMY_DISTORTED_HUMAN);
    test_world_event_fact(MAP_WIRED, (Position){7, 6}, DIRECTION_SOUTH,
                          WORLD_EVENT_WIRED_PULSE,
                          STORY_FACT_ID_WIRED_PULSE, ENEMY_WIRED_PHANTOM);
    test_multiple_world_events();
    test_transition_event_ordering();
    test_world_event_transaction_rollback();
    test_encounter_start_transaction_rollback();
    test_combat_victory_facts();
    test_failed_victory_claim_does_not_record_fact();
    test_unclaimed_reward_cannot_return_to_exploration();
    test_victory_fact_failure_rolls_back_reward();
    test_escape_and_defeat_do_not_record_victory_facts();
    test_failed_combat_action_does_not_record_victory_fact();
    test_wired_phantom_conditions();
    test_wired_phantom_starts_on_entry_and_cannot_escape();
    test_wired_phantom_starts_after_critical_dialogue_choice();
    test_wired_phantom_retries_after_initialization_failure();

    assert(game_init(&game));
    tested_game = &game;
    active_actions = test_actions;
    active_action_count = sizeof(test_actions) / sizeof(test_actions[0]);
    next_action = 0;
    verify_original_flow = true;
    assert(game_run(&game));
    assert(next_action == active_action_count);
    assert(game.mode == GAME_MODE_EXIT);
    assert(game.combat.outcome == COMBAT_OUTCOME_VICTORY);
    assert(game.combat.reward_claimed);
    assert(game.combat.enemy_turn_count == 2);
    assert(game.persistent.world.triggered_events[
               WORLD_EVENT_ABANDONED_ARRIVAL]);
    assert((game.persistent.narrative.known_facts &
            STORY_FACT_STATIC_FRAGMENT_DEFEATED) != 0);

    puts("Game combat integration tests passed.");
    return 0;
}
