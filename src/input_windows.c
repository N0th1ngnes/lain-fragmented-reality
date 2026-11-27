#include <ctype.h>
#include <conio.h>
#include <limits.h>

#include "input.h"

void input_init(void)
{
}

InputAction input_action_from_key(int key)
{
    if (key < 0 || key > UCHAR_MAX) {
        return INPUT_ACTION_INVALID;
    }

    switch (tolower((unsigned char)key)) {
    case '1':
        return INPUT_ACTION_START_NEW_GAME;
    case 'q':
        return INPUT_ACTION_EXIT;
    case 'w':
        return INPUT_ACTION_MOVE_UP;
    case 'a':
        return INPUT_ACTION_MOVE_LEFT;
    case 's':
        return INPUT_ACTION_MOVE_DOWN;
    case 'd':
        return INPUT_ACTION_MOVE_RIGHT;
    case 'e':
        return INPUT_ACTION_INTERACT;
    case 'm':
        return INPUT_ACTION_RETURN_TO_MENU;
    default:
        return INPUT_ACTION_INVALID;
    }
}

InputAction get_input(void)
{
    int key = _getch();

    if (key == 0 || key == 0xE0) {
        (void)_getch();
        return INPUT_ACTION_INVALID;
    }

    return input_action_from_key(key);
}

void input_shutdown(void)
{
}
