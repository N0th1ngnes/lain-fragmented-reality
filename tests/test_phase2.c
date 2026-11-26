#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "game.h"
#include "input.h"

static const InputAction test_actions[] = {
    INPUT_ACTION_INVALID,
    INPUT_ACTION_START_NEW_GAME,
    INPUT_ACTION_MOVE_UP,
    INPUT_ACTION_MOVE_LEFT,
    INPUT_ACTION_MOVE_DOWN,
    INPUT_ACTION_MOVE_RIGHT,
    INPUT_ACTION_INVALID,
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
        assert(tested_game->player.position.x == 0);
        assert(tested_game->player.position.y == 0);
        break;
    case 3:
        assert(tested_game->player.position.x == 0);
        assert(tested_game->player.position.y == -1);
        break;
    case 4:
        assert(tested_game->player.position.x == -1);
        assert(tested_game->player.position.y == -1);
        break;
    case 5:
        assert(tested_game->player.position.x == -1);
        assert(tested_game->player.position.y == 0);
        break;
    case 6:
        assert(tested_game->player.position.x == 0);
        assert(tested_game->player.position.y == 0);
        break;
    case 7:
        assert(tested_game->mode == GAME_MODE_EXPLORATION);
        break;
    case 8:
    case 9:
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

    if (!game_init(&game)) {
        fputs("Game initialization failed in test.\n", stderr);
        return EXIT_FAILURE;
    }
    tested_game = &game;

    if (!game_run(&game)) {
        fputs("Game loop failed in test.\n", stderr);
        return EXIT_FAILURE;
    }

    assert(next_action == sizeof(test_actions) / sizeof(test_actions[0]));
    assert(game.mode == GAME_MODE_EXIT);
    assert(game.player.position.x == 0);
    assert(game.player.position.y == 0);

    puts("Game loop tests passed.");
    return EXIT_SUCCESS;
}
