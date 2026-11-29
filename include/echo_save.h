#ifndef LAIN_ECHO_SAVE_H
#define LAIN_ECHO_SAVE_H

#include "game_types.h"

#define ECHO_FORMAT_SIGNATURE "LAIN_ECHO"
#define ECHO_FORMAT_VERSION 1
#ifndef ECHO_FILE_PATH
#define ECHO_FILE_PATH "saves/echo_01.dat"
#endif

// those are definitions for different story areas to save progress

#define ECHO_MEMORY_ARCHIVE_SEARCH (UINT64_C(1) << 0)
#define ECHO_MEMORY_ARCHIVE_ERASED (UINT64_C(1) << 1)
#define ECHO_MEMORY_SIGNAL_REPAIRED (UINT64_C(1) << 2)
#define ECHO_MEMORY_MESSAGE_DECODED (UINT64_C(1) << 3)
#define ECHO_MEMORY_MESSAGE_PRESERVED (UINT64_C(1) << 4)
#define ECHO_MEMORY_PHANTOM_STARTED (UINT64_C(1) << 5)
#define ECHO_MEMORY_PHANTOM_DEFEATED (UINT64_C(1) << 6)
#define ECHO_MEMORIES_KNOWN_MASK                                   \
    (ECHO_MEMORY_ARCHIVE_SEARCH | ECHO_MEMORY_ARCHIVE_ERASED |     \
     ECHO_MEMORY_SIGNAL_REPAIRED | ECHO_MEMORY_MESSAGE_DECODED |   \
     ECHO_MEMORY_MESSAGE_PRESERVED | ECHO_MEMORY_PHANTOM_STARTED | \
     ECHO_MEMORY_PHANTOM_DEFEATED)

// it's for echo saves ( is another save mechanic in game )

typedef enum
{
    ECHO_RESULT_OK,
    ECHO_RESULT_INVALID_ARGUMENT,
    ECHO_RESULT_MISSING,
    ECHO_RESULT_FILE_READ_ERROR,
    ECHO_RESULT_FILE_WRITE_ERROR,
    ECHO_RESULT_UNSUPPORTED_VERSION,
    ECHO_RESULT_MALFORMED,
    ECHO_RESULT_VALIDATION_FAILED,
    ECHO_RESULT_BACKUP_RECOVERY_FAILED
} EchoResult;

// just predefined for /lain/src/echo_save.c

bool echo_state_validate(const EchoState *echo);
EchoResult echo_save_load(EchoState *echo, const char *path);
EchoResult echo_save_write(const EchoState *echo, const char *path);
EchoResult echo_save_validate_file(const char *path);
bool echo_capture_narrative(EchoState *echo, const NarrativeState *narrative);

#endif
