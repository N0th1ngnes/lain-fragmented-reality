#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "game.h"
#include "input.h"

int main(void)
{
    GameState game;

    input_init();

    if (!game_init(&game)) {
        input_shutdown();
        fputs("Failed to initialize the game.\n", stderr);
        return EXIT_FAILURE;
    }

    bool success = game_run(&game);

    input_shutdown();

    if (!success) {
        fputs("The game stopped because its state is invalid.\n", stderr);
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
