#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "game.h"
#include "input.h"
#include "inventory.h"
#include "ui.h"

static const InputAction test_actions[] = {
    INPUT_ACTION_INVALID,
    INPUT_ACTION_START_NEW_GAME,
    INPUT_ACTION_MOVE_UP,
    INPUT_ACTION_MOVE_LEFT,
    INPUT_ACTION_MOVE_DOWN,
    INPUT_ACTION_MOVE_RIGHT,
    INPUT_ACTION_INVALID,
    INPUT_ACTION_OPEN_INVENTORY,
    INPUT_ACTION_INSPECT_ITEM,
    INPUT_ACTION_INSPECT_ITEM,
    INPUT_ACTION_USE_ITEM,
    INPUT_ACTION_NEXT_SELECTION,
    INPUT_ACTION_USE_ITEM,
    INPUT_ACTION_NEXT_SELECTION,
    INPUT_ACTION_EQUIP_ITEM,
    INPUT_ACTION_OPEN_EQUIPMENT,
    INPUT_ACTION_INSPECT_ITEM,
    INPUT_ACTION_NEXT_SELECTION,
    INPUT_ACTION_PREVIOUS_SELECTION,
    INPUT_ACTION_UNEQUIP_ITEM,
    INPUT_ACTION_OPEN_INVENTORY,
    INPUT_ACTION_RETURN_TO_MENU,
    INPUT_ACTION_INTERACT,
    INPUT_ACTION_RETURN_TO_MENU,
    INPUT_ACTION_INVALID,
    INPUT_ACTION_EXIT
};

static size_t next_action;
static GameState *tested_game;

InputAction get_input(void)
{
    if (next_action >= sizeof(test_actions) / sizeof(test_actions[0])) {
        fputs("Game loop requested more test input than expected.\n", stderr);
        exit(EXIT_FAILURE);
    }

    switch (next_action) {
    case 1:
        assert(tested_game->mode == GAME_MODE_MAIN_MENU);
        break;
    case 2:
        assert(tested_game->mode == GAME_MODE_EXPLORATION);
        assert(tested_game->persistent.world.current_map ==
               MAP_RESIDENTIAL_DISTRICT);
        assert(tested_game->persistent.world.position.x == 2);
        assert(tested_game->persistent.world.position.y == 2);
        break;
    case 3:
        assert(tested_game->persistent.world.position.x == 2);
        assert(tested_game->persistent.world.position.y == 1);
        break;
    case 4:
        assert(tested_game->persistent.world.position.x == 1);
        assert(tested_game->persistent.world.position.y == 1);
        break;
    case 5:
        assert(tested_game->persistent.world.position.x == 1);
        assert(tested_game->persistent.world.position.y == 2);
        break;
    case 6:
        assert(tested_game->persistent.world.position.x == 2);
        assert(tested_game->persistent.world.position.y == 2);
        break;
    case 7:
        assert(tested_game->mode == GAME_MODE_EXPLORATION);
        assert(tested_game->persistent.world.position.x == 2);
        assert(tested_game->persistent.world.position.y == 2);
        assert(tested_game->persistent.player.current_hp == 65);
        assert(tested_game->persistent.player.current_energy == 20);
        assert(tested_game->persistent.inventory.slot_count == 4);
        break;
    case 8:
        assert(tested_game->mode == GAME_MODE_INVENTORY);
        assert(tested_game->persistent.inventory.slot_count == 4);
        assert(tested_game->persistent.player.current_hp == 65);
        assert(tested_game->persistent.world.position.x == 2);
        assert(tested_game->persistent.world.position.y == 2);
        tested_game->persistent.inventory.slot_count =
            INVENTORY_SLOT_CAPACITY + 1;
        break;
    case 9:
        assert(tested_game->mode == GAME_MODE_INVENTORY);
        assert(tested_game->persistent.inventory.slot_count ==
               INVENTORY_SLOT_CAPACITY + 1);
        tested_game->persistent.inventory.slot_count = 4;
        break;
    case 10:
        assert(tested_game->mode == GAME_MODE_INVENTORY);
        assert(tested_game->persistent.inventory.slot_count == 4);
        assert(tested_game->persistent.player.current_hp == 65);
        break;
    case 11:
        assert(tested_game->mode == GAME_MODE_INVENTORY);
        assert(tested_game->persistent.player.current_hp == 90);
        assert(tested_game->persistent.inventory.slots[0].item_id ==
               ITEM_SMALL_MEDICAL_PACK);
        assert(tested_game->persistent.inventory.slots[0].quantity == 1);
        break;
    case 12:
        assert(tested_game->mode == GAME_MODE_INVENTORY);
        assert(tested_game->persistent.player.current_energy == 20);
        break;
    case 13:
        assert(tested_game->mode == GAME_MODE_INVENTORY);
        assert(tested_game->persistent.player.current_energy == 50);
        assert(tested_game->persistent.inventory.slot_count == 3);
        assert(tested_game->persistent.inventory.slots[1].item_id ==
               ITEM_PROTECTIVE_JACKET);
        break;
    case 14:
        assert(tested_game->mode == GAME_MODE_INVENTORY);
        assert(tested_game->persistent.inventory.slots[1].item_id ==
               ITEM_PROTECTIVE_JACKET);
        break;
    case 15:
        assert(tested_game->mode == GAME_MODE_INVENTORY);
        assert(tested_game->persistent.equipment.item_ids[
                   EQUIPMENT_SLOT_BODY] ==
               ITEM_PROTECTIVE_JACKET);
        assert(tested_game->persistent.player.base_attributes.max_hp == 100);
        assert(tested_game->persistent.player.current_hp == 90);
        break;
    case 16:
    case 17:
    case 18:
    case 19:
        assert(tested_game->mode == GAME_MODE_EQUIPMENT);
        assert(tested_game->persistent.equipment.item_ids[
                   EQUIPMENT_SLOT_BODY] ==
               ITEM_PROTECTIVE_JACKET);
        break;
    case 20:
        assert(tested_game->mode == GAME_MODE_EQUIPMENT);
        assert(tested_game->persistent.equipment.item_ids[
                   EQUIPMENT_SLOT_BODY] ==
               ITEM_NONE);
        assert(inventory_has_item(&tested_game->persistent.inventory,
                                  ITEM_PROTECTIVE_JACKET));
        break;
    case 21:
        assert(tested_game->mode == GAME_MODE_INVENTORY);
        break;
    case 22:
    case 23:
        assert(tested_game->mode == GAME_MODE_EXPLORATION);
        assert(tested_game->persistent.world.position.x == 2);
        assert(tested_game->persistent.world.position.y == 2);
        break;
    case 24:
    case 25:
        assert(tested_game->mode == GAME_MODE_MAIN_MENU);
        break;
    default:
        break;
    }

    return test_actions[next_action++];
}

int main(void)
{
    GameState game;
    WorldActionResult malformed_result = {0};

    if (!game_init(&game)) {
        fputs("Game initialization failed in test.\n", stderr);
        return EXIT_FAILURE;
    }
    malformed_result.status = WORLD_ACTION_MOVED;
    malformed_result.event_count = (size_t)-1;
    ui_show_world_result(&malformed_result);
    malformed_result.event_count = 0;
    malformed_result.discovered_object_count = (size_t)-1;
    ui_show_world_result(&malformed_result);

    tested_game = &game;

    if (!game_run(&game)) {
        fputs("Game loop failed in test.\n", stderr);
        return EXIT_FAILURE;
    }

    assert(next_action == sizeof(test_actions) / sizeof(test_actions[0]));
    assert(game.mode == GAME_MODE_EXIT);
    assert(game.persistent.world.current_map == MAP_RESIDENTIAL_DISTRICT);
    assert(game.persistent.world.position.x == 2);
    assert(game.persistent.world.position.y == 2);
    assert(game.persistent.player.current_hp == 90);
    assert(game.persistent.player.current_energy == 50);
    assert(game.persistent.equipment.item_ids[EQUIPMENT_SLOT_BODY] ==
           ITEM_NONE);
    assert(inventory_has_item(&game.persistent.inventory,
                              ITEM_SMALL_MEDICAL_PACK));
    assert(inventory_has_item(&game.persistent.inventory,
                              ITEM_PROTECTIVE_JACKET));

    puts("Game loop tests passed.");
    return EXIT_SUCCESS;
}
