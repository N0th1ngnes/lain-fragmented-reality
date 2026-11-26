#ifndef LAIN_GAME_TYPES_H
#define LAIN_GAME_TYPES_H

#define PLAYER_NAME_CAPACITY 32

typedef struct {
    int x;
    int y;
} Position;

typedef struct {
    char name[PLAYER_NAME_CAPACITY];
    Position position;
} PlayerState;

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
    INPUT_ACTION_RETURN_TO_MENU
} InputAction;

typedef struct {
    GameMode mode;
    PlayerState player;
} GameState;

#endif
