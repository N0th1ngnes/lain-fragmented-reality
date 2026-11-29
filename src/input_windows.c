// All functions and structures explained in corrisponding header file !!!

#include <ctype.h>
#include <conio.h>
#include <limits.h>

#include "input.h"

bool input_init(void)
{
    return true;
}

InputAction input_action_from_key(int key)
{
    if (key < 0 || key > UCHAR_MAX)
    {
        return INPUT_ACTION_INVALID;
    }

    switch (tolower((unsigned char)key))
    {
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
    case 'i':
        return INPUT_ACTION_OPEN_INVENTORY;
    case 'o':
        return INPUT_ACTION_OPEN_EQUIPMENT;
    case 'n':
        return INPUT_ACTION_NEXT_SELECTION;
    case 'p':
        return INPUT_ACTION_PREVIOUS_SELECTION;
    case 'v':
        return INPUT_ACTION_INSPECT_ITEM;
    case 'u':
        return INPUT_ACTION_USE_ITEM;
    case 'f':
        return INPUT_ACTION_EQUIP_ITEM;
    case 'x':
        return INPUT_ACTION_UNEQUIP_ITEM;
    case 'b':
        return INPUT_ACTION_COMBAT_ATTACK;
    case 'c':
        return INPUT_ACTION_OPEN_ABILITIES;
    case 'r':
        return INPUT_ACTION_ESCAPE_COMBAT;
    case 'g':
        return INPUT_ACTION_CLAIM_COMBAT_REWARD;
    case 't':
        return INPUT_ACTION_USE_ABILITY;
    case 'j':
        return INPUT_ACTION_OPEN_QUEST_LOG;
    case 'y':
        return INPUT_ACTION_OPEN_SAVE_LOAD;
    case 'h':
        return INPUT_ACTION_SAVE_GAME;
    case 'l':
        return INPUT_ACTION_LOAD_GAME;
    default:
        return INPUT_ACTION_INVALID;
    }
}

InputAction get_input(void)
{
    int key = _getch();

    if (key == 0 || key == 0xE0)
    {
        (void)_getch();
        return INPUT_ACTION_INVALID;
    }

    return input_action_from_key(key);
}

void input_shutdown(void)
{
}
