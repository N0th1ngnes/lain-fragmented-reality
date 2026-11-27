# LAIN — FRAGMENTED REALITY

LAIN is a turn-based console RPG prototype written in C11. Its original story explores digital identity, memory, isolation, and the boundary between the physical world and the Wired.

The current program has a main menu and grid-based exploration across five areas. It includes passable terrain, walls, area transitions, exploration events, terminal interactions, a bounded inventory, consumable items, and equipment. Combat, shops, quests, dialogue, and save/load are not implemented yet.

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

To run the automated input, game-loop, world, and inventory checks:

```powershell
mingw32-make test
```

## Run

```powershell
.\lain.exe
```

## Controls

- **1** — start a new game from the main menu
- **W**, **A**, **S**, **D** — move through the current area
- **E** — interact with a terminal on the current tile
- **I** — open inventory while exploring
- **O** — open equipment while exploring
- **M** — return to the main menu
- **Q** — exit

In the inventory, **N/P** select an item, **V** inspects it, **U** uses a consumable, **F** equips equipment, **O** opens the equipment screen, and **M** returns to exploration. In the equipment screen, **N/P** select a slot, **V** inspects its item, **X** unequips it, **I** opens inventory, and **M** returns to exploration.

The inventory has 20 slots. Consumables and data items have bounded stack sizes; equipment occupies one of the Body, Accessory, or Hands slots. Equipping an item returns any replaced equipment to the inventory. Effective attributes are calculated from base attributes and equipped-item bonuses. The starting inventory includes a Small Medical Pack, an Energy Drink, a Protective Jacket, and a Memory Fragment.

The map uses **@** for the player, **#** for walls, **:** for rubble, **T** for terminals, **!** for untriggered events, and **>** for area transitions. Overlapping features are displayed in this priority order: player, terminal, transition, event, then terrain.

When movement enters a transition tile, valid effects on that tile are processed first, then the destination map and position are updated together, followed by effects on the destination tile. A one-time event triggers only once; repeatable events can trigger on each arrival.

Unrecognized keys display a message with the valid commands for the current screen.
