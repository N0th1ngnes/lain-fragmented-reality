# LAIN — FRAGMENTED REALITY: Development Tasks

Phases 1 through 3 are complete after verified Windows builds and automated tests. All later phases remain **Not started**. Implemented gameplay is limited to grid exploration and its map interactions.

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

**Status: Not started**

- [ ] Add stable item IDs, a static item catalog, item categories, and bounded inventory storage.
- [ ] Implement item collection, use, equip, unequip, buying, and selling.
- [ ] Provide at least five practical items per category where scope permits.
- [ ] Validate inventory capacity, item IDs, quantities, and currency changes.

**Completion check:** Item operations and invalid or full-inventory cases pass focused tests.

## Phase 5 — Turn-Based Combat, Abilities, and Leveling

**Status: Not started**

- [ ] Add enemy IDs, definitions, encounter state, and several enemy types.
- [ ] Implement attack, defense, abilities, item use, escape, victory, and defeat.
- [ ] Add Signal Pulse, Firewall, Data Recovery, Glitch, and Reality Distortion.
- [ ] Implement experience and at least five levels with stat progression.
- [ ] Add the cybernetic final boss encounter.

**Completion check:** Combat actions, damage bounds, turn order, item use, escape, rewards, and level progression pass focused tests.

## Phase 6 — Dialogue, Quests, Glitch, and Narrative

**Status: Not started**

- [ ] Add dialogue choices and explicit story flags.
- [ ] Implement at least three quests with trackable states, progress, and rewards.
- [ ] Implement the 0–100 instability value with clamping and documented threshold effects.
- [ ] Connect events, dialogue, encounters, and quest progress through game logic.
- [ ] Write an original story culminating in the planned ending.

**Completion check:** Dialogue choices update only their intended flags; quest progression and instability effects are repeatable and testable.

## Phase 7 — Versioned Text Save and Load

**Status: Not started**

- [ ] Define and document the versioned, readable save format.
- [ ] Implement `save_data_capture` to build a temporary `SaveData` snapshot from `GameState`.
- [ ] Implement strict parsing and validation into a temporary candidate, then `save_data_apply` to restore validated persistent state.
- [ ] Reject duplicate or missing required keys, unknown IDs, out-of-range values, unsupported versions, and overlong or malformed lines.
- [ ] Write to a temporary file and replace the previous save only after a complete successful write and close.
- [ ] Add tests for round trips, missing/corrupt files, invalid records, and write failures.

**Completion check:** Valid data round-trips; invalid data never partially changes the active game; a failed write preserves the previous valid save.

## Phase 8 — Integration, Documentation, and Linux Verification

**Status: Not started**

- [ ] Run the documented Windows build and all focused tests with MinGW-w64 GCC.
- [ ] Review error reporting, input restoration, and save/load behavior.
- [ ] Check that README and technical documentation are written in English.
- [ ] Build and test with GCC in a separate Linux environment.

**Completion check:** Windows checks pass first; Linux GCC is verified separately without adding external dependencies.

## Optional Phase 9 — Echo Save

**Status: Not started — deferred until normal Save/Load is reliable**

- [ ] Specify a separate versioned file containing only intentional persistent story flags.
- [ ] Implement bounded, validated reads and writes independent of the main save.
- [ ] Add tests showing Echo Save failures do not corrupt or block normal saves.

**Completion check:** Echo state is deterministic, isolated from the main save, and covered by focused tests.
