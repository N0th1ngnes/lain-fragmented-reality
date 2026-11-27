#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "game.h"
#include "input.h"
#include "inventory.h"
#include "ui.h"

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

static size_t item_quantity(ItemId id)
{
    size_t quantity = 0;

    assert(inventory_get_quantity(&tested_game->inventory, id, &quantity) ==
           INVENTORY_RESULT_OK);
    return quantity;
}

InputAction get_input(void)
{
    if (next_action >= sizeof(test_actions) / sizeof(test_actions[0])) {
        fputs("Game loop requested more test input than expected.\n", stderr);
        exit(EXIT_FAILURE);
    }

    switch (next_action) {
    case 0:
        assert(tested_game->mode == GAME_MODE_MAIN_MENU);
        break;
    case 15:
        assert(tested_game->mode == GAME_MODE_COMBAT);
        assert(tested_game->combat.enemy.enemy_id == ENEMY_STATIC_FRAGMENT);
        assert(tested_game->world.current_map == MAP_ABANDONED_CITY);
        assert(tested_game->world.triggered_events[
                   WORLD_EVENT_ABANDONED_ARRIVAL]);
        assert(!tested_game->combat.enemy_turn_pending);
        assert(tested_game->combat.enemy_turn_count == 0);
        break;
    case 16:
        assert(tested_game->mode == GAME_MODE_COMBAT_ITEMS);
        assert(tested_game->player.current_hp == 65);
        assert(item_quantity(ITEM_SMALL_MEDICAL_PACK) == 2);
        break;
    case 17:
        assert(tested_game->mode == GAME_MODE_COMBAT);
        assert(tested_game->player.current_hp == 88);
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
        assert(tested_game->player.current_energy == 20);
        assert(item_quantity(ITEM_MEMORY_FRAGMENT) == 1);
        break;
    case 20:
        assert(tested_game->mode == GAME_MODE_COMBAT_ITEMS);
        assert(tested_game->combat.enemy_turn_count == 1);
        assert(!tested_game->combat.enemy_turn_pending);
        assert(tested_game->player.current_hp == 88);
        assert(tested_game->player.current_energy == 20);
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
        assert(tested_game->player.current_energy == 12);
        break;
    case 24:
        assert(tested_game->mode == GAME_MODE_EXPLORATION);
        assert(tested_game->combat.outcome == COMBAT_OUTCOME_VICTORY);
        assert(tested_game->combat.reward_claimed);
        assert(!tested_game->combat.enemy_turn_pending);
        assert(tested_game->player.experience == 30);
        assert(tested_game->world.current_map == MAP_ABANDONED_CITY);
        assert(tested_game->world.position.x == 1);
        assert(tested_game->world.position.y == 5);
        break;
    case 25:
        assert(tested_game->mode == GAME_MODE_EXPLORATION);
        assert(tested_game->world.current_map == MAP_RESIDENTIAL_DISTRICT);
        assert(tested_game->world.position.x == 10);
        assert(tested_game->world.position.y == 5);
        break;
    case 26:
        assert(tested_game->mode == GAME_MODE_EXPLORATION);
        assert(tested_game->world.current_map == MAP_ABANDONED_CITY);
        assert(tested_game->world.position.x == 1);
        assert(tested_game->world.position.y == 5);
        assert(tested_game->combat.outcome == COMBAT_OUTCOME_VICTORY);
        assert(tested_game->combat.enemy_turn_count == 2);
        break;
    default:
        break;
    }

    return test_actions[next_action++];
}

static void test_story_combat_start_hook(void)
{
    GameState game;
    CombatState before;

    assert(game_init(&game));
    assert(game_start_combat(&game, ENEMY_STATIC_FRAGMENT) ==
           COMBAT_RESULT_INVALID_ACTION);
    game.mode = GAME_MODE_EXPLORATION;
    assert(game_start_combat(&game, ENEMY_CYBERNETIC_LAIN) ==
           COMBAT_RESULT_OK);
    assert(game.mode == GAME_MODE_COMBAT);
    assert(game.combat.enemy.enemy_id == ENEMY_CYBERNETIC_LAIN);
    assert(!game.combat.enemy_turn_pending);

    before = game.combat;
    assert(game_start_combat(&game, ENEMY_STATIC_FRAGMENT) ==
           COMBAT_RESULT_INVALID_ACTION);
    assert(game.combat.outcome == before.outcome);
    assert(game.combat.enemy.enemy_id == before.enemy.enemy_id);
    assert(game.combat.enemy.current_hp == before.enemy.current_hp);
    assert(game.combat.enemy_turn_pending == before.enemy_turn_pending);
}

int main(void)
{
    GameState game;

    test_story_combat_start_hook();
    assert(game_init(&game));
    tested_game = &game;
    assert(game_run(&game));
    assert(next_action ==
           sizeof(test_actions) / sizeof(test_actions[0]));
    assert(game.mode == GAME_MODE_EXIT);
    assert(game.combat.outcome == COMBAT_OUTCOME_VICTORY);
    assert(game.combat.reward_claimed);
    assert(game.combat.enemy_turn_count == 2);
    assert(game.world.triggered_events[WORLD_EVENT_ABANDONED_ARRIVAL]);

    puts("Game combat integration tests passed.");
    return 0;
}
