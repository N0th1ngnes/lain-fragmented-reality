CC = gcc
PLATFORM ?= windows
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2
CPPFLAGS = -Iinclude
TARGET = lain.exe
TEST_PHASE2_TARGET = tests/test_phase2.exe
TEST_INPUT_TARGET = tests/test_input.exe

ifeq ($(PLATFORM),windows)
INPUT_SOURCE = src/input_windows.c
else
$(error Unsupported PLATFORM '$(PLATFORM)'. Phase 1 supports only PLATFORM=windows)
endif

SOURCES = src/main.c src/game.c src/ui.c $(INPUT_SOURCE)

.PHONY: all clean test

all: $(TARGET)

$(TARGET): $(SOURCES) include/game.h include/game_types.h include/input.h include/ui.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o "$@"

$(TEST_PHASE2_TARGET): tests/test_phase2.c src/game.c src/ui.c include/game.h include/game_types.h include/input.h include/ui.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_phase2.c src/game.c src/ui.c -o "$@"

$(TEST_INPUT_TARGET): tests/test_input.c src/input_windows.c include/input.h include/game_types.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_input.c src/input_windows.c -o "$@"

test: $(TEST_PHASE2_TARGET) $(TEST_INPUT_TARGET)
	.\tests\test_input.exe
	.\tests\test_phase2.exe

clean:
	if exist "$(TARGET)" del /Q "$(TARGET)"
	if exist "tests\test_phase2.exe" del /Q "tests\test_phase2.exe"
	if exist "tests\test_input.exe" del /Q "tests\test_input.exe"
