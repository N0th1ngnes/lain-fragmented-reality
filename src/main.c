#include <stdio.h>

#include "input.h"

int main(void)
{
    input_init();

    puts("LAIN input check: press any key.");
    (void)get_input();

    input_shutdown();
    puts("Input received. The game is not implemented yet.");
    return 0;
}
