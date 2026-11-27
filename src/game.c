#include "game.h"
#include "input.h"
#include "inventory.h"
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
        .experience = 0
    };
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

    candidate.mode = GAME_MODE_EXPLORATION;
    initialize_player(&candidate.player);
    if (!world_init(&candidate.world) ||
        !inventory_initialize(&candidate.inventory) ||
        !equipment_initialize(&candidate.equipment) ||
        !add_starting_items(&candidate.inventory)) {
        return false;
    }

    *game = candidate;
    return true;
}

static bool direction_from_action(InputAction action, Direction *direction)
{
    switch (action) {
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
    initialize_player(&initial.player);
    if (!world_init(&initial.world) ||
        !inventory_initialize(&initial.inventory) ||
        !equipment_initialize(&initial.equipment)) {
        return false;
    }

    *game = initial;
    return true;
}

CombatResult game_start_combat(GameState *game, EnemyId enemy_id)
{
    CombatResult result;

    if (game == NULL) {
        return COMBAT_RESULT_INVALID_ARGUMENT;
    }
    if (game->mode != GAME_MODE_EXPLORATION) {
        return COMBAT_RESULT_INVALID_ACTION;
    }

    result = combat_start(&game->combat, enemy_id);
    if (result == COMBAT_RESULT_OK) {
        game->mode = GAME_MODE_COMBAT;
    }
    return result;
}

static bool move_inventory_selection(const InventoryState *inventory,
                                    size_t *selection, bool forward)
{
    if (inventory == NULL || selection == NULL ||
        !inventory_validate(inventory) ||
        *selection >= inventory->slot_count) {
        return false;
    }

    if (inventory->slot_count == 0) {
        return false;
    }

    if (forward) {
        *selection = *selection == inventory->slot_count - 1
                         ? 0
                         : *selection + 1;
    } else if (*selection == 0) {
        *selection = inventory->slot_count - 1;
    } else {
        --*selection;
    }
    return true;
}

static bool move_selection(size_t *selection, size_t count, bool forward)
{
    if (selection == NULL || count == 0 || *selection >= count) {
        return false;
    }

    if (forward) {
        *selection = *selection == count - 1 ? 0 : *selection + 1;
    } else if (*selection == 0) {
        *selection = count - 1;
    } else {
        --*selection;
    }
    return true;
}

static InventoryResult get_selected_inventory_item(
    const InventoryState *inventory, size_t selection, ItemId *item_id)
{
    if (inventory == NULL || item_id == NULL) {
        return INVENTORY_RESULT_INVALID_ARGUMENT;
    }
    if (!inventory_validate(inventory)) {
        return INVENTORY_RESULT_INVALID_STATE;
    }
    if (selection >= inventory->slot_count) {
        return INVENTORY_RESULT_ITEM_NOT_FOUND;
    }

    *item_id = inventory->slots[selection].item_id;
    return INVENTORY_RESULT_OK;
}

static void claim_combat_reward(GameState *game)
{
    const EnemyDefinition *enemy =
        combat_get_enemy_definition(game->combat.enemy.enemy_id);
    unsigned int levels_gained = 0;
    CombatResult result;

    if (enemy == NULL) {
        ui_show_combat_action_result(COMBAT_RESULT_INVALID_STATE);
        return;
    }

    result = combat_claim_victory_reward(
        &game->combat, &game->player, &game->equipment, &levels_gained);
    if (result != COMBAT_RESULT_OK) {
        ui_show_combat_action_result(result);
        return;
    }

    ui_show_combat_reward(enemy->experience_reward, levels_gained);
    game->mode = GAME_MODE_EXPLORATION;
}

static void finish_combat_outcome(GameState *game)
{
    if (game->combat.outcome == COMBAT_OUTCOME_ACTIVE) {
        game->mode = GAME_MODE_COMBAT;
        return;
    }

    if (game->combat.outcome == COMBAT_OUTCOME_VICTORY) {
        claim_combat_reward(game);
    }
    ui_show_combat_screen(game);
    if (game->combat.outcome != COMBAT_OUTCOME_VICTORY ||
        game->combat.reward_claimed) {
        game->mode = GAME_MODE_EXPLORATION;
    }
}

static void commit_combat_action(GameState *game,
                                 CombatState *combat_candidate,
                                 PlayerState *player_candidate,
                                 InventoryState *inventory_candidate)
{
    CombatResult result = COMBAT_RESULT_OK;

    if (combat_candidate->enemy_turn_pending) {
        result = combat_enemy_turn(combat_candidate, player_candidate,
                                   &game->equipment);
    }
    if (result != COMBAT_RESULT_OK) {
        ui_show_combat_action_result(result);
        return;
    }

    game->combat = *combat_candidate;
    game->player = *player_candidate;
    game->inventory = *inventory_candidate;
    ui_show_combat_action_result(COMBAT_RESULT_OK);
    finish_combat_outcome(game);
}

static void handle_combat_attack(GameState *game)
{
    CombatState combat_candidate = game->combat;
    PlayerState player_candidate = game->player;
    InventoryState inventory_candidate = game->inventory;
    CombatResult result = combat_player_attack(
        &combat_candidate, &player_candidate, &game->equipment);

    if (result != COMBAT_RESULT_OK) {
        ui_show_combat_action_result(result);
        return;
    }
    commit_combat_action(game, &combat_candidate, &player_candidate,
                         &inventory_candidate);
}

static void handle_combat_ability(GameState *game, size_t selection)
{
    CombatState combat_candidate = game->combat;
    PlayerState player_candidate = game->player;
    InventoryState inventory_candidate = game->inventory;
    CombatResult result;

    if (selection >= ABILITY_COUNT - 1) {
        ui_show_combat_action_result(COMBAT_RESULT_INVALID_ABILITY);
        return;
    }
    result = combat_use_ability(
        &combat_candidate, &player_candidate, &game->equipment,
        (AbilityId)(selection + 1));
    if (result != COMBAT_RESULT_OK) {
        ui_show_combat_action_result(result);
        return;
    }
    commit_combat_action(game, &combat_candidate, &player_candidate,
                         &inventory_candidate);
}

static void handle_combat_item(GameState *game, size_t selection)
{
    CombatState combat_candidate = game->combat;
    PlayerState player_candidate = game->player;
    InventoryState inventory_candidate = game->inventory;
    ItemId item_id;
    InventoryResult inventory_result;
    CombatResult combat_result;

    inventory_result = get_selected_inventory_item(
        &inventory_candidate, selection, &item_id);
    if (inventory_result != INVENTORY_RESULT_OK) {
        ui_show_inventory_result(inventory_result);
        return;
    }
    inventory_result = inventory_use_consumable(
        &inventory_candidate, &game->equipment, &player_candidate, item_id);
    if (inventory_result != INVENTORY_RESULT_OK) {
        ui_show_inventory_result(inventory_result);
        return;
    }
    combat_result = combat_register_successful_player_action(
        &combat_candidate, &player_candidate, &game->equipment);
    if (combat_result != COMBAT_RESULT_OK) {
        ui_show_combat_action_result(combat_result);
        return;
    }

    commit_combat_action(game, &combat_candidate, &player_candidate,
                         &inventory_candidate);
}

static EnemyId enemy_for_world_event(WorldEventId event_id)
{
    switch (event_id) {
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

static void start_event_encounter(GameState *game,
                                  const WorldActionResult *result)
{
    if (result->event_count > WORLD_ACTION_MAX_TOUCHED_TILES) {
        return;
    }
    for (size_t i = 0; i < result->event_count; ++i) {
        EnemyId enemy_id = enemy_for_world_event(result->event_ids[i]);

        if (enemy_id != ENEMY_NONE) {
            CombatResult combat_result = game_start_combat(game, enemy_id);

            if (combat_result != COMBAT_RESULT_OK) {
                ui_show_combat_action_result(combat_result);
            }
            return;
        }
    }
}

static void handle_exploration_action(GameState *game, InputAction action)
{
    Direction direction;
    WorldActionResult result;

    if (direction_from_action(action, &direction)) {
        result = world_move(&game->world, direction);
        ui_show_world_result(&result);
        start_event_encounter(game, &result);
    } else if (action == INPUT_ACTION_INTERACT) {
        result = world_interact(&game->world);
        ui_show_world_result(&result);
    } else if (action == INPUT_ACTION_OPEN_INVENTORY) {
        game->mode = GAME_MODE_INVENTORY;
    } else if (action == INPUT_ACTION_OPEN_EQUIPMENT) {
        game->mode = GAME_MODE_EQUIPMENT;
    } else if (action == INPUT_ACTION_RETURN_TO_MENU) {
        game->mode = GAME_MODE_MAIN_MENU;
    } else if (action == INPUT_ACTION_EXIT) {
        game->mode = GAME_MODE_EXIT;
    } else {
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

    if (game == NULL) {
        return false;
    }

    while (game->mode != GAME_MODE_EXIT) {
        InputAction action;

        switch (game->mode) {
        case GAME_MODE_MAIN_MENU:
            ui_show_main_menu();
            action = get_input();
            if (action == INPUT_ACTION_START_NEW_GAME) {
                if (!start_new_game(game)) {
                    return false;
                }
                inventory_selection = 0;
                equipment_selection = EQUIPMENT_SLOT_BODY;
            } else if (action == INPUT_ACTION_EXIT) {
                game->mode = GAME_MODE_EXIT;
            } else {
                ui_show_invalid_action(game->mode);
            }
            break;
        case GAME_MODE_EXPLORATION: {
            ui_show_game_screen(game);
            action = get_input();
            handle_exploration_action(game, action);
            break;
        }
        case GAME_MODE_INVENTORY:
            ui_show_inventory_screen(game, inventory_selection);
            action = get_input();
            if (action == INPUT_ACTION_NEXT_SELECTION) {
                if (!move_inventory_selection(&game->inventory,
                                             &inventory_selection, true)) {
                    ui_show_invalid_action(game->mode);
                }
            } else if (action == INPUT_ACTION_PREVIOUS_SELECTION) {
                if (!move_inventory_selection(&game->inventory,
                                             &inventory_selection, false)) {
                    ui_show_invalid_action(game->mode);
                }
            } else if (action == INPUT_ACTION_INSPECT_ITEM) {
                ItemId item_id;
                InventoryResult result = get_selected_inventory_item(
                    &game->inventory, inventory_selection, &item_id);

                if (result == INVENTORY_RESULT_OK) {
                    ui_show_item_details(item_id);
                } else {
                    ui_show_inventory_result(result);
                }
            } else if (action == INPUT_ACTION_USE_ITEM) {
                ItemId item_id;
                InventoryResult result = get_selected_inventory_item(
                    &game->inventory, inventory_selection, &item_id);

                if (result == INVENTORY_RESULT_OK) {
                    result = inventory_use_consumable(
                        &game->inventory, &game->equipment, &game->player,
                        item_id);
                    ui_show_inventory_result(result);
                    if (result == INVENTORY_RESULT_OK) {
                        inventory_selection = 0;
                    }
                } else {
                    ui_show_inventory_result(result);
                }
            } else if (action == INPUT_ACTION_EQUIP_ITEM) {
                ItemId item_id;
                InventoryResult result = get_selected_inventory_item(
                    &game->inventory, inventory_selection, &item_id);

                if (result == INVENTORY_RESULT_OK) {
                    result = inventory_equip_item(
                        &game->inventory, &game->equipment, &game->player,
                        item_id);
                    ui_show_inventory_result(result);
                    if (result == INVENTORY_RESULT_OK) {
                        inventory_selection = 0;
                    }
                } else {
                    ui_show_inventory_result(result);
                }
            } else if (action == INPUT_ACTION_OPEN_EQUIPMENT) {
                game->mode = GAME_MODE_EQUIPMENT;
            } else if (action == INPUT_ACTION_RETURN_TO_MENU) {
                game->mode = GAME_MODE_EXPLORATION;
            } else if (action == INPUT_ACTION_EXIT) {
                game->mode = GAME_MODE_EXIT;
            } else {
                ui_show_invalid_action(game->mode);
            }
            break;
        case GAME_MODE_EQUIPMENT:
            ui_show_equipment_screen(game, equipment_selection);
            action = get_input();
            if (action == INPUT_ACTION_NEXT_SELECTION) {
                equipment_selection = (EquipmentSlot)(
                    (equipment_selection + 1) % EQUIPMENT_SLOT_COUNT);
            } else if (action == INPUT_ACTION_PREVIOUS_SELECTION) {
                equipment_selection = equipment_selection ==
                                              EQUIPMENT_SLOT_BODY
                                          ? EQUIPMENT_SLOT_HANDS
                                          : (EquipmentSlot)(
                                                equipment_selection - 1);
            } else if (action == INPUT_ACTION_INSPECT_ITEM) {
                ItemId id = game->equipment.item_ids[equipment_selection];
                if (id == ITEM_NONE) {
                    ui_show_inventory_result(
                        INVENTORY_RESULT_NO_EQUIPMENT);
                } else {
                    ui_show_item_details(id);
                }
            } else if (action == INPUT_ACTION_UNEQUIP_ITEM) {
                InventoryResult result = inventory_unequip_item(
                    &game->inventory, &game->equipment, &game->player,
                    equipment_selection);

                ui_show_inventory_result(result);
            } else if (action == INPUT_ACTION_OPEN_INVENTORY) {
                inventory_selection = 0;
                game->mode = GAME_MODE_INVENTORY;
            } else if (action == INPUT_ACTION_RETURN_TO_MENU) {
                game->mode = GAME_MODE_EXPLORATION;
            } else if (action == INPUT_ACTION_EXIT) {
                game->mode = GAME_MODE_EXIT;
            } else {
                ui_show_invalid_action(game->mode);
            }
            break;
        case GAME_MODE_COMBAT:
            if (game->combat.outcome == COMBAT_OUTCOME_VICTORY) {
                ui_show_combat_screen(game);
                action = get_input();
                if (action == INPUT_ACTION_CLAIM_COMBAT_REWARD) {
                    claim_combat_reward(game);
                } else if (action == INPUT_ACTION_RETURN_TO_MENU) {
                    game->mode = GAME_MODE_EXPLORATION;
                } else if (action == INPUT_ACTION_EXIT) {
                    game->mode = GAME_MODE_EXIT;
                } else {
                    ui_show_invalid_action(game->mode);
                }
                break;
            }
            if (game->combat.outcome != COMBAT_OUTCOME_ACTIVE) {
                game->mode = GAME_MODE_EXPLORATION;
                break;
            }
            ui_show_combat_screen(game);
            action = get_input();
            if (action == INPUT_ACTION_COMBAT_ATTACK) {
                handle_combat_attack(game);
            } else if (action == INPUT_ACTION_OPEN_ABILITIES) {
                ability_selection = 0;
                game->mode = GAME_MODE_COMBAT_ABILITIES;
            } else if (action == INPUT_ACTION_OPEN_INVENTORY) {
                combat_item_selection = 0;
                game->mode = GAME_MODE_COMBAT_ITEMS;
            } else if (action == INPUT_ACTION_ESCAPE_COMBAT) {
                CombatState candidate = game->combat;
                CombatResult result = combat_escape(&candidate);

                if (result == COMBAT_RESULT_OK) {
                    game->combat = candidate;
                    ui_show_combat_action_result(result);
                    finish_combat_outcome(game);
                } else {
                    ui_show_combat_action_result(result);
                }
            } else if (action == INPUT_ACTION_EXIT) {
                game->mode = GAME_MODE_EXIT;
            } else {
                ui_show_invalid_action(game->mode);
            }
            break;
        case GAME_MODE_COMBAT_ABILITIES:
            ui_show_combat_abilities(game, ability_selection);
            action = get_input();
            if (action == INPUT_ACTION_NEXT_SELECTION) {
                if (!move_selection(&ability_selection,
                                    ABILITY_COUNT - 1, true)) {
                    ui_show_invalid_action(game->mode);
                }
            } else if (action == INPUT_ACTION_PREVIOUS_SELECTION) {
                if (!move_selection(&ability_selection,
                                    ABILITY_COUNT - 1, false)) {
                    ui_show_invalid_action(game->mode);
                }
            } else if (action == INPUT_ACTION_USE_ABILITY) {
                handle_combat_ability(game, ability_selection);
            } else if (action == INPUT_ACTION_RETURN_TO_MENU) {
                game->mode = GAME_MODE_COMBAT;
            } else if (action == INPUT_ACTION_EXIT) {
                game->mode = GAME_MODE_EXIT;
            } else {
                ui_show_invalid_action(game->mode);
            }
            break;
        case GAME_MODE_COMBAT_ITEMS:
            ui_show_combat_items(game, combat_item_selection);
            action = get_input();
            if (action == INPUT_ACTION_NEXT_SELECTION) {
                if (!move_inventory_selection(
                        &game->inventory, &combat_item_selection, true)) {
                    ui_show_invalid_action(game->mode);
                }
            } else if (action == INPUT_ACTION_PREVIOUS_SELECTION) {
                if (!move_inventory_selection(
                        &game->inventory, &combat_item_selection, false)) {
                    ui_show_invalid_action(game->mode);
                }
            } else if (action == INPUT_ACTION_USE_ITEM) {
                handle_combat_item(game, combat_item_selection);
                if (game->mode == GAME_MODE_COMBAT) {
                    combat_item_selection = 0;
                }
            } else if (action == INPUT_ACTION_RETURN_TO_MENU) {
                game->mode = GAME_MODE_COMBAT;
            } else if (action == INPUT_ACTION_EXIT) {
                game->mode = GAME_MODE_EXIT;
            } else {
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
