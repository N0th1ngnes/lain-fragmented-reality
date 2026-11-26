#include <stddef.h>
#include <limits.h>

#include "game.h"
#include "input.h"
#include "ui.h"

static void start_new_game(GameState *game)
{
    game->player.position.x = 0;
    game->player.position.y = 0;
    game->mode = GAME_MODE_EXPLORATION;
}

static void move_player(PlayerState *player, InputAction action)
{
    switch (action) {
    case INPUT_ACTION_MOVE_UP:
        if (player->position.y > INT_MIN) {
            --player->position.y;
        }
        break;
    case INPUT_ACTION_MOVE_LEFT:
        if (player->position.x > INT_MIN) {
            --player->position.x;
        }
        break;
    case INPUT_ACTION_MOVE_DOWN:
        if (player->position.y < INT_MAX) {
            ++player->position.y;
        }
        break;
    case INPUT_ACTION_MOVE_RIGHT:
        if (player->position.x < INT_MAX) {
            ++player->position.x;
        }
        break;
    default:
        break;
    }
}

bool game_init(GameState *game)
{
    if (game == NULL) {
        return false;
    }

    *game = (GameState){
        .mode = GAME_MODE_MAIN_MENU,
        .player = {
            .name = "Wanderer",
            .position = {0, 0}
        }
    };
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
                start_new_game(game);
            } else if (action == INPUT_ACTION_EXIT) {
                game->mode = GAME_MODE_EXIT;
            } else {
                ui_show_invalid_action(game->mode);
            }
            break;
        case GAME_MODE_EXPLORATION:
            ui_show_game_screen(game);
            action = get_input();
            if (action >= INPUT_ACTION_MOVE_UP &&
                action <= INPUT_ACTION_MOVE_RIGHT) {
                move_player(&game->player, action);
            } else if (action == INPUT_ACTION_RETURN_TO_MENU) {
                game->mode = GAME_MODE_MAIN_MENU;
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
