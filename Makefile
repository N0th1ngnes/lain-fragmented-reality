CC = gcc
PLATFORM ?= windows
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2
CPPFLAGS = -Iinclude
TARGET = lain.exe

ifeq ($(PLATFORM),windows)
INPUT_SOURCE = src/input_windows.c
else
$(error Unsupported PLATFORM '$(PLATFORM)'. Phase 1 supports only PLATFORM=windows)
endif

SOURCES = src/main.c $(INPUT_SOURCE)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SOURCES) include/input.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o "$@"

clean:
	if exist "$(TARGET)" del /Q "$(TARGET)"
