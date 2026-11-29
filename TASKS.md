# LAIN — FRAGMENTED REALITY: Development Tasks

Phases 1 through 10 are complete. The build and automated tests pass on Windows and Linux. Implemented gameplay includes grid exploration, map interactions, inventory, consumables, equipment, turn-based combat, abilities, level progression, narrative quests, dialogue, instability, the story ending, and versioned text save/load.

## Status Legend

- **Not started** — work has not begun.
- **In progress** — work is underway.
- **Done** — implementation and the stated checks are complete.
- **Blocked** — work cannot proceed; record the reason.

## Phase 1 — Project Scaffold and Windows Build

**Status: Done**

- [x] Create the approved `include/`, `src/`, `tests/`, `docs/`, and `saves/` structure.
- [x] Add a Makefile with an explicit Windows platform selection and C11 warning flags.
- [x] Add the Windows input implementation and verify the project builds with MinGW-w64 GCC 15.2.0.
- [x] Add an English README with build, run, and control instructions.
- [x] Add a minimal `main.c` to compile and exercise the input interface without gameplay.

**Completion check:** Passed. `mingw32-make clean all` succeeds with MinGW-w64 GCC 15.2.0, C11 warnings enabled, and no third-party dependencies. The `clean` target removes the executable before rebuilding.

## Phase 2 — Shared State, Input, UI, and Game Loop

**Status: Done**

- [x] Define shared enums and bounded data structures in `game_types.h`.
- [x] Define separate interfaces for input, UI, and game orchestration; keep future gameplay systems outside them.
- [x] Implement blocking Windows keyboard input and translate supported keys to input actions.
- [x] Implement a text-only UI that displays state and menus without changing game state.
- [x] Implement the main loop, menu, placeholder movement, command validation, and orderly exit.
- [x] Add automated tests for key translation and the menu/game-loop action sequence.

**Completion check:** Passed. The Windows build and automated tests succeed. Tests cover menu validation, starting a game, all four placeholder movement actions, invalid input, returning to the menu, and exiting. UI only displays state and choices; input translates keys; game orchestration validates actions and changes state.

## Phase 3 — Grid Map and Exploration

**Status: Done**

- [x] Add five 12x12 maps with distinct zones and validated terrain, object, event, and transition definitions.
- [x] Add bounded movement, passability checks, automatic validated transitions, and transactional world-state updates.
- [x] Add one-time and repeatable exploration events, object discovery, and terminal interactions.
- [x] Connect world actions to game orchestration while keeping UI presentation separate from state changes.
- [x] Render the current area with deterministic feature-symbol priority and player precedence.
- [x] Add focused tests for spawn, four-way movement, boundaries, walls, zones, feature queries, interactions, events, transitions, and invalid map/state data.

**Completion check:** Passed. `mingw32-make clean all test` succeeds with MinGW-w64 GCC 15.2.0, C11 warnings enabled, and no warnings. Input, Phase 2 game-loop, and world tests all pass.

## Phase 4 — Inventory, Items, and Equipment

**Status: Done**

- [x] Add stable item IDs, a static immutable catalog, item categories, and bounded inventory storage.
- [x] Implement item addition and removal, quantity and capacity queries, and strict inventory validation.
- [x] Implement consumable use with resource clamping and atomic failure behavior.
- [x] Implement Body, Accessory, and Hands equipment slots with safe replacement, unequipping, and calculated effective attributes.
- [x] Add inventory and equipment screens, item inspection, and accessible use/equip controls.
- [x] Provide five consumables, five equipment items, and five data/quest items.
- [x] Add deterministic inventory, consumable, equipment transaction, overflow, invalid-state, and game-loop tests.

**Completion check:** Passed. `mingw32-make clean all test` succeeds with MinGW-w64 GCC and C11 warnings enabled. Input, game-loop, world, and inventory tests all pass without compiler warnings.

## Phase 5 — Turn-Based Combat, Abilities, and Leveling

**Status: Done**

- [x] Add stable enemy IDs, an immutable enemy catalog, validated encounter state, and six enemy definitions.
- [x] Implement attack, enemy turns, abilities, combat item use, escape, victory, and defeat with explicit terminal states.
- [x] Enforce one pending enemy turn per successful player action; failed actions do not advance turns or expire effects.
- [x] Add Signal Pulse, Firewall, Data Recovery, Glitch, and Reality Distortion.
- [x] Implement one-time world-event encounters through game orchestration, without coupling world definitions to combat.
- [x] Implement data-driven XP thresholds, multiple level-ups, bounded stat growth, and one-time atomic victory rewards.
- [x] Add Cybernetic Lain as a final-boss definition for future story integration.
- [x] Add deterministic combat unit and game-loop integration tests while retaining prior phase tests.

**Completion check:** Passed. `mingw32-make clean all test` succeeds with MinGW-w64 GCC, C11 warnings enabled, and no compiler warnings. Input, Phase 2 game-loop, world, inventory, combat, and combat-integration tests all pass.

## Phase 6 — Dialogue, Quests, Glitch, and Narrative

**Status: Done**

- [x] Add data-driven dialogue choices and explicit, validated story flags.
- [x] Implement three sequential quests with trackable states, progress, transactional rewards, and retry when inventory is full.
- [x] Implement the 0–100 instability value with safe clamping and four tested glitch bands.
- [x] Connect world events, dialogue, combat victories, encounters, and quest progress through game orchestration.
- [x] Write an original story culminating in the one-time ending after Cybernetic Lain is defeated.

**Completion check:** Passed. Dialogue consequences, quest progression and rewards, event/combat fact recording, Wired Phantom and final encounter gates, and the ending are covered by the Windows automated test suite. Instability bands are Stable (0–24), Unstable (25–49), Distorted (50–74), and Critical (75–100). Save/Load is implemented and tracked in Phase 7.

## Phase 7 — Versioned Text Save and Load

**Status: Done**

- [x] Define and document the versioned, readable save format.
- [x] Capture a temporary `SaveData` snapshot from `GameState` and apply it transactionally.
- [x] Implement strict parsing and validation into a temporary candidate.
- [x] Reject duplicate or missing required keys, unknown IDs, out-of-range values, unsupported versions, and overlong or malformed lines.
- [x] Write to a temporary file and replace the previous save only after a complete successful write and close.
- [x] Add tests for round trips, missing/corrupt files, invalid records, backup recovery, and combat rejection.

**Completion check:** Passed. Format version 1 round-trips are covered by `test_save.exe`; malformed and missing fields are rejected transactionally, primary/backup recovery is tested, and active combat rejects save/load operations.

## Phase 8 — Integration, Documentation, and Linux Verification

**Status: In progress**

- [x] Run the documented Windows build and all focused tests with MinGW-w64 GCC.
- [x] Add platform-specific input initialization and terminal restoration interfaces.
- [x] Implement the Linux POSIX input backend and platform-aware Makefile.
- [x] Review error reporting, input restoration, and save/load behavior.
- [x] Check that README and technical documentation are written in English.
- [x] Build and test with GCC in a separate Linux environment.

**Completion check:** Windows MinGW-w64 and Linux GCC 14.4.0 builds and tests pass. The Linux build ran in a Docker container.

## Optional Phase 9 — Echo Save

**Status: Done**

- [x] Specify a separate versioned file containing only intentional persistent story flags.
- [x] Implement bounded, validated reads and writes independent of the main save.
- [x] Add tests showing Echo Save failures do not corrupt or block normal saves.

**Completion check:** Echo state is deterministic, isolated from the main save, and covered by focused tests.

## Phase 10 — Multiple Save Slots and Save Management

**Status: Done**

- [x] Implement 5 independent save slots (`saves/save_%02u.sav`, slots 1–5) with separate primary/backup/temp files.
- [x] Add slot-selection interface in the Save/Load screen with N/P navigation and slot status display (Empty/Occupied/Recoverable/Corrupted).
- [x] Implement slot deletion with confirmation (X to select, T to confirm, M to cancel) that removes all three slot files.
- [x] Review Echo Save integration: shared across all slots, persists narrative memories across timelines, survives normal save deletion.
- [x] Add comprehensive multi-slot tests covering: save/load all 5 slots, independent overwrite, empty/corrupted handling, backup recovery per slot, slot deletion (empty and occupied), deletion preserves other slots, Echo Save shared across slots, Echo Save survives normal save deletion, failed operations preserve state, slot info recoverable/corrupted, combat rejection.
- [x] Update documentation: README.md (controls, save/load description), TASKS.md (this entry), docs/save-format.md (slot naming), docs/echo-save-format.md (if needed).
- [x] Verify with `mingw32-make clean all test` and `git diff --check`.
- [x] Verify cancellation, filesystem errors during deletion, and preservation of a valid backup when overwriting a corrupted primary.
- [x] Configure both platform targets to run all 13 suites.
- [x] Run the build and all tests on Linux.

**Completion check:** All 13 suites pass on Windows and Linux with C11 warnings enabled. The Linux terminal smoke test opened the save-slot menu and exited successfully.
