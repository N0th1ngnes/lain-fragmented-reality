#include <assert.h>
#include <stdio.h>

#include "input.h"

int main(void)
{
    assert(input_action_from_key('1') == INPUT_ACTION_START_NEW_GAME);
    assert(input_action_from_key('q') == INPUT_ACTION_EXIT);
    assert(input_action_from_key('Q') == INPUT_ACTION_EXIT);
    assert(input_action_from_key('w') == INPUT_ACTION_MOVE_UP);
    assert(input_action_from_key('A') == INPUT_ACTION_MOVE_LEFT);
    assert(input_action_from_key('s') == INPUT_ACTION_MOVE_DOWN);
    assert(input_action_from_key('D') == INPUT_ACTION_MOVE_RIGHT);
    assert(input_action_from_key('e') == INPUT_ACTION_INTERACT);
    assert(input_action_from_key('E') == INPUT_ACTION_INTERACT);
    assert(input_action_from_key('m') == INPUT_ACTION_RETURN_TO_MENU);
    assert(input_action_from_key('i') == INPUT_ACTION_OPEN_INVENTORY);
    assert(input_action_from_key('o') == INPUT_ACTION_OPEN_EQUIPMENT);
    assert(input_action_from_key('n') == INPUT_ACTION_NEXT_SELECTION);
    assert(input_action_from_key('p') == INPUT_ACTION_PREVIOUS_SELECTION);
    assert(input_action_from_key('v') == INPUT_ACTION_INSPECT_ITEM);
    assert(input_action_from_key('u') == INPUT_ACTION_USE_ITEM);
    assert(input_action_from_key('f') == INPUT_ACTION_EQUIP_ITEM);
    assert(input_action_from_key('x') == INPUT_ACTION_UNEQUIP_ITEM);
    assert(input_action_from_key('z') == INPUT_ACTION_INVALID);
    assert(input_action_from_key(0xE0) == INPUT_ACTION_INVALID);
    assert(input_action_from_key(-1) == INPUT_ACTION_INVALID);
    assert(input_action_from_key(256) == INPUT_ACTION_INVALID);

    puts("Input mapping tests passed.");
    return 0;
}
