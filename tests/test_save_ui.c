#include <assert.h>
#include <stdio.h>

#include "game.h"
#include "input.h"
#include "save.h"

static const InputAction save_load_actions[] = {
    INPUT_ACTION_START_NEW_GAME,
    INPUT_ACTION_OPEN_SAVE_LOAD,
    INPUT_ACTION_SAVE_GAME,
    INPUT_ACTION_LOAD_GAME,
    INPUT_ACTION_UNEQUIP_ITEM,
    INPUT_ACTION_RETURN_TO_MENU,
    INPUT_ACTION_USE_ABILITY,
    INPUT_ACTION_LOAD_GAME,
    INPUT_ACTION_RETURN_TO_MENU,
    INPUT_ACTION_EXIT
};
static const InputAction quit_from_save_load_actions[] = {
    INPUT_ACTION_OPEN_SAVE_LOAD,
    INPUT_ACTION_EXIT
};

static const InputAction main_menu_load_actions[] = {
    INPUT_ACTION_LOAD_GAME,
    INPUT_ACTION_RETURN_TO_MENU,
    INPUT_ACTION_LOAD_GAME,
    INPUT_ACTION_NEXT_SELECTION,
    INPUT_ACTION_SAVE_GAME,
    INPUT_ACTION_LOAD_GAME,
    INPUT_ACTION_EXIT
};
static const GameMode main_menu_load_modes[] = {
    GAME_MODE_MAIN_MENU,
    GAME_MODE_SAVE_LOAD,
    GAME_MODE_MAIN_MENU,
    GAME_MODE_SAVE_LOAD,
    GAME_MODE_SAVE_LOAD,
    GAME_MODE_SAVE_LOAD,
    GAME_MODE_EXPLORATION
};

static size_t next_action;
static size_t action_count;
static const InputAction *active_actions;
static GameState *active_game;

InputAction get_input(void)
{
    assert(active_game != NULL);
    assert(next_action < action_count);

    if (active_actions == save_load_actions) {
        switch (next_action) {
        case 0:
            assert(active_game->mode == GAME_MODE_MAIN_MENU);
            break;
        case 1:
            assert(active_game->mode == GAME_MODE_EXPLORATION);
            active_game->persistent.player.current_hp = 83;
            break;
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
            assert(active_game->mode == GAME_MODE_SAVE_LOAD);
            break;
        case 9:
            assert(active_game->mode == GAME_MODE_EXPLORATION);
            assert(active_game->persistent.player.current_hp == 83);
            break;
        default:
            assert(false);
        }
    } else if (active_actions == main_menu_load_actions) {
        assert(active_game->mode == main_menu_load_modes[next_action]);
        if (next_action == 6) {
            assert(active_game->persistent.player.current_hp == 83);
        }
        return active_actions[next_action++];
    } else {
        assert(active_game->mode == (next_action == 0
                                         ? GAME_MODE_EXPLORATION
                                         : GAME_MODE_SAVE_LOAD));
    }

    if (active_actions[next_action] == INPUT_ACTION_LOAD_GAME) {
        char path[128];
        assert(save_slot_path(1, path, sizeof(path)));
        FILE *file = fopen(path, "rb");

        assert(file != NULL);
        assert(fclose(file) == 0);
        active_game->persistent.player.current_hp = 1;
    }
    return active_actions[next_action++];
}

int main(void)
{
    GameState game;
    char path[128];

    assert(save_slot_path(1, path, sizeof(path)));
    remove(path);
    remove("tests/save_ui_test.tmp");
    remove("tests/save_ui_test.bak");
    assert(game_init(&game));
    active_game = &game;
    active_actions = save_load_actions;
    action_count = sizeof(save_load_actions) / sizeof(save_load_actions[0]);

    assert(game_run(&game));
    assert(next_action ==
           action_count);
    assert(game.mode == GAME_MODE_EXIT);
    assert(game.persistent.player.current_hp == 83);
    remove(path);
    remove("tests/save_ui_test.tmp");
    remove("tests/save_ui_test.bak");

    assert(game_init(&game));
    game.mode = GAME_MODE_EXPLORATION;
    active_game = &game;
    active_actions = quit_from_save_load_actions;
    action_count = sizeof(quit_from_save_load_actions) /
                   sizeof(quit_from_save_load_actions[0]);
    next_action = 0;
    assert(game_run(&game));
    assert(next_action == action_count);
    assert(game.mode == GAME_MODE_EXIT);

    remove(path);
    remove("tests/save_ui_test.tmp");
    remove("tests/save_ui_test.bak");
    assert(save_slot_path(2, path, sizeof(path)));
    remove(path);
    remove("tests/save_02.bak");
    assert(game_init(&game));
    game.persistent.player.current_hp = 83;
    assert(save_write(&game, path) == SAVE_RESULT_OK);
    assert(game_init(&game));
    active_actions = main_menu_load_actions;
    action_count = sizeof(main_menu_load_actions) / sizeof(main_menu_load_actions[0]);
    next_action = 0;
    assert(game_run(&game));
    assert(next_action == action_count);
    assert(game.mode == GAME_MODE_EXIT);
    assert(game.persistent.player.current_hp == 83);
    assert(save_delete_slot(2) == SAVE_RESULT_OK);

    puts("Save/load UI routing tests passed.");
    return 0;
}
