// All functions and structures explained in corrisponding header file !!!

#include "echo_save.h"

#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "story.h"

#define ECHO_LINE_SIZE 256

bool echo_state_validate(const EchoState *echo)
{
    return echo != NULL &&
           (echo->memories & ~ECHO_MEMORIES_KNOWN_MASK) == 0 &&
           (echo->memories &
            (ECHO_MEMORY_ARCHIVE_SEARCH | ECHO_MEMORY_ARCHIVE_ERASED)) !=
               (ECHO_MEMORY_ARCHIVE_SEARCH | ECHO_MEMORY_ARCHIVE_ERASED) &&
           (echo->memories &
            (ECHO_MEMORY_MESSAGE_DECODED | ECHO_MEMORY_MESSAGE_PRESERVED)) !=
               (ECHO_MEMORY_MESSAGE_DECODED | ECHO_MEMORY_MESSAGE_PRESERVED);
}

static EchoResult parse_echo_file(FILE *file, EchoState *echo)
{
    char line[ECHO_LINE_SIZE];
    bool signature = false;
    bool version = false;
    bool memories = false;
    EchoState candidate = {0};

    if (file == NULL || echo == NULL)
    {
        return ECHO_RESULT_INVALID_ARGUMENT;
    }

    while (fgets(line, sizeof(line), file) != NULL)
    {
        char *equals;
        char *key;
        char *value;
        size_t length = strlen(line);

        if (strchr(line, '\n') == NULL && !feof(file))
        {
            return ECHO_RESULT_MALFORMED;
        }
        while (length > 0 &&
               (line[length - 1] == '\n' || line[length - 1] == '\r'))
        {
            line[--length] = '\0';
        }
        if (line[0] == '\0')
        {
            return ECHO_RESULT_MALFORMED;
        }
        equals = strchr(line, '=');
        if (equals == NULL || equals == line || equals[1] == '\0')
        {
            return ECHO_RESULT_MALFORMED;
        }
        *equals = '\0';
        key = line;
        value = equals + 1;

        if (strcmp(key, "SIGNATURE") == 0)
        {
            if (signature ||
                strcmp(value, ECHO_FORMAT_SIGNATURE) != 0)
            {
                return ECHO_RESULT_VALIDATION_FAILED;
            }
            signature = true;
        }
        else if (strcmp(key, "VERSION") == 0)
        {
            char *end;
            unsigned long parsed;

            if (version)
            {
                return ECHO_RESULT_MALFORMED;
            }
            errno = 0;
            parsed = strtoul(value, &end, 10);
            if (errno == ERANGE || end == value || *end != '\0')
            {
                return ECHO_RESULT_MALFORMED;
            }
            if (parsed != ECHO_FORMAT_VERSION)
            {
                return ECHO_RESULT_UNSUPPORTED_VERSION;
            }
            version = true;
        }
        else if (strcmp(key, "MEMORIES") == 0)
        {
            char *end;
            unsigned long long parsed;

            if (memories)
            {
                return ECHO_RESULT_MALFORMED;
            }
            if (value[0] == '-')
            {
                return ECHO_RESULT_MALFORMED;
            }
            errno = 0;
            parsed = strtoull(value, &end, 10);
            if (errno == ERANGE || end == value || *end != '\0' ||
                parsed > UINT64_MAX)
            {
                return ECHO_RESULT_MALFORMED;
            }
            candidate.memories = (uint64_t)parsed;
            if (!echo_state_validate(&candidate))
            {
                return ECHO_RESULT_VALIDATION_FAILED;
            }
            memories = true;
        }
        else
        {
            return ECHO_RESULT_VALIDATION_FAILED;
        }
    }

    if (ferror(file))
    {
        return ECHO_RESULT_FILE_READ_ERROR;
    }
    if (!signature || !version || !memories)
    {
        return ECHO_RESULT_MALFORMED;
    }
    *echo = candidate;
    return ECHO_RESULT_OK;
}

EchoResult echo_save_validate_file(const char *path)
{
    FILE *file;
    EchoState echo;
    EchoResult result;

    if (path == NULL)
    {
        return ECHO_RESULT_INVALID_ARGUMENT;
    }
    file = fopen(path, "rb");
    if (file == NULL)
    {
        return errno == ENOENT ? ECHO_RESULT_MISSING
                               : ECHO_RESULT_FILE_READ_ERROR;
    }
    result = parse_echo_file(file, &echo);
    fclose(file);
    return result;
}

EchoResult echo_save_load(EchoState *echo, const char *path)
{
    FILE *file;
    EchoResult result;

    if (echo == NULL || path == NULL)
    {
        return ECHO_RESULT_INVALID_ARGUMENT;
    }
    file = fopen(path, "rb");
    if (file == NULL)
    {
        return errno == ENOENT ? ECHO_RESULT_MISSING
                               : ECHO_RESULT_FILE_READ_ERROR;
    }
    {
        EchoState candidate = {0};

        result = parse_echo_file(file, &candidate);
        fclose(file);
        if (result == ECHO_RESULT_OK)
        {
            *echo = candidate;
        }
    }
    return result;
}

EchoResult echo_save_write(const EchoState *echo, const char *path)
{
    char temporary_path[1024];
    char backup_path[1024];
    FILE *file;
    size_t length;
    bool primary_existed;

    if (echo == NULL || path == NULL ||
        !echo_state_validate(echo))
    {
        return echo == NULL ? ECHO_RESULT_INVALID_ARGUMENT
                            : ECHO_RESULT_VALIDATION_FAILED;
    }
    length = strlen(path);
    if (length < 4 || strcmp(path + length - 4, ".dat") != 0 ||
        length + 5 > sizeof(temporary_path))
    {
        return ECHO_RESULT_INVALID_ARGUMENT;
    }
    (void)snprintf(temporary_path, sizeof(temporary_path), "%.*s.tmp",
                   (int)(length - 4), path);
    (void)snprintf(backup_path, sizeof(backup_path), "%.*s.bak",
                   (int)(length - 4), path);

    file = fopen(temporary_path, "wb");
    if (file == NULL)
    {
        return ECHO_RESULT_FILE_WRITE_ERROR;
    }
    if (fprintf(file, "SIGNATURE=%s\n", ECHO_FORMAT_SIGNATURE) < 0 ||
        fprintf(file, "VERSION=%d\n", ECHO_FORMAT_VERSION) < 0 ||
        fprintf(file, "MEMORIES=%" PRIu64 "\n", echo->memories) < 0 ||
        fflush(file) != 0)
    {
        fclose(file);
        remove(temporary_path);
        return ECHO_RESULT_FILE_WRITE_ERROR;
    }
    if (fclose(file) != 0)
    {
        remove(temporary_path);
        return ECHO_RESULT_FILE_WRITE_ERROR;
    }
    if (echo_save_validate_file(temporary_path) != ECHO_RESULT_OK)
    {
        remove(temporary_path);
        return ECHO_RESULT_VALIDATION_FAILED;
    }

    file = fopen(path, "rb");
    primary_existed = file != NULL;
    if (primary_existed)
    {
        fclose(file);
    }
    else if (errno != ENOENT)
    {
        remove(temporary_path);
        return ECHO_RESULT_FILE_WRITE_ERROR;
    }
    if (remove(backup_path) != 0 && errno != ENOENT)
    {
        remove(temporary_path);
        return ECHO_RESULT_FILE_WRITE_ERROR;
    }
    if (primary_existed && rename(path, backup_path) != 0)
    {
        remove(temporary_path);
        return ECHO_RESULT_FILE_WRITE_ERROR;
    }
    if (rename(temporary_path, path) != 0)
    {
        if (primary_existed)
        {
            (void)rename(backup_path, path);
        }
        remove(temporary_path);
        return ECHO_RESULT_FILE_WRITE_ERROR;
    }
    return ECHO_RESULT_OK;
}

bool echo_capture_narrative(EchoState *echo,
                            const NarrativeState *narrative)
{
    if (echo == NULL || narrative == NULL ||
        !story_validate(narrative) ||
        (narrative->story_flags & ~STORY_FLAGS_KNOWN_MASK) != 0)
    {
        return false;
    }

    if (narrative->story_flags & STORY_FLAG_ARCHIVE_SEARCH_ACCEPTED)
    {
        echo->memories |= ECHO_MEMORY_ARCHIVE_SEARCH;
    }
    if (narrative->story_flags & STORY_FLAG_ARCHIVE_ERASED)
    {
        echo->memories |= ECHO_MEMORY_ARCHIVE_ERASED;
    }
    if (narrative->story_flags & STORY_FLAG_SIGNAL_REPAIRED)
    {
        echo->memories |= ECHO_MEMORY_SIGNAL_REPAIRED;
    }
    if (narrative->story_flags & STORY_FLAG_MESSAGE_DECODED)
    {
        echo->memories |= ECHO_MEMORY_MESSAGE_DECODED;
    }
    if (narrative->story_flags & STORY_FLAG_MESSAGE_PRESERVED)
    {
        echo->memories |= ECHO_MEMORY_MESSAGE_PRESERVED;
    }
    if (narrative->story_flags &
        STORY_FLAG_WIRED_PHANTOM_ENCOUNTER_STARTED)
    {
        echo->memories |= ECHO_MEMORY_PHANTOM_STARTED;
    }
    if (narrative->story_flags & STORY_FLAG_WIRED_PHANTOM_DEFEATED)
    {
        echo->memories |= ECHO_MEMORY_PHANTOM_DEFEATED;
    }
    return echo_state_validate(echo);
}
