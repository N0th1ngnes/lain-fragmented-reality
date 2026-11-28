# LAIN — FRAGMENTED REALITY

LAIN is an original turn-based console RPG written in C11. It explores digital identity, fragmented memory, isolation, and the boundary between the physical world and the Wired without retelling another work's plot.

Explore five areas, investigate disturbances that are assembling a second version of the protagonist, and resolve three linked quests. Archive and message choices affect the narrative and the ending. The story culminates in a fight with Cybernetic Lain and the protagonist's decision to erase herself from the reconstructed world.

The game includes grid exploration, map transitions and events, inventory and equipment, turn-based combat, five abilities, leveling, data-driven dialogue, three sequential quests with rewards, and a deterministic instability system. Instability bands are Stable (0–24), Unstable (25–49), Distorted (50–74), and Critical (75–100). The first recording of the Wired Pulse raises instability to at least 75, which can trigger the unescapable Wired Phantom encounter. After resolving the quests and defeating the Phantom, the player can reach Cybernetic Lain in Distorted Reality.

Shops and save/load are not implemented. Linux compilation and input are not implemented or verified; the current Makefile supports the Windows input backend only.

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

The Makefile explicitly selects the Windows input implementation and builds `lain.exe` with C11 and the `-Wall`, `-Wextra`, and `-Wpedantic` warnings enabled. Linux instructions are omitted because a Linux GCC build has not been verified and no Linux input backend is currently provided.

To build the game and run all automated tests:

```powershell
mingw32-make clean all test
```

The test target covers input mapping, the game loop, world movement and events, inventory and equipment, combat and rewards, game/combat integration, narrative rules, dialogue and quest UI, and the final story ending.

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

- **Combat:** **B** attacks; **C** opens abilities; **I** opens items; **R** attempts escape; **Q** exits. **N/P** select abilities or items; **T** uses an ability; **U** uses a consumable; **M** returns from a combat submenu or, after the victory reward is claimed, returns to exploration. The Wired Phantom and Cybernetic Lain cannot be escaped. Each successful player action is followed by at most one enemy turn; invalid actions do not advance combat.

The inventory has 20 slots. Consumables and data items have bounded stack sizes; equipment occupies one of the Body, Accessory, or Hands slots. Equipping an item returns any replaced equipment to the inventory. Effective attributes are calculated from base attributes and equipped-item bonuses. The starting inventory includes a Small Medical Pack, an Energy Drink, a Protective Jacket, and a Memory Fragment.

Some one-time exploration events start combat encounters. Their event flags prevent the same encounter from restarting when revisiting the area. Combat includes six enemy definitions, victory rewards, and progression through five levels. Quest rewards can be claimed only once; if the inventory is full, the claim can be retried after making room.

## Project Structure

- `include/` — public interfaces and shared state definitions.
- `src/` — game orchestration, world, inventory, combat, story, UI, and Windows input modules.
- `tests/` — focused C test programs for each subsystem and integration path.
- `docs/` — reserved for project documentation.
- `saves/` — reserved for the planned save system; save/load is not implemented.
- `Makefile` — Windows build and test targets.

The map uses **@** for the player, **#** for walls, **:** for rubble, **T** for terminals, **!** for untriggered events, and **>** for area transitions. Overlapping features are displayed in this priority order: player, terminal, transition, event, then terrain.

When movement enters a transition tile, valid effects on that tile are processed first, then the destination map and position are updated together, followed by effects on the destination tile. A one-time event triggers only once; repeatable events can trigger on each arrival.

Unrecognized keys display a message with the valid commands for the current screen.
