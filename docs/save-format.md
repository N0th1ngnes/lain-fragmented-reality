# LAIN Save Format

Save format version: **1**

Five independent save slots are supported, named `saves/save_%02u.sav` (slots 1–5). Each slot has its own primary file, backup (`.bak`), and temporary write file (`.tmp`):

- Slot 1: `saves/save_01.sav` (primary), `saves/save_01.bak` (backup), `saves/save_01.tmp` (temp)
- Slot 2: `saves/save_02.sav`, `saves/save_02.bak`, `saves/save_02.tmp`
- Slot 3: `saves/save_03.sav`, `saves/save_03.bak`, `saves/save_03.tmp`
- Slot 4: `saves/save_04.sav`, `saves/save_04.bak`, `saves/save_04.tmp`
- Slot 5: `saves/save_05.sav`, `saves/save_05.bak`, `saves/save_05.tmp`

All slots share the same file format and validation rules.

## Encoding

Files use readable C-compatible text with one `KEY=VALUE` field per line.
Numeric values are decimal integers or decimal unsigned integers. Unknown keys,
duplicate keys, missing keys, malformed lines, and integer
values outside the destination range are rejected. The loader uses bounded
input buffers and does not use `atoi()`.

## Required fields

- `SIGNATURE=LAIN_SAVE`
- `VERSION=1`
- `PLAYER_NAME`: non-empty player name, at most 31 characters.
- `PLAYER_CURRENT_HP`
- `PLAYER_CURRENT_ENERGY`
- `PLAYER_LEVEL`
- `PLAYER_EXPERIENCE`
- `BASE_MAX_HP`
- `BASE_MAX_ENERGY`
- `BASE_ATTACK`
- `BASE_DEFENSE`
- `WORLD_MAP_ID`: stable value in `MAP_RESIDENTIAL_DISTRICT` through
  `MAP_DISTORTED_REALITY`.
- `WORLD_POSITION_X`
- `WORLD_POSITION_Y`
- `WORLD_EVENT_<id>`: one field for every world-event ID. Values are 0 or 1.
- `WORLD_OBJECT_<id>_DISCOVERED`: one field for every object ID.
- `WORLD_OBJECT_<id>_INTERACTED`: one field for every object ID.
- `INVENTORY_SLOT_COUNT`: 0 through 20.
- `INVENTORY_SLOT_<index>_ITEM`: item ID for index 0 through 19. Use 0 for
  an empty slot.
- `INVENTORY_SLOT_<index>_QUANTITY`: item quantity for index 0 through 19.
- `EQUIPMENT_BODY`
- `EQUIPMENT_ACCESSORY`
- `EQUIPMENT_HANDS`: stable item IDs or 0 for empty.
- `NARRATIVE_INSTABILITY`: integer from 0 through 100.
- `STORY_FLAGS`: unsigned 64-bit bit mask containing only known story flag
  bits.
- `KNOWN_FACTS`: unsigned 64-bit bit mask containing only known story fact
  bits.
- `QUEST_<id>_STATUS`: inactive, active, completed, or failed.
- `QUEST_<id>_STAGE`: completed objective stage.
- `QUEST_<id>_REWARD`: 0 or 1 for whether the quest reward was issued.

## Validation

The loader parses every field into a temporary `SaveData`, then validates the
candidate with the existing world, inventory, equipment, combat-player,
narrative, and story validation functions. A load succeeds only if every
required field is present and the complete persistent state is valid.
Unrecognized field names, duplicate fields, invalid IDs, unknown story bits,
malformed numbers, out-of-range coordinates, invalid quest combinations,
and unsafe numeric conversions are rejected.

A failed load never applies a partial persistent state to `GameState`.
Combat and UI state are never serialized.

## Safe replacement and recovery

Saving writes a `.tmp` file, closes it, and validates it through the strict
parser. A valid primary is moved to `.bak` before the completed temporary
file replaces it. If replacement fails, the game attempts to restore the
previous primary from the backup. When the primary is missing or corrupted,
saving preserves the existing backup.

Loading validates the primary first. If it is missing or invalid, the loader
validates the backup with the same parser. An invalid backup cannot be loaded.

## Deleting a slot

In the slot menu, press **X** to request deletion, **T** to confirm, or **M**
to cancel. Deletion affects only that slot's primary, backup, and temporary
files. The copy that loading would use is removed last. If a removal fails,
the game reports a filesystem error and the slot remains loadable if it
was loadable before, although temporary or redundant files may already
have been removed. Echo Save and the other slots remain available.
