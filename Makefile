CC = gcc
PLATFORM ?= windows
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2
CPPFLAGS = -Iinclude
TARGET = lain.exe
TEST_PHASE2_TARGET = tests/test_phase2.exe
TEST_INPUT_TARGET = tests/test_input.exe
TEST_WORLD_TARGET = tests/test_world.exe
TEST_INVENTORY_TARGET = tests/test_inventory.exe
TEST_COMBAT_TARGET = tests/test_combat.exe
TEST_GAME_COMBAT_TARGET = tests/test_game_combat.exe
TEST_STORY_TARGET = tests/test_story.exe
TEST_NARRATIVE_UI_TARGET = tests/test_narrative_ui.exe
TEST_ENDING_TARGET = tests/test_ending.exe
TEST_SAVE_TARGET = tests/test_save.exe
TEST_SAVE_UI_TARGET = tests/test_save_ui.exe

ifeq ($(PLATFORM),windows)
INPUT_SOURCE = src/input_windows.c
else
$(error Unsupported PLATFORM '$(PLATFORM)'. Phase 1 supports only PLATFORM=windows)
endif

SOURCES = src/main.c src/game.c src/ui.c src/world.c src/inventory.c src/combat.c src/story.c src/save.c $(INPUT_SOURCE)

.PHONY: all clean test

all: $(TARGET)

$(TARGET): $(SOURCES) include/game.h include/game_types.h include/input.h include/inventory.h include/combat.h include/story.h include/ui.h include/world.h include/save.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o "$@"

$(TEST_PHASE2_TARGET): tests/test_phase2.c src/game.c src/ui.c src/world.c src/inventory.c src/combat.c src/story.c src/save.c include/game.h include/game_types.h include/input.h include/inventory.h include/combat.h include/story.h include/ui.h include/world.h include/save.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_phase2.c src/game.c src/ui.c src/world.c src/inventory.c src/combat.c src/story.c src/save.c -o "$@"

$(TEST_INPUT_TARGET): tests/test_input.c src/input_windows.c include/input.h include/game_types.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_input.c src/input_windows.c -o "$@"

$(TEST_WORLD_TARGET): tests/test_world.c src/world.c include/world.h include/game_types.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -DWORLD_TESTING tests/test_world.c src/world.c -o "$@"

$(TEST_INVENTORY_TARGET): tests/test_inventory.c src/inventory.c include/inventory.h include/game_types.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_inventory.c src/inventory.c -o "$@"

$(TEST_COMBAT_TARGET): tests/test_combat.c src/combat.c src/inventory.c include/combat.h include/inventory.h include/game_types.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_combat.c src/combat.c src/inventory.c -o "$@"

$(TEST_GAME_COMBAT_TARGET): tests/test_game_combat.c src/game.c src/ui.c src/world.c src/inventory.c src/combat.c src/story.c src/save.c include/game.h include/game_types.h include/input.h include/inventory.h include/combat.h include/story.h include/ui.h include/world.h include/save.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -DGAME_TESTING tests/test_game_combat.c src/game.c src/ui.c src/world.c src/inventory.c src/combat.c src/story.c src/save.c -o "$@"

$(TEST_STORY_TARGET): tests/test_story.c src/story.c src/world.c src/inventory.c src/combat.c include/story.h include/world.h include/combat.h include/inventory.h include/game_types.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_story.c src/story.c src/world.c src/inventory.c src/combat.c -o "$@"

$(TEST_NARRATIVE_UI_TARGET): tests/test_narrative_ui.c src/game.c src/ui.c src/world.c src/inventory.c src/combat.c src/story.c src/save.c include/game.h include/game_types.h include/input.h include/inventory.h include/combat.h include/story.h include/ui.h include/world.h include/save.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_narrative_ui.c src/game.c src/ui.c src/world.c src/inventory.c src/combat.c src/story.c src/save.c -o "$@"

$(TEST_ENDING_TARGET): tests/test_ending.c src/game.c src/ui.c src/world.c src/inventory.c src/combat.c src/story.c src/save.c include/game.h include/game_types.h include/input.h include/inventory.h include/combat.h include/story.h include/ui.h include/world.h include/save.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_ending.c src/game.c src/ui.c src/world.c src/inventory.c src/combat.c src/story.c src/save.c -o "$@"

$(TEST_SAVE_TARGET): tests/test_save.c src/save.c src/game.c src/ui.c src/world.c src/inventory.c src/combat.c src/story.c include/save.h include/game.h include/game_types.h include/input.h include/inventory.h include/combat.h include/story.h include/ui.h include/world.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_save.c src/save.c src/game.c src/ui.c src/world.c src/inventory.c src/combat.c src/story.c src/input_windows.c -o "$@"

$(TEST_SAVE_UI_TARGET): tests/test_save_ui.c src/game.c src/ui.c src/world.c src/inventory.c src/combat.c src/story.c include/save.h include/game.h include/game_types.h include/input.h include/inventory.h include/combat.h include/story.h include/ui.h include/world.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -DSAVE_FILE_PATH=\"tests/save_ui_test.sav\" tests/test_save_ui.c src/save.c src/game.c src/ui.c src/world.c src/inventory.c src/combat.c src/story.c -o "$@"

test: $(TEST_PHASE2_TARGET) $(TEST_INPUT_TARGET) $(TEST_WORLD_TARGET) $(TEST_INVENTORY_TARGET) $(TEST_COMBAT_TARGET) $(TEST_GAME_COMBAT_TARGET) $(TEST_STORY_TARGET) $(TEST_NARRATIVE_UI_TARGET) $(TEST_ENDING_TARGET) $(TEST_SAVE_TARGET) $(TEST_SAVE_UI_TARGET)
	.\tests\test_input.exe
	.\tests\test_phase2.exe
	.\tests\test_world.exe
	.\tests\test_inventory.exe
	.\tests\test_combat.exe
	.\tests\test_game_combat.exe
	.\tests\test_story.exe
	.\tests\test_narrative_ui.exe
	.\tests\test_ending.exe
	.\tests\test_save.exe
	.\tests\test_save_ui.exe

clean:
	if exist "$(TARGET)" del /Q "$(TARGET)"
	if exist "tests\test_phase2.exe" del /Q "tests\test_phase2.exe"
	if exist "tests\test_input.exe" del /Q "tests\test_input.exe"
	if exist "tests\test_world.exe" del /Q "tests\test_world.exe"
	if exist "tests\test_inventory.exe" del /Q "tests\test_inventory.exe"
	if exist "tests\test_combat.exe" del /Q "tests\test_combat.exe"
	if exist "tests\test_game_combat.exe" del /Q "tests\test_game_combat.exe"
	if exist "tests\test_story.exe" del /Q "tests\test_story.exe"
	if exist "tests\test_narrative_ui.exe" del /Q "tests\test_narrative_ui.exe"
	if exist "tests\test_ending.exe" del /Q "tests\test_ending.exe"
	if exist "tests\test_save.exe" del /Q "tests\test_save.exe"
	if exist "tests\test_save_ui.exe" del /Q "tests\test_save_ui.exe"
