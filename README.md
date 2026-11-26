# LAIN — FRAGMENTED REALITY

LAIN is a planned turn-based console RPG written in C11. Its original story explores digital identity, memory, isolation, and the boundary between the physical world and the Wired.

The current Phase 1 program is only a Windows keyboard-input smoke test. Gameplay and WASD movement are planned for later phases.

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

## Run

```powershell
.\lain.exe
```

The Phase 1 program asks for one key press to verify that keyboard input works, then exits. It is not a game loop.

## Planned Controls

- **W**, **A**, **S**, **D** — move through the world

These controls are planned for a later gameplay phase and are not implemented by the current input check.
