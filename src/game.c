#include "game.h"
#include "input.h"
#include "ui.h"
#include "world.h"

static bool start_new_game(GameState *game)
{
    if (!world_init(&game->world)) {
        return false;
    }

    game->mode = GAME_MODE_EXPLORATION;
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

bool game_init(GameState *game)
{
    GameState initial = {
        .mode = GAME_MODE_MAIN_MENU,
        .player = {
            .name = "Wanderer"
        }
    };

    if (game == NULL || !world_init(&initial.world)) {
        return false;
    }

    *game = initial;
    return true;
}

bool game_run(GameState *game)
{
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
            } else if (action == INPUT_ACTION_EXIT) {
                game->mode = GAME_MODE_EXIT;
            } else {
                ui_show_invalid_action(game->mode);
            }
            break;
        case GAME_MODE_EXPLORATION: {
            Direction direction;

            ui_show_game_screen(game);
            action = get_input();
            if (direction_from_action(action, &direction)) {
                WorldActionResult result = world_move(&game->world, direction);
                ui_show_world_result(&result);
            } else if (action == INPUT_ACTION_INTERACT) {
                WorldActionResult result = world_interact(&game->world);
                ui_show_world_result(&result);
            } else if (action == INPUT_ACTION_RETURN_TO_MENU) {
                game->mode = GAME_MODE_MAIN_MENU;
            } else if (action == INPUT_ACTION_EXIT) {
                game->mode = GAME_MODE_EXIT;
            } else {
                ui_show_invalid_action(game->mode);
            }
            break;
        }
        case GAME_MODE_EXIT:
            break;
        default:
            return false;
        }
    }

    ui_show_exit_message();
    return true;
}
