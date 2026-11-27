#include <stdio.h>

#include "ui.h"

static char tile_symbol(const GameState *game, const MapDefinition *map,
                        Position position)
{
    const MapObjectDefinition *object;
    const MapTransitionDefinition *transition;
    const MapEventDefinition *event;
    TileType tile;

    if (position.x == game->world.position.x &&
        position.y == game->world.position.y) {
        return '@';
    }

    object = world_get_object_at(map, position);
    if (object != NULL) {
        return 'T';
    }

    transition = world_get_transition_at(map, position);
    if (transition != NULL) {
        return '>';
    }

    event = world_get_event_at(map, position);
    if (event != NULL && event->id > WORLD_EVENT_NONE &&
        event->id < WORLD_EVENT_COUNT &&
        (event->policy == WORLD_EVENT_REPEATABLE ||
         !game->world.triggered_events[event->id])) {
        return '!';
    }

    if (!world_get_tile(map, position, &tile)) {
        return '?';
    }

    switch (tile) {
    case TILE_FLOOR:
        return '.';
    case TILE_WALL:
        return '#';
    case TILE_RUBBLE:
        return ':';
    default:
        return '?';
    }
}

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
    const MapDefinition *map;
    const char *zone_name;

    puts("");
    puts("=== EXPLORATION ===");
    if (game == NULL) {
        puts("Game state is unavailable.");
        return;
    }

    printf("Player: %s\n", game->player.name);
    map = world_get_map(game->world.current_map);
    if (map == NULL) {
        puts("The current area is unavailable.");
        return;
    }

    zone_name = world_zone_name(map->zone);
    printf("Area: %s\n", zone_name == NULL ? "Unknown" : zone_name);
    for (size_t y = 0; y < map->height; ++y) {
        putchar('|');
        for (size_t x = 0; x < map->width; ++x) {
            putchar(tile_symbol(game, map,
                                (Position){(int)x, (int)y}));
        }
        puts("|");
    }
    puts("@ You  # Wall  : Rubble  T Terminal  ! Event  > Transition");
    puts("W/A/S/D: move");
    puts("E: interact");
    puts("M: return to the main menu");
    puts("Q: exit");
}

void ui_show_world_result(const WorldActionResult *result)
{
    if (result == NULL) {
        return;
    }
    if (result->event_count > WORLD_ACTION_MAX_TOUCHED_TILES ||
        result->discovered_object_count >
            WORLD_ACTION_MAX_TOUCHED_TILES) {
        puts("Invalid world action result.");
        return;
    }

    switch (result->status) {
    case WORLD_ACTION_MOVED:
        break;
    case WORLD_ACTION_TRANSITIONED: {
        const char *zone_name = world_zone_name(result->destination_zone);
        printf("You entered %s.\n",
               zone_name == NULL ? "an unknown area" : zone_name);
        break;
    }
    case WORLD_ACTION_INTERACTED: {
        const MapObjectDefinition *object =
            world_get_object_by_id(result->object_id);
        if (object != NULL) {
            printf("%s\n", object->message);
        }
        break;
    }
    case WORLD_ACTION_BLOCKED:
        if (result->failure == WORLD_FAILURE_BOUNDARY) {
            puts("You cannot move beyond the map boundary.");
        } else if (result->failure == WORLD_FAILURE_IMPASSABLE_TERRAIN) {
            puts("The way is blocked.");
        } else if (result->failure == WORLD_FAILURE_INVALID_TRANSITION) {
            puts("The transition cannot be used.");
        }
        break;
    case WORLD_ACTION_NO_OBJECT:
        puts("There is nothing here to interact with.");
        break;
    case WORLD_ACTION_ALREADY_USED:
        puts("This object has already been used.");
        break;
    case WORLD_ACTION_INVALID_STATE:
        puts("The world action could not be completed.");
        break;
    }

    for (size_t i = 0; i < result->event_count; ++i) {
        const MapEventDefinition *event =
            world_get_event_by_id(result->event_ids[i]);
        if (event != NULL) {
            puts(event->message);
        }
    }

    for (size_t i = 0; i < result->discovered_object_count; ++i) {
        const MapObjectDefinition *object =
            world_get_object_by_id(result->discovered_object_ids[i]);
        if (object != NULL) {
            printf("Object discovered: %s.\n", object->name);
        }
    }
}

void ui_show_invalid_action(GameMode mode)
{
    puts("");
    puts("Invalid input.");

    if (mode == GAME_MODE_MAIN_MENU) {
        puts("Choose 1 to start or Q to exit.");
    } else if (mode == GAME_MODE_EXPLORATION) {
        puts("Use W/A/S/D to move, E to interact, M for the menu, or Q to exit.");
    }
}

void ui_show_exit_message(void)
{
    puts("");
    puts("Goodbye.");
}
