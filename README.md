# LAIN — FRAGMENTED REALITY

LAIN is an original turn-based console RPG written in C11. It explores digital identity, fragmented memory, isolation, and the boundary between the physical world and the Wired without retelling another work's plot.

Explore five areas, investigate disturbances that are assembling a second version of the protagonist, and resolve three linked quests. Archive and message choices affect the narrative and the ending. The story culminates in a fight with Cybernetic Lain and the protagonist's decision to erase herself from the reconstructed world.

The game includes grid exploration, map transitions and events, inventory and equipment, turn-based combat, five abilities, leveling, data-driven dialogue, three sequential quests with rewards, deterministic instability, and a versioned text save/load system. Instability bands are Stable (0–24), Unstable (25–49), Distorted (50–74), and Critical (75–100). The first recording of the Wired Pulse raises instability to at least 75, which can trigger the unescapable Wired Phantom encounter. After resolving the quests and defeating the Phantom, the player can reach Cybernetic Lain in Distorted Reality.

Shops are not implemented. Save/load is implemented for text save files outside active combat. A Linux input backend and Makefile target are implemented, but Linux compilation and tests have not been verified on this Windows development machine.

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

The Makefile selects the Windows input implementation by default and builds `lain.exe` with C11 and the `-Wall`, `-Wextra`, and `-Wpedantic` warnings enabled.

To build the game and run all automated tests:

```powershell
mingw32-make clean all test
```

The test target covers input mapping, the game loop, world movement and events, inventory and equipment, combat and rewards, game/combat integration, narrative rules, dialogue and quest UI, the final story ending, and save/load round trips and recovery.

## Linux Build

Linux support is implemented through `src/input_linux.c` and
`PLATFORM=linux`. It uses POSIX `termios` terminal settings and has not been
compiled or tested in the current Windows environment.

In a working Linux distribution with GCC and GNU Make installed:

```sh
make PLATFORM=linux clean all
make PLATFORM=linux test
```

The Linux build and test run:

```sh
./lain
./tests/test_input
./tests/test_phase2
./tests/test_world
./tests/test_inventory
./tests/test_combat
./tests/test_game_combat
./tests/test_story
./tests/test_narrative_ui
./tests/test_ending
./tests/test_save
./tests/test_save_ui
```

## Run

```powershell
.\lain.exe
```

## Controls

Controls are interpreted by the current screen:

- **Main menu:** **1** starts a new game; **Q** exits.
- **Exploration:** **W/A/S/D** move; **E** interacts with the current terminal; **I** opens inventory; **O** opens equipment; **J** opens the quest log; **M** returns to the main menu; **Q** exits.

- **Inventory:** **N/P** select an item; **V** inspects; **U** uses a consumable; **F** equips; **O** opens equipment; **M** returns to exploration; **Q** exits.
- **Equipment:** **N/P** select a slot; **V** inspects; **X** unequips; **I** opens inventory; **M** returns to exploration; **Q** exits.

- **Dialogue:** **N/P** select a choice; **T** confirms; **M** returns to exploration; **Q** exits. A choice is applied only on confirmation.
- **Quest log:** **N/P** move the selection; **M** returns to exploration; **Q** exits. Dialogue and quest screens do not otherwise modify game state.
- **Save/load:** Press **Y** in exploration to open the save/load screen. **N/P** navigate the five save slots (1–5); **H** saves/overwrites the selected slot; **L** loads the selected slot; **X** deletes the selected slot (confirm with **T**, cancel with **M**); **M** returns to exploration; **Q** exits. Saving and loading are unavailable during active combat.

- **Combat:** **B** attacks; **C** opens abilities; **I** opens items; **R** attempts escape; **Q** exits. **N/P** select abilities or items; **T** uses an ability; **U** uses a consumable; **M** returns from a combat submenu or, after the victory reward is claimed, returns to exploration. The Wired Phantom and Cybernetic Lain cannot be escaped. Each successful player action is followed by at most one enemy turn; invalid actions do not advance combat.

The inventory has 20 slots. Consumables and data items have bounded stack sizes; equipment occupies one of the Body, Accessory, or Hands slots. Equipping an item returns any replaced equipment to the inventory. Effective attributes are calculated from base attributes and equipped-item bonuses. The starting inventory includes a Small Medical Pack, an Energy Drink, a Protective Jacket, and a Memory Fragment.

Some one-time exploration events start combat encounters. Their event flags prevent the same encounter from restarting when revisiting the area. Combat includes six enemy definitions, victory rewards, and progression through five levels. Quest rewards can be claimed only once; if the inventory is full, the claim can be retried after making room.

## Project Structure

- `include/` — public interfaces and shared state definitions.
- `src/` — game orchestration, world, inventory, combat, story, UI, and platform-specific input modules.
- `tests/` — focused C test programs for each subsystem and integration path.
- `docs/` — project documentation, including the save format.
- `saves/` — default location for primary and backup save files.
- `Makefile` — Windows build and test targets.

## Save and Load

Five independent save slots are available at `saves/save_%02u.sav` (slots 1–5). Each slot has its own primary file, backup (`.bak`), and temporary (`.tmp`) files. The save module writes format version 1 as readable `KEY=VALUE` text. Saving creates a temporary file, validates it, moves the previous primary save to `.bak`, and replaces the primary only after the temporary file is complete. Loading first validates the primary file and, if it is missing or invalid, attempts the backup with the same strict parser. Slots can be deleted (with confirmation) and overwritten independently.

The save format includes player attributes and experience, equipment and inventory, map and position, world event/object flags, narrative flags and facts, instability, and quest status/progress/reward state. Combat and UI state are not serialized. Invalid or unsupported save files are rejected without changing the active game state. If neither primary nor backup is valid, the operation reports a backup recovery failure.

Echo Save is implemented as a separate readable narrative memory file at
`saves/echo_01.dat`. It is shared across all five save slots and persists selected story choices and the Wired Phantom encounter across timelines. It does not restore HP, inventory, equipment, position, quests, rewards, or combat outcomes. Missing or invalid Echo data does not prevent normal Save/Load. Deleting a normal save slot does not affect the Echo Save.

The map uses **@** for the player, **#** for walls, **:** for rubble, **T** for terminals, **!** for untriggered events, and **>** for area transitions. Overlapping features are displayed in this priority order: player, terminal, transition, event, then terrain.

When movement enters a transition tile, valid effects on that tile are processed first, then the destination map and position are updated together, followed by effects on the destination tile. A one-time event triggers only once; repeatable events can trigger on each arrival.

Unrecognized keys display a message with the valid commands for the current screen.
