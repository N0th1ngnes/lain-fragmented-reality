# LAIN — FRAGMENTED REALITY

LAIN is a planned turn-based console RPG written in C11. Its original story explores digital identity, memory, isolation, and the boundary between the physical world and the Wired.

The current program has a main menu, a placeholder exploration screen, and a Windows keyboard-input abstraction. It does not yet include maps or gameplay systems.

## Requirements

- Windows 10
- MinGW-w64 GCC 15.2.0 available as `gcc`
- GNU Make for Windows available as `mingw32-make`

No third-party libraries are required.

## Build

Open PowerShell in this project directory and run:

```powershell
mingw32-make clean all
```

The Makefile explicitly selects the Windows input implementation and builds `lain.exe` with C11 and the `-Wall`, `-Wextra`, and `-Wpedantic` warnings enabled.

To run the Phase 2 input and game-loop checks:

```powershell
mingw32-make test
```

## Run

```powershell
.\lain.exe
```

## Controls

- **1** — start a new game from the main menu
- **W**, **A**, **S**, **D** — move the placeholder position
- **M** — return to the main menu
- **Q** — exit

Unrecognized keys display a message with the valid commands for the current screen.

Movement only updates placeholder coordinates. There is no map or gameplay logic yet.
