#ifndef LAIN_SAVE_H
#define LAIN_SAVE_H

#include <stdbool.h>

#include "game_types.h"

#define SAVE_FORMAT_SIGNATURE "LAIN_SAVE"
#define SAVE_FORMAT_VERSION 1
#define SAVE_SLOT_COUNT 5
#ifndef SAVE_SLOT_DIRECTORY
#define SAVE_SLOT_DIRECTORY "saves"
#endif

// what we will save

typedef struct
{
    PersistentState persistent;
} SaveData;

// for save/load menu

typedef enum
{
    SAVE_SLOT_EMPTY,
    SAVE_SLOT_OCCUPIED,
    SAVE_SLOT_RECOVERABLE,
    SAVE_SLOT_CORRUPTED
} SaveSlotStatus;

typedef struct
{
    SaveSlotStatus status;
    char player_name[PLAYER_NAME_CAPACITY];
    unsigned int level;
    MapId location;
} SaveSlotInfo;

typedef enum
{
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
bool save_slot_path(unsigned int slot, char *path, size_t path_size);
SaveResult save_get_slot_info(unsigned int slot, SaveSlotInfo *info);
SaveResult save_delete_slot(unsigned int slot);
bool save_build_aux_path(const char *path, const char *suffix,
                         char *auxiliary, size_t auxiliary_size);

#endif
