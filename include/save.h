#ifndef LAIN_SAVE_H
#define LAIN_SAVE_H

#include <stdbool.h>

#include "game_types.h"

#define SAVE_FORMAT_SIGNATURE "LAIN_SAVE"
#define SAVE_FORMAT_VERSION 1
#ifndef SAVE_FILE_PATH
#define SAVE_FILE_PATH "saves/save_01.sav"
#endif

typedef struct {
    PersistentState persistent;
} SaveData;

typedef enum {
    SAVE_RESULT_OK,
    SAVE_RESULT_INVALID_ARGUMENT,
    SAVE_RESULT_ACTIVE_COMBAT,
    SAVE_RESULT_INVALID_STATE,
    SAVE_RESULT_FILE_NOT_FOUND,
    SAVE_RESULT_FILE_READ_ERROR,
    SAVE_RESULT_FILE_WRITE_ERROR,
    SAVE_RESULT_UNSUPPORTED_VERSION,
    SAVE_RESULT_MALFORMED_SAVE,
    SAVE_RESULT_VALIDATION_FAILED,
    SAVE_RESULT_BACKUP_RECOVERY_FAILED
} SaveResult;

bool save_capture(const GameState *game, SaveData *save);
SaveResult save_write(const GameState *game, const char *path);
SaveResult save_load(GameState *game, const char *path);
SaveResult save_validate_file(const char *path);

#endif
