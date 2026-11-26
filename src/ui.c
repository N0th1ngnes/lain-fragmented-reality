#include <stdio.h>

#include "ui.h"

void ui_show_main_menu(void)
{
    puts("");
    puts("=== LAIN - FRAGMENTED REALITY ===");
    puts("1. Start new game");
    puts("Q. Exit");
    puts("Press 1 to start or Q to exit.");
}

void ui_show_game_screen(const GameState *game)
{
    puts("");
    puts("=== EXPLORATION PLACEHOLDER ===");
    printf("Player: %s\n", game->player.name);
    printf("Placeholder position: (%d, %d)\n",
           game->player.position.x, game->player.position.y);
    puts("W/A/S/D: move the placeholder position");
    puts("M: return to the main menu");
    puts("Q: exit");
}

void ui_show_invalid_action(GameMode mode)
{
    puts("");
    puts("Invalid input.");

    if (mode == GAME_MODE_MAIN_MENU) {
        puts("Choose 1 to start or Q to exit.");
    } else if (mode == GAME_MODE_EXPLORATION) {
        puts("Use W/A/S/D to move, M for the menu, or Q to exit.");
    }
}

void ui_show_exit_message(void)
{
    puts("");
    puts("Goodbye.");
}
