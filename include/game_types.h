#ifndef LAIN_GAME_TYPES_H
#define LAIN_GAME_TYPES_H

#include <stdbool.h>

#define PLAYER_NAME_CAPACITY 32

typedef struct {
    int x;
    int y;
} Position;

typedef struct {
    char name[PLAYER_NAME_CAPACITY];
} PlayerState;

typedef enum {
    MAP_INVALID = -1,
    MAP_RESIDENTIAL_DISTRICT = 0,
    MAP_ABANDONED_CITY,
    MAP_DIGITAL_LABYRINTH,
    MAP_WIRED,
    MAP_DISTORTED_REALITY,
    MAP_COUNT
} MapId;

typedef enum {
    ZONE_INVALID = -1,
    ZONE_RESIDENTIAL_DISTRICT = 0,
    ZONE_ABANDONED_CITY,
    ZONE_DIGITAL_LABYRINTH,
    ZONE_WIRED,
    ZONE_DISTORTED_REALITY,
    ZONE_COUNT
} ZoneId;

typedef enum {
    WORLD_OBJECT_NONE = 0,
    WORLD_OBJECT_RESIDENTIAL_TERMINAL,
    WORLD_OBJECT_ABANDONED_TERMINAL,
    WORLD_OBJECT_LABYRINTH_TERMINAL,
    WORLD_OBJECT_WIRED_TERMINAL,
    WORLD_OBJECT_DISTORTED_TERMINAL,
    WORLD_OBJECT_COUNT
} WorldObjectId;

typedef enum {
    WORLD_EVENT_NONE = 0,
    WORLD_EVENT_RESIDENTIAL_TRACE,
    WORLD_EVENT_RESIDENTIAL_GATE,
    WORLD_EVENT_ABANDONED_ARRIVAL,
    WORLD_EVENT_ABANDONED_TRACE,
    WORLD_EVENT_LABYRINTH_FRAGMENT,
    WORLD_EVENT_WIRED_PULSE,
    WORLD_EVENT_DISTORTED_MEMORY,
    WORLD_EVENT_COUNT
} WorldEventId;

typedef struct {
    MapId current_map;
    Position position;
    bool triggered_events[WORLD_EVENT_COUNT];
    bool discovered_objects[WORLD_OBJECT_COUNT];
    bool interacted_objects[WORLD_OBJECT_COUNT];
} WorldState;

typedef enum {
    GAME_MODE_MAIN_MENU,
    GAME_MODE_EXPLORATION,
    GAME_MODE_EXIT
} GameMode;

typedef enum {
    INPUT_ACTION_INVALID,
    INPUT_ACTION_START_NEW_GAME,
    INPUT_ACTION_EXIT,
    INPUT_ACTION_MOVE_UP,
    INPUT_ACTION_MOVE_LEFT,
    INPUT_ACTION_MOVE_DOWN,
    INPUT_ACTION_MOVE_RIGHT,
    INPUT_ACTION_INTERACT,
    INPUT_ACTION_RETURN_TO_MENU
} InputAction;

typedef struct {
    GameMode mode;
    PlayerState player;
    WorldState world;
} GameState;

#endif
