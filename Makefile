ifeq ($(origin CC),default)
CC = gcc
endif
ifeq ($(OS),Windows_NT)
PLATFORM ?= windows
else
PLATFORM ?= linux
endif
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2
CPPFLAGS = -Iinclude

ifeq ($(PLATFORM),windows)
INPUT_SOURCE = src/input_windows.c
EXE_SUFFIX = .exe
RUN_TEST = .\$(subst /,\,$(1))
else ifeq ($(PLATFORM),linux)
INPUT_SOURCE = src/input_linux.c
EXE_SUFFIX =
RUN_TEST = ./$(1)
else
$(error Unsupported PLATFORM '$(PLATFORM)'. Use PLATFORM=windows or PLATFORM=linux)
endif

TARGET = lain$(EXE_SUFFIX)
TEST_PHASE2_TARGET = tests/test_phase2$(EXE_SUFFIX)
TEST_INPUT_TARGET = tests/test_input$(EXE_SUFFIX)
TEST_WORLD_TARGET = tests/test_world$(EXE_SUFFIX)
TEST_INVENTORY_TARGET = tests/test_inventory$(EXE_SUFFIX)
TEST_COMBAT_TARGET = tests/test_combat$(EXE_SUFFIX)
TEST_GAME_COMBAT_TARGET = tests/test_game_combat$(EXE_SUFFIX)
TEST_STORY_TARGET = tests/test_story$(EXE_SUFFIX)
TEST_NARRATIVE_UI_TARGET = tests/test_narrative_ui$(EXE_SUFFIX)
TEST_ENDING_TARGET = tests/test_ending$(EXE_SUFFIX)
TEST_SAVE_TARGET = tests/test_save$(EXE_SUFFIX)
TEST_SAVE_UI_TARGET = tests/test_save_ui$(EXE_SUFFIX)
TEST_ECHO_SAVE_TARGET = tests/test_echo_save$(EXE_SUFFIX)
TEST_MULTI_SLOT_TARGET = tests/test_multi_slot_save$(EXE_SUFFIX)

SOURCES = src/main.c src/game.c src/ui.c src/world.c src/inventory.c src/combat.c src/story.c src/save.c src/echo_save.c $(INPUT_SOURCE)

.PHONY: all clean test

all: $(TARGET)

$(TARGET): $(SOURCES) include/game.h include/game_types.h include/input.h include/inventory.h include/combat.h include/story.h include/ui.h include/world.h include/save.h include/echo_save.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o "$@"

$(TEST_PHASE2_TARGET): tests/test_phase2.c src/game.c src/ui.c src/world.c src/inventory.c src/combat.c src/story.c src/save.c src/echo_save.c include/game.h include/game_types.h include/input.h include/inventory.h include/combat.h include/story.h include/ui.h include/world.h include/save.h include/echo_save.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -DGAME_TESTING tests/test_phase2.c src/game.c src/ui.c src/world.c src/inventory.c src/combat.c src/story.c src/save.c src/echo_save.c -o "$@"

$(TEST_INPUT_TARGET): tests/test_input.c $(INPUT_SOURCE) include/input.h include/game_types.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_input.c $(INPUT_SOURCE) -o "$@"

$(TEST_WORLD_TARGET): tests/test_world.c src/world.c include/world.h include/game_types.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -DWORLD_TESTING tests/test_world.c src/world.c -o "$@"

$(TEST_INVENTORY_TARGET): tests/test_inventory.c src/inventory.c include/inventory.h include/game_types.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_inventory.c src/inventory.c -o "$@"

$(TEST_COMBAT_TARGET): tests/test_combat.c src/combat.c src/inventory.c include/combat.h include/inventory.h include/game_types.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_combat.c src/combat.c src/inventory.c -o "$@"

$(TEST_GAME_COMBAT_TARGET): tests/test_game_combat.c src/game.c src/ui.c src/world.c src/inventory.c src/combat.c src/story.c src/save.c src/echo_save.c include/game.h include/game_types.h include/input.h include/inventory.h include/combat.h include/story.h include/ui.h include/world.h include/save.h include/echo_save.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -DGAME_TESTING tests/test_game_combat.c src/game.c src/ui.c src/world.c src/inventory.c src/combat.c src/story.c src/save.c src/echo_save.c -o "$@"

$(TEST_STORY_TARGET): tests/test_story.c src/story.c src/world.c src/inventory.c src/combat.c include/story.h include/world.h include/combat.h include/inventory.h include/game_types.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_story.c src/story.c src/world.c src/inventory.c src/combat.c -o "$@"

$(TEST_NARRATIVE_UI_TARGET): tests/test_narrative_ui.c src/game.c src/ui.c src/world.c src/inventory.c src/combat.c src/story.c src/save.c src/echo_save.c include/game.h include/game_types.h include/input.h include/inventory.h include/combat.h include/story.h include/ui.h include/world.h include/save.h include/echo_save.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -DGAME_TESTING tests/test_narrative_ui.c src/game.c src/ui.c src/world.c src/inventory.c src/combat.c src/story.c src/save.c src/echo_save.c -o "$@"

$(TEST_ENDING_TARGET): tests/test_ending.c src/game.c src/ui.c src/world.c src/inventory.c src/combat.c src/story.c src/save.c src/echo_save.c include/game.h include/game_types.h include/input.h include/inventory.h include/combat.h include/story.h include/ui.h include/world.h include/save.h include/echo_save.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -DGAME_TESTING tests/test_ending.c src/game.c src/ui.c src/world.c src/inventory.c src/combat.c src/story.c src/save.c src/echo_save.c -o "$@"

$(TEST_SAVE_TARGET): tests/test_save.c src/save.c src/game.c src/ui.c src/world.c src/inventory.c src/combat.c src/story.c src/echo_save.c include/save.h include/echo_save.h include/game.h include/game_types.h include/input.h include/inventory.h include/combat.h include/story.h include/ui.h include/world.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -DGAME_TESTING -DSAVE_SLOT_DIRECTORY=\"tests\" tests/test_save.c src/save.c src/game.c src/ui.c src/world.c src/inventory.c src/combat.c src/story.c src/echo_save.c $(INPUT_SOURCE) -o "$@"

$(TEST_SAVE_UI_TARGET): tests/test_save_ui.c src/game.c src/ui.c src/world.c src/inventory.c src/combat.c src/story.c src/echo_save.c include/save.h include/echo_save.h include/game.h include/game_types.h include/input.h include/inventory.h include/combat.h include/story.h include/ui.h include/world.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -DGAME_TESTING -DSAVE_SLOT_DIRECTORY=\"tests\" tests/test_save_ui.c src/save.c src/game.c src/ui.c src/world.c src/inventory.c src/combat.c src/story.c src/echo_save.c -o "$@"

$(TEST_ECHO_SAVE_TARGET): tests/test_echo_save.c src/echo_save.c src/story.c src/world.c src/inventory.c src/combat.c include/echo_save.h include/story.h include/game_types.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_echo_save.c src/echo_save.c src/story.c src/world.c src/inventory.c src/combat.c -o "$@"

$(TEST_MULTI_SLOT_TARGET): tests/test_multi_slot_save.c src/save.c src/game.c src/ui.c src/world.c src/inventory.c src/combat.c src/story.c src/echo_save.c include/save.h include/game.h include/game_types.h include/input.h include/inventory.h include/combat.h include/story.h include/ui.h include/world.h include/echo_save.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -DGAME_TESTING -DSAVE_SLOT_DIRECTORY=\"tests\" tests/test_multi_slot_save.c src/save.c src/game.c src/ui.c src/world.c src/inventory.c src/combat.c src/story.c src/echo_save.c $(INPUT_SOURCE) -o "$@"

test: $(TEST_PHASE2_TARGET) $(TEST_INPUT_TARGET) $(TEST_WORLD_TARGET) $(TEST_INVENTORY_TARGET) $(TEST_COMBAT_TARGET) $(TEST_GAME_COMBAT_TARGET) $(TEST_STORY_TARGET) $(TEST_NARRATIVE_UI_TARGET) $(TEST_ENDING_TARGET) $(TEST_SAVE_TARGET) $(TEST_SAVE_UI_TARGET) $(TEST_ECHO_SAVE_TARGET) $(TEST_MULTI_SLOT_TARGET)
	$(call RUN_TEST,$(TEST_PHASE2_TARGET))
	$(call RUN_TEST,$(TEST_INPUT_TARGET))
	$(call RUN_TEST,$(TEST_WORLD_TARGET))
	$(call RUN_TEST,$(TEST_INVENTORY_TARGET))
	$(call RUN_TEST,$(TEST_COMBAT_TARGET))
	$(call RUN_TEST,$(TEST_GAME_COMBAT_TARGET))
	$(call RUN_TEST,$(TEST_STORY_TARGET))
	$(call RUN_TEST,$(TEST_NARRATIVE_UI_TARGET))
	$(call RUN_TEST,$(TEST_ENDING_TARGET))
	$(call RUN_TEST,$(TEST_SAVE_TARGET))
	$(call RUN_TEST,$(TEST_SAVE_UI_TARGET))
	$(call RUN_TEST,$(TEST_ECHO_SAVE_TARGET))
	$(call RUN_TEST,$(TEST_MULTI_SLOT_TARGET))

clean:
ifeq ($(PLATFORM),windows)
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
	if exist "tests\test_echo_save.exe" del /Q "tests\test_echo_save.exe"
	if exist "tests\test_multi_slot_save.exe" del /Q "tests\test_multi_slot_save.exe"
else
	rm -f "$(TARGET)"
	rm -f tests/test_phase2 tests/test_input tests/test_world tests/test_inventory
	rm -f tests/test_combat tests/test_game_combat tests/test_story
	rm -f tests/test_narrative_ui tests/test_ending tests/test_save tests/test_save_ui
	rm -f tests/test_echo_save tests/test_multi_slot_save
endif
