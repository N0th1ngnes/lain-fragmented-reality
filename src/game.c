// All functions and structures explained in corrisponding header file !!!

#include "game.h"
#include "echo_save.h"
#include "input.h"
#include "inventory.h"
#include "story.h"
#include "ui.h"
#include "world.h"

static void initialize_player(PlayerState *player)
{
    *player = (PlayerState){
        .name = "Wanderer",
        .base_attributes = {100, 50, 10, 5},
        .current_hp = 65,
        .current_energy = 20,
        .level = 1,
        .experience = 0};
}

static bool add_starting_items(InventoryState *inventory)
{
    return inventory_add_item(inventory, ITEM_SMALL_MEDICAL_PACK, 2) ==
               INVENTORY_RESULT_OK &&
           inventory_add_item(inventory, ITEM_ENERGY_DRINK, 1) ==
               INVENTORY_RESULT_OK &&
           inventory_add_item(inventory, ITEM_PROTECTIVE_JACKET, 1) ==
               INVENTORY_RESULT_OK &&
           inventory_add_item(inventory, ITEM_MEMORY_FRAGMENT, 1) ==
               INVENTORY_RESULT_OK;
}

static bool start_new_game(GameState *game)
{
    GameState candidate = {0};
    EchoState echo = game == NULL ? (EchoState){0} : game->echo;

    if (game == NULL)
    {
        return false;
    }
    candidate.echo = echo;
    candidate.mode = GAME_MODE_EXPLORATION;
    initialize_player(&candidate.persistent.player);
    if (!world_init(&candidate.persistent.world) ||
        !inventory_initialize(&candidate.persistent.inventory) ||
        !equipment_initialize(&candidate.persistent.equipment) ||
        !story_initialize(&candidate.persistent.narrative) ||
        !add_starting_items(&candidate.persistent.inventory))
    {
        return false;
    }

    *game = candidate;
    return true;
}

static bool direction_from_action(InputAction action, Direction *direction)
{
    switch (action)
    {
    case INPUT_ACTION_MOVE_UP:
        *direction = DIRECTION_NORTH;
        return true;
    case INPUT_ACTION_MOVE_RIGHT:
        *direction = DIRECTION_EAST;
        return true;
    case INPUT_ACTION_MOVE_DOWN:
        *direction = DIRECTION_SOUTH;
        return true;
    case INPUT_ACTION_MOVE_LEFT:
        *direction = DIRECTION_WEST;
        return true;
    default:
        return false;
    }
}

static bool initialize_game_state(GameState *game)
{
    GameState initial = {0};

    initial.mode = GAME_MODE_MAIN_MENU;
    initialize_player(&initial.persistent.player);
    if (!world_init(&initial.persistent.world) ||
        !inventory_initialize(&initial.persistent.inventory) ||
        !equipment_initialize(&initial.persistent.equipment) ||
        !story_initialize(&initial.persistent.narrative))
    {
        return false;
    }
#ifndef GAME_TESTING
    if (echo_save_load(&initial.echo, ECHO_FILE_PATH) != ECHO_RESULT_OK)
    {
        initial.echo = (EchoState){0};
    }
#endif

    *game = initial;
    return true;
}

static bool game_state_candidate_valid(const GameState *game)
{
    if (game == NULL)
    {
        return false;
    }

    switch (game->mode)
    {
    case GAME_MODE_MAIN_MENU:
    case GAME_MODE_EXPLORATION:
    case GAME_MODE_INVENTORY:
    case GAME_MODE_EQUIPMENT:
    case GAME_MODE_COMBAT:
    case GAME_MODE_COMBAT_ABILITIES:
    case GAME_MODE_COMBAT_ITEMS:
    case GAME_MODE_EXIT:
    case GAME_MODE_DIALOGUE:
    case GAME_MODE_QUEST_LOG:
    case GAME_MODE_SAVE_LOAD:
        break;
    default:
        return false;
    }

    return world_state_validate(&game->persistent.world) &&
           inventory_validate(&game->persistent.inventory) &&
           equipment_validate(&game->persistent.equipment) &&
           combat_validate_player_state(&game->persistent.player,
                                        &game->persistent.equipment) &&
           story_validate(&game->persistent.narrative) &&
           combat_validate(&game->combat);
}

CombatResult game_start_combat(GameState *game, EnemyId enemy_id)
{
    GameState candidate;
    CombatResult result;

    if (game == NULL)
    {
        return COMBAT_RESULT_INVALID_ARGUMENT;
    }
    if (game->mode != GAME_MODE_EXPLORATION)
    {
        return COMBAT_RESULT_INVALID_ACTION;
    }
    if (!game_state_candidate_valid(game))
    {
        return COMBAT_RESULT_INVALID_STATE;
    }

    if (enemy_id == ENEMY_CYBERNETIC_LAIN)
    {
        if (!story_final_encounter_available(&game->persistent))
        {
            return COMBAT_RESULT_INVALID_ACTION;
        }

        candidate = *game;
        result = combat_start(&candidate.combat, enemy_id);
        if (result != COMBAT_RESULT_OK)
        {
            return result;
        }
        candidate.mode = GAME_MODE_COMBAT;
        if (story_mark_final_encounter_started(&candidate.persistent) !=
                STORY_RESULT_OK ||
            !game_state_candidate_valid(&candidate))
        {
            return COMBAT_RESULT_INVALID_STATE;
        }

        *game = candidate;
        return COMBAT_RESULT_OK;
    }

    result = combat_start(&game->combat, enemy_id);
    if (result == COMBAT_RESULT_OK)
    {
        game->mode = GAME_MODE_COMBAT;
    }
    return result;
}

static bool wired_phantom_conditions_met(const GameState *game)
{
    return game != NULL && game->mode == GAME_MODE_EXPLORATION &&
           game->persistent.world.current_map == MAP_WIRED &&
           story_glitch_band(&game->persistent.narrative) ==
               GLITCH_BAND_CRITICAL &&
           (game->persistent.narrative.story_flags &
            STORY_FLAG_WIRED_PHANTOM_ENCOUNTER_STARTED) == 0;
}

static CombatResult try_start_wired_phantom(GameState *game)
{
    GameState candidate;
    CombatResult result;

    if (game == NULL)
    {
        return COMBAT_RESULT_INVALID_ARGUMENT;
    }
    if (!wired_phantom_conditions_met(game))
    {
        return COMBAT_RESULT_OK;
    }

    candidate = *game;
    result = game_start_combat(&candidate, ENEMY_WIRED_PHANTOM);
    if (result != COMBAT_RESULT_OK)
    {
        return result;
    }

    if (story_mark_wired_phantom_encounter_started(
            &candidate.persistent) != STORY_RESULT_OK)
    {
        return COMBAT_RESULT_INVALID_STATE;
    }
    if (!game_state_candidate_valid(&candidate))
    {
        return COMBAT_RESULT_INVALID_STATE;
    }

    *game = candidate;
    return COMBAT_RESULT_OK;
}

static CombatResult try_start_final_encounter(GameState *game)
{
    GameState candidate;
    CombatResult result;

    if (game == NULL)
    {
        return COMBAT_RESULT_INVALID_ARGUMENT;
    }
    if (game->mode != GAME_MODE_EXPLORATION ||
        !story_final_encounter_available(&game->persistent))
    {
        return COMBAT_RESULT_OK;
    }

    candidate = *game;
    result = game_start_combat(&candidate, ENEMY_CYBERNETIC_LAIN);
    if (result != COMBAT_RESULT_OK)
    {
        return result;
    }

    *game = candidate;
    return COMBAT_RESULT_OK;
}

static CombatResult try_start_story_encounter(GameState *game)
{
    CombatResult result = try_start_wired_phantom(game);

    if (result != COMBAT_RESULT_OK || game->mode != GAME_MODE_EXPLORATION)
    {
        return result;
    }
    return try_start_final_encounter(game);
}

StoryResult game_apply_dialogue_choice(GameState *game, DialogueId dialogue,
                                       DialogueChoiceId choice)
{
    GameState candidate;
    StoryResult story_result;
    CombatResult combat_result;

    if (game == NULL)
    {
        return STORY_RESULT_INVALID_ARGUMENT;
    }
    if (game->mode != GAME_MODE_EXPLORATION &&
        game->mode != GAME_MODE_DIALOGUE)
    {
        return STORY_RESULT_INVALID_STATE;
    }

    candidate = *game;
    story_result = story_apply_dialogue_choice(
        &candidate.persistent, dialogue, choice);
    if (story_result != STORY_RESULT_OK)
    {
        return story_result;
    }
    candidate.mode = GAME_MODE_EXPLORATION;
    if (!game_state_candidate_valid(&candidate))
    {
        return STORY_RESULT_TRANSACTION_FAILED;
    }
    if (echo_capture_narrative(&candidate.echo,
                               &candidate.persistent.narrative))
    {
#ifndef GAME_TESTING
        EchoResult echo_result =
            echo_save_write(&candidate.echo, ECHO_FILE_PATH);
        if (echo_result != ECHO_RESULT_OK)
        {
            ui_show_echo_result(echo_result);
        }
#endif
    }

    *game = candidate;
    combat_result = try_start_story_encounter(game);
    if (combat_result != COMBAT_RESULT_OK)
    {
        ui_show_combat_action_result(combat_result);
    }
    return STORY_RESULT_OK;
}

static bool move_inventory_selection(const InventoryState *inventory,
                                     size_t *selection, bool forward)
{
    if (inventory == NULL || selection == NULL ||
        !inventory_validate(inventory) ||
        *selection >= inventory->slot_count)
    {
        return false;
    }

    if (inventory->slot_count == 0)
    {
        return false;
    }

    if (forward)
    {
        *selection = *selection == inventory->slot_count - 1
                         ? 0
                         : *selection + 1;
    }
    else if (*selection == 0)
    {
        *selection = inventory->slot_count - 1;
    }
    else
    {
        --*selection;
    }
    return true;
}

static bool move_selection(size_t *selection, size_t count, bool forward)
{
    if (selection == NULL || count == 0 || *selection >= count)
    {
        return false;
    }

    if (forward)
    {
        *selection = *selection == count - 1 ? 0 : *selection + 1;
    }
    else if (*selection == 0)
    {
        *selection = count - 1;
    }
    else
    {
        --*selection;
    }
    return true;
}

static InventoryResult get_selected_inventory_item(
    const InventoryState *inventory, size_t selection, ItemId *item_id)
{
    if (inventory == NULL || item_id == NULL)
    {
        return INVENTORY_RESULT_INVALID_ARGUMENT;
    }
    if (!inventory_validate(inventory))
    {
        return INVENTORY_RESULT_INVALID_STATE;
    }
    if (selection >= inventory->slot_count)
    {
        return INVENTORY_RESULT_ITEM_NOT_FOUND;
    }

    *item_id = inventory->slots[selection].item_id;
    return INVENTORY_RESULT_OK;
}

static StoryFactId story_fact_for_enemy(EnemyId enemy_id)
{
    switch (enemy_id)
    {
    case ENEMY_STATIC_FRAGMENT:
        return STORY_FACT_ID_STATIC_FRAGMENT_DEFEATED;
    case ENEMY_MEMORY_PARASITE:
        return STORY_FACT_ID_MEMORY_PARASITE_DEFEATED;
    case ENEMY_DISTORTED_HUMAN:
        return STORY_FACT_ID_DISTORTED_HUMAN_DEFEATED;
    default:
        return STORY_FACT_ID_INVALID;
    }
}

static void claim_combat_reward(GameState *game)
{
    GameState candidate = *game;
    const EnemyDefinition *enemy =
        combat_get_enemy_definition(candidate.combat.enemy.enemy_id);
    StoryEndingView ending_view;
    StoryFactId fact;
    unsigned int levels_gained = 0;
    CombatResult result;
    StoryResult story_result;
    bool show_ending = false;

    if (enemy == NULL)
    {
        ui_show_combat_action_result(COMBAT_RESULT_INVALID_STATE);
        return;
    }

    result = combat_claim_victory_reward(
        &candidate.combat, &candidate.persistent.player,
        &candidate.persistent.equipment, &levels_gained);
    if (result != COMBAT_RESULT_OK)
    {
        ui_show_combat_action_result(result);
        return;
    }

    fact = story_fact_for_enemy(candidate.combat.enemy.enemy_id);
    if ((fact != STORY_FACT_ID_INVALID &&
         !story_record_fact(&candidate.persistent, fact)))
    {
        ui_show_combat_action_result(COMBAT_RESULT_INVALID_STATE);
        return;
    }

    if (candidate.combat.enemy.enemy_id == ENEMY_WIRED_PHANTOM)
    {
        story_result = story_mark_wired_phantom_defeated(
            &candidate.persistent);
        if (story_result != STORY_RESULT_OK)
        {
            ui_show_dialogue_action_result(story_result,
                                           DIALOGUE_CHOICE_NONE);
            return;
        }
    }
    else if (candidate.combat.enemy.enemy_id == ENEMY_CYBERNETIC_LAIN)
    {
        if (!story_record_fact(
                &candidate.persistent,
                STORY_FACT_ID_CYBERNETIC_LAIN_DEFEATED))
        {
            ui_show_combat_action_result(COMBAT_RESULT_INVALID_STATE);
            return;
        }
        story_result = story_complete_ending(&candidate.persistent);
        if (story_result != STORY_RESULT_OK)
        {
            ui_show_dialogue_action_result(story_result,
                                           DIALOGUE_CHOICE_NONE);
            return;
        }
        story_result = story_get_ending_view(&candidate.persistent,
                                             &ending_view);
        if (story_result != STORY_RESULT_OK)
        {
            ui_show_dialogue_action_result(story_result,
                                           DIALOGUE_CHOICE_NONE);
            return;
        }
        show_ending = true;
    }

    candidate.mode = show_ending ? GAME_MODE_EXIT
                                 : GAME_MODE_EXPLORATION;
    if (!game_state_candidate_valid(&candidate))
    {
        ui_show_combat_action_result(COMBAT_RESULT_INVALID_STATE);
        return;
    }
    if (echo_capture_narrative(&candidate.echo,
                               &candidate.persistent.narrative))
    {
#ifndef GAME_TESTING
        EchoResult echo_result =
            echo_save_write(&candidate.echo, ECHO_FILE_PATH);
        if (echo_result != ECHO_RESULT_OK)
        {
            ui_show_echo_result(echo_result);
        }
#endif
    }

    *game = candidate;
    ui_show_combat_reward(enemy->experience_reward, levels_gained);
    if (show_ending)
    {
        ui_show_ending(&ending_view);
    }
}

static void finish_combat_outcome(GameState *game)
{
    if (game->combat.outcome == COMBAT_OUTCOME_ACTIVE)
    {
        game->mode = GAME_MODE_COMBAT;
        return;
    }

    if (game->combat.outcome == COMBAT_OUTCOME_VICTORY)
    {
        claim_combat_reward(game);
        if (game->mode == GAME_MODE_EXIT)
        {
            return;
        }
    }
    ui_show_combat_screen(game);
    if (game->combat.outcome != COMBAT_OUTCOME_VICTORY ||
        game->combat.reward_claimed)
    {
        if (game->mode != GAME_MODE_EXIT)
        {
            game->mode = GAME_MODE_EXPLORATION;
        }
    }
}

static void commit_combat_action(GameState *game,
                                 CombatState *combat_candidate,
                                 PlayerState *player_candidate,
                                 InventoryState *inventory_candidate)
{
    CombatResult result = COMBAT_RESULT_OK;

    if (combat_candidate->enemy_turn_pending)
    {
        result = combat_enemy_turn(combat_candidate, player_candidate,
                                   &game->persistent.equipment);
    }
    if (result != COMBAT_RESULT_OK)
    {
        ui_show_combat_action_result(result);
        return;
    }

    game->combat = *combat_candidate;
    game->persistent.player = *player_candidate;
    game->persistent.inventory = *inventory_candidate;
    ui_show_combat_action_result(COMBAT_RESULT_OK);
    finish_combat_outcome(game);
}

static void handle_combat_attack(GameState *game)
{
    CombatState combat_candidate = game->combat;
    PlayerState player_candidate = game->persistent.player;
    InventoryState inventory_candidate = game->persistent.inventory;
    CombatResult result = combat_player_attack(
        &combat_candidate, &player_candidate,
        &game->persistent.equipment);

    if (result != COMBAT_RESULT_OK)
    {
        ui_show_combat_action_result(result);
        return;
    }
    commit_combat_action(game, &combat_candidate, &player_candidate,
                         &inventory_candidate);
}

static void handle_combat_ability(GameState *game, size_t selection)
{
    CombatState combat_candidate = game->combat;
    PlayerState player_candidate = game->persistent.player;
    InventoryState inventory_candidate = game->persistent.inventory;
    CombatResult result;

    if (selection >= ABILITY_COUNT - 1)
    {
        ui_show_combat_action_result(COMBAT_RESULT_INVALID_ABILITY);
        return;
    }
    result = combat_use_ability(
        &combat_candidate, &player_candidate, &game->persistent.equipment,
        (AbilityId)(selection + 1));
    if (result != COMBAT_RESULT_OK)
    {
        ui_show_combat_action_result(result);
        return;
    }
    commit_combat_action(game, &combat_candidate, &player_candidate,
                         &inventory_candidate);
}

static void handle_combat_item(GameState *game, size_t selection)
{
    CombatState combat_candidate = game->combat;
    PlayerState player_candidate = game->persistent.player;
    InventoryState inventory_candidate = game->persistent.inventory;
    ItemId item_id;
    InventoryResult inventory_result;
    CombatResult combat_result;

    inventory_result = get_selected_inventory_item(
        &inventory_candidate, selection, &item_id);
    if (inventory_result != INVENTORY_RESULT_OK)
    {
        ui_show_inventory_result(inventory_result);
        return;
    }
    inventory_result = inventory_use_consumable(
        &inventory_candidate, &game->persistent.equipment,
        &player_candidate, item_id);
    if (inventory_result != INVENTORY_RESULT_OK)
    {
        ui_show_inventory_result(inventory_result);
        return;
    }
    combat_result = combat_register_successful_player_action(
        &combat_candidate, &player_candidate,
        &game->persistent.equipment);
    if (combat_result != COMBAT_RESULT_OK)
    {
        ui_show_combat_action_result(combat_result);
        return;
    }

    commit_combat_action(game, &combat_candidate, &player_candidate,
                         &inventory_candidate);
}

static EnemyId enemy_for_world_event(WorldEventId event_id)
{
    switch (event_id)
    {
    case WORLD_EVENT_ABANDONED_ARRIVAL:
        return ENEMY_STATIC_FRAGMENT;
    case WORLD_EVENT_LABYRINTH_FRAGMENT:
        return ENEMY_MEMORY_PARASITE;
    case WORLD_EVENT_DISTORTED_MEMORY:
        return ENEMY_DISTORTED_HUMAN;
    default:
        return ENEMY_NONE;
    }
}

static StoryFactId story_fact_for_world_event(WorldEventId event_id)
{
    switch (event_id)
    {
    case WORLD_EVENT_ABANDONED_ARRIVAL:
        return STORY_FACT_ID_ABANDONED_ARRIVAL;
    case WORLD_EVENT_LABYRINTH_FRAGMENT:
        return STORY_FACT_ID_LABYRINTH_FRAGMENT;
    case WORLD_EVENT_DISTORTED_MEMORY:
        return STORY_FACT_ID_DISTORTED_MEMORY;
    case WORLD_EVENT_WIRED_PULSE:
        return STORY_FACT_ID_WIRED_PULSE;
    default:
        return STORY_FACT_ID_INVALID;
    }
}

static bool record_world_event_facts(PersistentState *persistent,
                                     const WorldActionResult *result)
{
    if (persistent == NULL || result == NULL ||
        result->event_count > WORLD_ACTION_MAX_TOUCHED_TILES)
    {
        return false;
    }

    for (size_t i = 0; i < result->event_count; ++i)
    {
        WorldEventId event_id = result->event_ids[i];
        StoryFactId fact;

        if (event_id <= WORLD_EVENT_NONE || event_id >= WORLD_EVENT_COUNT ||
            world_get_event_by_id(event_id) == NULL)
        {
            return false;
        }

        fact = story_fact_for_world_event(event_id);
        if (fact != STORY_FACT_ID_INVALID &&
            !story_record_fact(persistent, fact))
        {
            return false;
        }
    }
    return true;
}

#ifdef GAME_TESTING
bool game_test_record_world_events(PersistentState *persistent,
                                   const WorldActionResult *result)
{
    return record_world_event_facts(persistent, result);
}
#endif

static bool start_event_encounter(GameState *candidate,
                                  const WorldActionResult *result,
                                  CombatResult *combat_result)
{
    if (candidate == NULL || result == NULL || combat_result == NULL ||
        result->event_count > WORLD_ACTION_MAX_TOUCHED_TILES)
    {
        return false;
    }
    for (size_t i = 0; i < result->event_count; ++i)
    {
        EnemyId enemy_id = enemy_for_world_event(result->event_ids[i]);

        if (enemy_id != ENEMY_NONE)
        {
            *combat_result = game_start_combat(candidate, enemy_id);
            if (*combat_result != COMBAT_RESULT_OK)
            {
                return false;
            }
            break;
        }
    }
    return true;
}

static WorldActionResult failed_world_result(void)
{
    return (WorldActionResult){
        .status = WORLD_ACTION_INVALID_STATE,
        .failure = WORLD_FAILURE_NONE};
}

static bool process_exploration_world_action(GameState *game,
                                             InputAction action,
                                             WorldActionResult *result,
                                             CombatResult *combat_result)
{
    GameState candidate;
    Direction direction;

    if (game == NULL || result == NULL || combat_result == NULL)
    {
        return false;
    }

    candidate = *game;
    *combat_result = COMBAT_RESULT_OK;
    if (direction_from_action(action, &direction))
    {
        *result = world_move(&candidate.persistent.world, direction);
        if (result->status == WORLD_ACTION_INVALID_STATE)
        {
            return false;
        }
        if ((result->status == WORLD_ACTION_MOVED ||
             result->status == WORLD_ACTION_TRANSITIONED) &&
            (!record_world_event_facts(&candidate.persistent, result) ||
             !start_event_encounter(&candidate, result, combat_result)))
        {
            *result = failed_world_result();
            return false;
        }
    }
    else if (action == INPUT_ACTION_INTERACT)
    {
        *result = world_interact(&candidate.persistent.world);
        if (result->status == WORLD_ACTION_INVALID_STATE)
        {
            return false;
        }
    }
    else
    {
        return false;
    }

    if (!game_state_candidate_valid(&candidate))
    {
        *result = failed_world_result();
        return false;
    }

    *game = candidate;
    return true;
}

static DialogueId dialogue_for_world_object(WorldObjectId object)
{
    switch (object)
    {
    case WORLD_OBJECT_ABANDONED_TERMINAL:
        return DIALOGUE_ARCHIVE_TERMINAL;
    case WORLD_OBJECT_WIRED_TERMINAL:
        return DIALOGUE_RELAY_TERMINAL;
    case WORLD_OBJECT_DISTORTED_TERMINAL:
        return DIALOGUE_UNKNOWN_MESSAGE;
    case WORLD_OBJECT_NONE:
    case WORLD_OBJECT_RESIDENTIAL_TERMINAL:
    case WORLD_OBJECT_LABYRINTH_TERMINAL:
    case WORLD_OBJECT_COUNT:
        return DIALOGUE_NONE;
    }
    return DIALOGUE_NONE;
}

typedef enum
{
    QUEST_TURN_IN_NOT_READY,
    QUEST_TURN_IN_CLAIMED,
    QUEST_TURN_IN_FAILED
} QuestTurnInResult;

static QuestTurnInResult try_claim_terminal_quest_reward(GameState *game,
                                                         QuestId quest)
{
    GameState candidate;
    QuestView view;

    if (game == NULL ||
        !story_get_quest_view(&game->persistent, quest, &view))
    {
        return QUEST_TURN_IN_FAILED;
    }
    if (!view.ready_to_complete)
    {
        return QUEST_TURN_IN_NOT_READY;
    }

    candidate = *game;
    if (!story_claim_quest_reward(&candidate.persistent, quest) ||
        !game_state_candidate_valid(&candidate))
    {
        return QUEST_TURN_IN_FAILED;
    }

    *game = candidate;
    return QUEST_TURN_IN_CLAIMED;
}

static QuestId quest_for_dialogue(DialogueId dialogue)
{
    switch (dialogue)
    {
    case DIALOGUE_ARCHIVE_TERMINAL:
        return QUEST_LOST_MEMORY;
    case DIALOGUE_UNKNOWN_MESSAGE:
        return QUEST_UNKNOWN_MESSAGE;
    case DIALOGUE_NONE:
    case DIALOGUE_RELAY_TERMINAL:
    case DIALOGUE_COUNT:
        return QUEST_NONE;
    }
    return QUEST_NONE;
}

static bool open_dialogue_at_current_object(GameState *game,
                                            DialogueId *active_dialogue,
                                            size_t *selection)
{
    const MapDefinition *map;
    const MapObjectDefinition *object;
    DialogueView view;
    DialogueId dialogue;
    StoryResult result;

    if (game == NULL || active_dialogue == NULL || selection == NULL)
    {
        return false;
    }

    map = world_get_map(game->persistent.world.current_map);
    object = world_get_object_at(map, game->persistent.world.position);
    if (object == NULL)
    {
        return false;
    }
    dialogue = dialogue_for_world_object(object->id);
    if (dialogue == DIALOGUE_NONE)
    {
        return false;
    }

    {
        QuestId quest = quest_for_dialogue(dialogue);

        if (quest != QUEST_NONE)
        {
            QuestTurnInResult turn_in =
                try_claim_terminal_quest_reward(game, quest);

            if (turn_in != QUEST_TURN_IN_NOT_READY)
            {
                ui_show_quest_reward_result(
                    quest, turn_in == QUEST_TURN_IN_CLAIMED);
                return true;
            }
        }
    }

    result = story_get_dialogue_view(&game->persistent, dialogue, &view);
    if (result != STORY_RESULT_OK)
    {
        ui_show_dialogue_action_result(result, DIALOGUE_CHOICE_NONE);
        return true;
    }

    *active_dialogue = dialogue;
    *selection = 0;
    game->mode = GAME_MODE_DIALOGUE;
    return true;
}

static void handle_exploration_action(GameState *game, InputAction action,
                                      DialogueId *active_dialogue,
                                      size_t *dialogue_selection,
                                      size_t *quest_selection)
{
    WorldActionResult result;
    CombatResult combat_result;
    Direction direction;

    if (action == INPUT_ACTION_INTERACT &&
        open_dialogue_at_current_object(game, active_dialogue,
                                        dialogue_selection))
    {
        return;
    }

    if (direction_from_action(action, &direction) ||
        action == INPUT_ACTION_INTERACT)
    {
        if (!process_exploration_world_action(
                game, action, &result, &combat_result))
        {
            if (combat_result != COMBAT_RESULT_OK)
            {
                ui_show_combat_action_result(combat_result);
            }
            else
            {
                ui_show_world_result(&result);
            }
        }
        else
        {
            ui_show_world_result(&result);
            if (result.status == WORLD_ACTION_MOVED ||
                result.status == WORLD_ACTION_TRANSITIONED)
            {
                combat_result = try_start_story_encounter(game);
                if (combat_result != COMBAT_RESULT_OK)
                {
                    ui_show_combat_action_result(combat_result);
                }
            }
        }
    }
    else if (action == INPUT_ACTION_OPEN_INVENTORY)
    {
        game->mode = GAME_MODE_INVENTORY;
    }
    else if (action == INPUT_ACTION_OPEN_EQUIPMENT)
    {
        game->mode = GAME_MODE_EQUIPMENT;
    }
    else if (action == INPUT_ACTION_OPEN_QUEST_LOG)
    {
        *quest_selection = 0;
        game->mode = GAME_MODE_QUEST_LOG;
    }
    else if (action == INPUT_ACTION_OPEN_SAVE_LOAD)
    {
        game->mode = GAME_MODE_SAVE_LOAD;
    }
    else if (action == INPUT_ACTION_RETURN_TO_MENU)
    {
        game->mode = GAME_MODE_MAIN_MENU;
    }
    else if (action == INPUT_ACTION_EXIT)
    {
        game->mode = GAME_MODE_EXIT;
    }
    else
    {
        ui_show_invalid_action(game->mode);
    }
}

bool game_init(GameState *game)
{
    return game != NULL && initialize_game_state(game);
}

bool game_run(GameState *game)
{
    size_t inventory_selection = 0;
    EquipmentSlot equipment_selection = EQUIPMENT_SLOT_BODY;
    size_t ability_selection = 0;
    size_t combat_item_selection = 0;
    size_t dialogue_selection = 0;
    size_t quest_selection = 0;
    size_t save_slot_selection = 0;
    GameMode save_menu_return = GAME_MODE_EXPLORATION;
    SaveSlotPrompt save_slot_prompt = SAVE_SLOT_PROMPT_NONE;
    DialogueId active_dialogue = DIALOGUE_NONE;

    if (game == NULL)
    {
        return false;
    }

    while (game->mode != GAME_MODE_EXIT)
    {
        InputAction action;

        if (game->mode == GAME_MODE_EXPLORATION)
        {
            CombatResult combat_result = try_start_story_encounter(game);

            if (combat_result != COMBAT_RESULT_OK)
            {
                ui_show_combat_action_result(combat_result);
            }
        }

        switch (game->mode)
        {
        case GAME_MODE_MAIN_MENU:
            ui_show_main_menu();
            action = get_input();
            if (action == INPUT_ACTION_START_NEW_GAME)
            {
                if (!start_new_game(game))
                {
                    return false;
                }
                inventory_selection = 0;
                equipment_selection = EQUIPMENT_SLOT_BODY;
            }
            else if (action == INPUT_ACTION_OPEN_SAVE_LOAD ||
                     action == INPUT_ACTION_LOAD_GAME)
            {
                save_menu_return = GAME_MODE_MAIN_MENU;
                game->mode = GAME_MODE_SAVE_LOAD;
            }
            else if (action == INPUT_ACTION_EXIT)
            {
                game->mode = GAME_MODE_EXIT;
            }
            else
            {
                ui_show_invalid_action(game->mode);
            }
            break;
        case GAME_MODE_EXPLORATION:
        {
            ui_show_game_screen(game);
            action = get_input();
            handle_exploration_action(game, action, &active_dialogue,
                                      &dialogue_selection, &quest_selection);
            if (game->mode == GAME_MODE_SAVE_LOAD)
            {
                save_menu_return = GAME_MODE_EXPLORATION;
            }
            break;
        }
        case GAME_MODE_DIALOGUE:
        {
            DialogueView view;
            StoryResult view_result = ui_show_dialogue_screen(
                &game->persistent, &game->echo, active_dialogue,
                dialogue_selection, &view);

            action = get_input();
            if (action == INPUT_ACTION_NEXT_SELECTION)
            {
                if (view_result != STORY_RESULT_OK ||
                    !move_selection(&dialogue_selection,
                                    view.choice_count, true))
                {
                    ui_show_invalid_action(game->mode);
                }
            }
            else if (action == INPUT_ACTION_PREVIOUS_SELECTION)
            {
                if (view_result != STORY_RESULT_OK ||
                    !move_selection(&dialogue_selection,
                                    view.choice_count, false))
                {
                    ui_show_invalid_action(game->mode);
                }
            }
            else if (action == INPUT_ACTION_USE_ABILITY)
            {
                if (view_result == STORY_RESULT_OK &&
                    dialogue_selection < view.choice_count)
                {
                    DialogueChoiceId choice =
                        view.choices[dialogue_selection].id;
                    StoryResult result = game_apply_dialogue_choice(
                        game, active_dialogue, choice);

                    ui_show_dialogue_action_result(result, choice);
                    if (result == STORY_RESULT_OK)
                    {
                        active_dialogue = DIALOGUE_NONE;
                        dialogue_selection = 0;
                    }
                }
                else if (view_result == STORY_RESULT_OK)
                {
                    ui_show_invalid_action(game->mode);
                }
            }
            else if (action == INPUT_ACTION_RETURN_TO_MENU)
            {
                game->mode = GAME_MODE_EXPLORATION;
                active_dialogue = DIALOGUE_NONE;
                dialogue_selection = 0;
            }
            else if (action == INPUT_ACTION_EXIT)
            {
                game->mode = GAME_MODE_EXIT;
            }
            else
            {
                ui_show_invalid_action(game->mode);
            }
            break;
        }
        case GAME_MODE_QUEST_LOG:
            ui_show_quest_log(&game->persistent, quest_selection);
            action = get_input();
            if (action == INPUT_ACTION_NEXT_SELECTION)
            {
                if (!move_selection(&quest_selection, QUEST_COUNT - 1, true))
                {
                    ui_show_invalid_action(game->mode);
                }
            }
            else if (action == INPUT_ACTION_PREVIOUS_SELECTION)
            {
                if (!move_selection(&quest_selection, QUEST_COUNT - 1,
                                    false))
                {
                    ui_show_invalid_action(game->mode);
                }
            }
            else if (action == INPUT_ACTION_RETURN_TO_MENU)
            {
                game->mode = GAME_MODE_EXPLORATION;
            }
            else if (action == INPUT_ACTION_EXIT)
            {
                game->mode = GAME_MODE_EXIT;
            }
            else
            {
                ui_show_invalid_action(game->mode);
            }
            break;
        case GAME_MODE_SAVE_LOAD:
        {
            SaveSlotInfo slots[SAVE_SLOT_COUNT];
            char path[128];
            bool load_only = save_menu_return == GAME_MODE_MAIN_MENU;

            for (unsigned int i = 1; i <= SAVE_SLOT_COUNT; ++i)
            {
                if (save_get_slot_info(i, &slots[i - 1]) !=
                    SAVE_RESULT_OK)
                {
                    slots[i - 1] =
                        (SaveSlotInfo){.status = SAVE_SLOT_CORRUPTED};
                }
            }
            ui_show_save_load_screen(slots, save_slot_selection,
                                     save_slot_prompt, load_only);
            action = get_input();
            if (action == INPUT_ACTION_NEXT_SELECTION)
            {
                save_slot_selection =
                    (save_slot_selection + 1) % SAVE_SLOT_COUNT;
                save_slot_prompt = SAVE_SLOT_PROMPT_NONE;
            }
            else if (action == INPUT_ACTION_PREVIOUS_SELECTION)
            {
                save_slot_selection = save_slot_selection == 0
                                          ? SAVE_SLOT_COUNT - 1
                                          : save_slot_selection - 1;
                save_slot_prompt = SAVE_SLOT_PROMPT_NONE;
            }
            else if (!load_only && action == INPUT_ACTION_SAVE_GAME &&
                     save_slot_prompt == SAVE_SLOT_PROMPT_NONE)
            {
                if (!save_slot_path((unsigned int)save_slot_selection + 1,
                                    path, sizeof(path)))
                {
                    ui_show_save_result(SAVE_RESULT_INVALID_ARGUMENT);
                }
                else if (slots[save_slot_selection].status ==
                         SAVE_SLOT_EMPTY)
                {
                    ui_show_save_result(save_write(game, path));
                }
                else
                {
                    save_slot_prompt = SAVE_SLOT_PROMPT_OVERWRITE;
                }
            }
            else if (action == INPUT_ACTION_LOAD_GAME &&
                     save_slot_prompt == SAVE_SLOT_PROMPT_NONE)
            {
                if (slots[save_slot_selection].status == SAVE_SLOT_EMPTY)
                {
                    ui_show_save_result(SAVE_RESULT_FILE_NOT_FOUND);
                }
                else if (save_slot_path(
                             (unsigned int)save_slot_selection + 1,
                             path, sizeof(path)))
                {
                    SaveResult save_result = save_load(game, path);
                    if (save_result == SAVE_RESULT_OK)
                    {
                        ui_show_load_success();
                        if (load_only)
                        {
                            game->mode = GAME_MODE_EXPLORATION;
                        }
                    }
                    else
                    {
                        ui_show_save_result(save_result);
                    }
                }
                save_slot_prompt = SAVE_SLOT_PROMPT_NONE;
            }
            else if (!load_only && action == INPUT_ACTION_UNEQUIP_ITEM &&
                     save_slot_prompt == SAVE_SLOT_PROMPT_NONE)
            {
                if (slots[save_slot_selection].status == SAVE_SLOT_EMPTY)
                {
                    ui_show_save_result(SAVE_RESULT_FILE_NOT_FOUND);
                }
                else
                {
                    save_slot_prompt = SAVE_SLOT_PROMPT_DELETE;
                }
            }
            else if (action == INPUT_ACTION_USE_ABILITY &&
                     save_slot_prompt != SAVE_SLOT_PROMPT_NONE)
            {
                if (!save_slot_path((unsigned int)save_slot_selection + 1,
                                    path, sizeof(path)))
                {
                    ui_show_save_result(SAVE_RESULT_INVALID_ARGUMENT);
                }
                else if (save_slot_prompt ==
                         SAVE_SLOT_PROMPT_OVERWRITE)
                {
                    ui_show_save_result(save_write(game, path));
                }
                else
                {
                    ui_show_save_result(save_delete_slot(
                        (unsigned int)save_slot_selection + 1));
                }
                save_slot_prompt = SAVE_SLOT_PROMPT_NONE;
            }
            else if (action == INPUT_ACTION_RETURN_TO_MENU)
            {
                if (save_slot_prompt != SAVE_SLOT_PROMPT_NONE)
                {
                    save_slot_prompt = SAVE_SLOT_PROMPT_NONE;
                }
                else
                {
                    game->mode = save_menu_return;
                }
            }
            else if (action == INPUT_ACTION_EXIT)
            {
                save_slot_prompt = SAVE_SLOT_PROMPT_NONE;
                game->mode = GAME_MODE_EXIT;
            }
            else
            {
                ui_show_invalid_action(game->mode);
            }
            break;
        }
        case GAME_MODE_INVENTORY:
            ui_show_inventory_screen(game, inventory_selection);
            action = get_input();
            if (action == INPUT_ACTION_NEXT_SELECTION)
            {
                if (!move_inventory_selection(&game->persistent.inventory,
                                              &inventory_selection, true))
                {
                    ui_show_invalid_action(game->mode);
                }
            }
            else if (action == INPUT_ACTION_PREVIOUS_SELECTION)
            {
                if (!move_inventory_selection(&game->persistent.inventory,
                                              &inventory_selection, false))
                {
                    ui_show_invalid_action(game->mode);
                }
            }
            else if (action == INPUT_ACTION_INSPECT_ITEM)
            {
                ItemId item_id;
                InventoryResult result = get_selected_inventory_item(
                    &game->persistent.inventory, inventory_selection,
                    &item_id);

                if (result == INVENTORY_RESULT_OK)
                {
                    ui_show_item_details(item_id);
                }
                else
                {
                    ui_show_inventory_result(result);
                }
            }
            else if (action == INPUT_ACTION_USE_ITEM)
            {
                ItemId item_id;
                InventoryResult result = get_selected_inventory_item(
                    &game->persistent.inventory, inventory_selection,
                    &item_id);

                if (result == INVENTORY_RESULT_OK)
                {
                    result = inventory_use_consumable(
                        &game->persistent.inventory,
                        &game->persistent.equipment,
                        &game->persistent.player, item_id);
                    ui_show_inventory_result(result);
                    if (result == INVENTORY_RESULT_OK)
                    {
                        inventory_selection = 0;
                    }
                }
                else
                {
                    ui_show_inventory_result(result);
                }
            }
            else if (action == INPUT_ACTION_EQUIP_ITEM)
            {
                ItemId item_id;
                InventoryResult result = get_selected_inventory_item(
                    &game->persistent.inventory, inventory_selection,
                    &item_id);

                if (result == INVENTORY_RESULT_OK)
                {
                    result = inventory_equip_item(
                        &game->persistent.inventory,
                        &game->persistent.equipment,
                        &game->persistent.player, item_id);
                    ui_show_inventory_result(result);
                    if (result == INVENTORY_RESULT_OK)
                    {
                        inventory_selection = 0;
                    }
                }
                else
                {
                    ui_show_inventory_result(result);
                }
            }
            else if (action == INPUT_ACTION_OPEN_EQUIPMENT)
            {
                game->mode = GAME_MODE_EQUIPMENT;
            }
            else if (action == INPUT_ACTION_RETURN_TO_MENU)
            {
                game->mode = GAME_MODE_EXPLORATION;
            }
            else if (action == INPUT_ACTION_EXIT)
            {
                game->mode = GAME_MODE_EXIT;
            }
            else
            {
                ui_show_invalid_action(game->mode);
            }
            break;
        case GAME_MODE_EQUIPMENT:
            ui_show_equipment_screen(game, equipment_selection);
            action = get_input();
            if (action == INPUT_ACTION_NEXT_SELECTION)
            {
                equipment_selection = (EquipmentSlot)((equipment_selection + 1) % EQUIPMENT_SLOT_COUNT);
            }
            else if (action == INPUT_ACTION_PREVIOUS_SELECTION)
            {
                equipment_selection = equipment_selection ==
                                              EQUIPMENT_SLOT_BODY
                                          ? EQUIPMENT_SLOT_HANDS
                                          : (EquipmentSlot)(equipment_selection - 1);
            }
            else if (action == INPUT_ACTION_INSPECT_ITEM)
            {
                ItemId id =
                    game->persistent.equipment.item_ids[equipment_selection];
                if (id == ITEM_NONE)
                {
                    ui_show_inventory_result(
                        INVENTORY_RESULT_NO_EQUIPMENT);
                }
                else
                {
                    ui_show_item_details(id);
                }
            }
            else if (action == INPUT_ACTION_UNEQUIP_ITEM)
            {
                InventoryResult result = inventory_unequip_item(
                    &game->persistent.inventory,
                    &game->persistent.equipment,
                    &game->persistent.player, equipment_selection);

                ui_show_inventory_result(result);
            }
            else if (action == INPUT_ACTION_OPEN_INVENTORY)
            {
                inventory_selection = 0;
                game->mode = GAME_MODE_INVENTORY;
            }
            else if (action == INPUT_ACTION_RETURN_TO_MENU)
            {
                game->mode = GAME_MODE_EXPLORATION;
            }
            else if (action == INPUT_ACTION_EXIT)
            {
                game->mode = GAME_MODE_EXIT;
            }
            else
            {
                ui_show_invalid_action(game->mode);
            }
            break;
        case GAME_MODE_COMBAT:
            if (game->combat.outcome == COMBAT_OUTCOME_VICTORY)
            {
                ui_show_combat_screen(game);
                action = get_input();
                if (action == INPUT_ACTION_CLAIM_COMBAT_REWARD)
                {
                    claim_combat_reward(game);
                }
                else if (action == INPUT_ACTION_RETURN_TO_MENU)
                {
                    if (game->combat.reward_claimed)
                    {
                        game->mode = GAME_MODE_EXPLORATION;
                    }
                    else
                    {
                        ui_show_invalid_action(game->mode);
                    }
                }
                else if (action == INPUT_ACTION_EXIT)
                {
                    game->mode = GAME_MODE_EXIT;
                }
                else
                {
                    ui_show_invalid_action(game->mode);
                }
                break;
            }
            if (game->combat.outcome != COMBAT_OUTCOME_ACTIVE)
            {
                game->mode = GAME_MODE_EXPLORATION;
                break;
            }
            ui_show_combat_screen(game);
            action = get_input();
            if (action == INPUT_ACTION_COMBAT_ATTACK)
            {
                handle_combat_attack(game);
            }
            else if (action == INPUT_ACTION_OPEN_ABILITIES)
            {
                ability_selection = 0;
                game->mode = GAME_MODE_COMBAT_ABILITIES;
            }
            else if (action == INPUT_ACTION_OPEN_INVENTORY)
            {
                combat_item_selection = 0;
                game->mode = GAME_MODE_COMBAT_ITEMS;
            }
            else if (action == INPUT_ACTION_ESCAPE_COMBAT)
            {
                CombatState candidate = game->combat;
                CombatResult result = combat_escape(&candidate);

                if (result == COMBAT_RESULT_OK)
                {
                    game->combat = candidate;
                    ui_show_combat_action_result(result);
                    finish_combat_outcome(game);
                }
                else
                {
                    ui_show_combat_action_result(result);
                }
            }
            else if (action == INPUT_ACTION_EXIT)
            {
                game->mode = GAME_MODE_EXIT;
            }
            else
            {
                ui_show_invalid_action(game->mode);
            }
            break;
        case GAME_MODE_COMBAT_ABILITIES:
            ui_show_combat_abilities(game, ability_selection);
            action = get_input();
            if (action == INPUT_ACTION_NEXT_SELECTION)
            {
                if (!move_selection(&ability_selection,
                                    ABILITY_COUNT - 1, true))
                {
                    ui_show_invalid_action(game->mode);
                }
            }
            else if (action == INPUT_ACTION_PREVIOUS_SELECTION)
            {
                if (!move_selection(&ability_selection,
                                    ABILITY_COUNT - 1, false))
                {
                    ui_show_invalid_action(game->mode);
                }
            }
            else if (action == INPUT_ACTION_USE_ABILITY)
            {
                handle_combat_ability(game, ability_selection);
            }
            else if (action == INPUT_ACTION_RETURN_TO_MENU)
            {
                game->mode = GAME_MODE_COMBAT;
            }
            else if (action == INPUT_ACTION_EXIT)
            {
                game->mode = GAME_MODE_EXIT;
            }
            else
            {
                ui_show_invalid_action(game->mode);
            }
            break;
        case GAME_MODE_COMBAT_ITEMS:
            ui_show_combat_items(game, combat_item_selection);
            action = get_input();
            if (action == INPUT_ACTION_NEXT_SELECTION)
            {
                if (!move_inventory_selection(
                        &game->persistent.inventory,
                        &combat_item_selection, true))
                {
                    ui_show_invalid_action(game->mode);
                }
            }
            else if (action == INPUT_ACTION_PREVIOUS_SELECTION)
            {
                if (!move_inventory_selection(
                        &game->persistent.inventory,
                        &combat_item_selection, false))
                {
                    ui_show_invalid_action(game->mode);
                }
            }
            else if (action == INPUT_ACTION_USE_ITEM)
            {
                handle_combat_item(game, combat_item_selection);
                if (game->mode == GAME_MODE_COMBAT)
                {
                    combat_item_selection = 0;
                }
            }
            else if (action == INPUT_ACTION_RETURN_TO_MENU)
            {
                game->mode = GAME_MODE_COMBAT;
            }
            else if (action == INPUT_ACTION_EXIT)
            {
                game->mode = GAME_MODE_EXIT;
            }
            else
            {
                ui_show_invalid_action(game->mode);
            }
            break;
        case GAME_MODE_EXIT:
            break;
        default:
            return false;
        }
    }

    ui_show_exit_message();
    return true;
}
