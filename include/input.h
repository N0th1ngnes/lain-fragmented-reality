#ifndef LAIN_INPUT_H
#define LAIN_INPUT_H

#include "game_types.h"

#include <stdbool.h>

//  getting input from keyboard

bool input_init(void);
InputAction get_input(void);
InputAction input_action_from_key(int key);
void input_shutdown(void);

#endif
