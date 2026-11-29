#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "echo_save.h"
#include "story.h"
#include "world.h"
#include "inventory.h"

static const char *PRIMARY = "tests/echo_save_test.dat";
static const char *BACKUP = "tests/echo_save_test.bak";
static const char *TEMPORARY = "tests/echo_save_test.tmp";

static void cleanup(void)
{
    remove(PRIMARY);
    remove(BACKUP);
    remove(TEMPORARY);
}

static void write_text(const char *path, const char *text)
{
    FILE *file = fopen(path, "wb");

    assert(file != NULL);
    assert(fputs(text, file) >= 0);
    assert(fclose(file) == 0);
}

int main(void)
{
    EchoState echo = {0};
    EchoState loaded = {0};
    PersistentState persistent;
    NarrativeState before;
    DialogueView view;

    cleanup();
    echo.memories = ECHO_MEMORY_ARCHIVE_SEARCH |
                    ECHO_MEMORY_SIGNAL_REPAIRED |
                    ECHO_MEMORY_MESSAGE_DECODED |
                    ECHO_MEMORY_PHANTOM_DEFEATED;
    assert(echo_state_validate(&echo));
    assert(echo_save_write(&echo, PRIMARY) == ECHO_RESULT_OK);
    assert(echo_save_validate_file(PRIMARY) == ECHO_RESULT_OK);
    assert(echo_save_load(&loaded, PRIMARY) == ECHO_RESULT_OK);
    assert(loaded.memories == echo.memories);

    memset(&persistent, 0, sizeof(persistent));
    assert(story_initialize(&persistent.narrative));
    assert(world_init(&persistent.world));
    assert(inventory_initialize(&persistent.inventory));
    assert(equipment_initialize(&persistent.equipment));
    persistent.player.name[0] = 'T';
    persistent.player.name[1] = '\0';
    persistent.player.base_attributes = (BaseAttributes){100, 50, 10, 5};
    persistent.player.current_hp = 65;
    persistent.player.current_energy = 20;
    persistent.player.level = 1;
    persistent.player.experience = 0;
    before = persistent.narrative;
    assert(story_get_dialogue_view_with_echo(
               &persistent, &loaded, DIALOGUE_ARCHIVE_TERMINAL,
               &view) == STORY_RESULT_OK);
    assert(strstr(view.text, "another timeline") != NULL);
    assert(memcmp(&persistent.narrative, &before, sizeof(before)) == 0);
    assert(!story_final_encounter_available(&persistent));

    echo.memories = ECHO_MEMORY_ARCHIVE_SEARCH;
    assert(echo_save_write(&echo, PRIMARY) == ECHO_RESULT_OK);
    assert(echo_save_load(&loaded, PRIMARY) == ECHO_RESULT_OK);
    assert(loaded.memories == echo.memories);
    assert(echo_save_load(&loaded, BACKUP) == ECHO_RESULT_OK);
    assert((loaded.memories & ECHO_MEMORY_PHANTOM_DEFEATED) != 0);

    cleanup();
    assert(echo_save_load(&loaded, PRIMARY) == ECHO_RESULT_MISSING);

    write_text(PRIMARY, "");
    assert(echo_save_validate_file(PRIMARY) == ECHO_RESULT_MALFORMED);
    write_text(PRIMARY, "SIGNATURE=WRONG\nVERSION=1\nMEMORIES=1\n");
    assert(echo_save_validate_file(PRIMARY) == ECHO_RESULT_VALIDATION_FAILED);
    write_text(PRIMARY, "SIGNATURE=LAIN_ECHO\nVERSION=99\nMEMORIES=1\n");
    assert(echo_save_validate_file(PRIMARY) ==
           ECHO_RESULT_UNSUPPORTED_VERSION);
    write_text(PRIMARY, "SIGNATURE=LAIN_ECHO\nVERSION=1\n");
    assert(echo_save_validate_file(PRIMARY) == ECHO_RESULT_MALFORMED);
    write_text(PRIMARY,
               "SIGNATURE=LAIN_ECHO\nVERSION=1\nMEMORIES=1\nMEMORIES=2\n");
    assert(echo_save_validate_file(PRIMARY) == ECHO_RESULT_MALFORMED);
    write_text(PRIMARY,
               "SIGNATURE=LAIN_ECHO\nVERSION=1\nUNKNOWN_FIELD=1\n");
    assert(echo_save_validate_file(PRIMARY) ==
           ECHO_RESULT_VALIDATION_FAILED);
    write_text(PRIMARY,
               "SIGNATURE=LAIN_ECHO\nVERSION=1\nMEMORIES=18446744073709551616\n");
    assert(echo_save_validate_file(PRIMARY) == ECHO_RESULT_MALFORMED);
    write_text(PRIMARY,
               "SIGNATURE=LAIN_ECHO\nVERSION=1\nMEMORIES=128\n");
    assert(echo_save_validate_file(PRIMARY) ==
           ECHO_RESULT_VALIDATION_FAILED);
    write_text(PRIMARY,
               "SIGNATURE=LAIN_ECHO\nVERSION=1\nMEMORIES=3\n");
    assert(echo_save_validate_file(PRIMARY) ==
           ECHO_RESULT_VALIDATION_FAILED);

    cleanup();
    puts("Echo Save tests passed.");
    return 0;
}
