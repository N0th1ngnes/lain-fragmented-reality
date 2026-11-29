// All functions and structures explained in corrisponding header file !!!

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>

// idk why i have problems with those libs, termios terminal works fine later... maybe includePath on windows i guess
#include <termios.h>
#include <unistd.h>

#include "input.h"

static struct termios original_terminal;
static bool terminal_initialized;

bool input_init(void)
{
    struct termios terminal;

    if (terminal_initialized)
    {
        return true;
    }
    if (!isatty(STDIN_FILENO))
    {
        return false;
    }
    if (tcgetattr(STDIN_FILENO, &original_terminal) != 0)
    {
        return false;
    }

    terminal = original_terminal;
    terminal.c_lflag &= (tcflag_t) ~(ICANON | ECHO);
    terminal.c_cc[VMIN] = 1;
    terminal.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &terminal) != 0)
    {
        return false;
    }

    terminal_initialized = true;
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
    int key;

    if (!terminal_initialized)
    {
        return INPUT_ACTION_INVALID;
    }

    errno = 0;
    key = getchar();
    if (key == EOF)
    {
        if (ferror(stdin))
        {
            clearerr(stdin);
        }
        return INPUT_ACTION_EXIT;
    }
    return input_action_from_key(key);
}

void input_shutdown(void)
{
    if (terminal_initialized)
    {
        if (tcsetattr(STDIN_FILENO, TCSANOW, &original_terminal) != 0)
        {
            fputs("Failed to restore terminal settings.\n", stderr);
        }
        terminal_initialized = false;
    }
}
