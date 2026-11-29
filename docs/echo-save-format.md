# LAIN Echo Save Format

Echo Save format version: **1**

The Echo Save file is `saves/echo_01.dat`. It is deliberately separate from
the normal save slots (`saves/save_%02u.sav`, slots 1–5) and is **shared across all five save slots**. This allows narrative memories to persist across different timelines (save slots).

## Encoding

Echo Save uses readable C-compatible text with one `KEY=VALUE` field per line:

```text
SIGNATURE=LAIN_ECHO
VERSION=1
MEMORIES=<unsigned 64-bit decimal bit mask>
```

All three fields are mandatory. Duplicate fields, unknown fields, empty
files, malformed lines, unsupported versions, numeric overflow, and unknown
memory bits are rejected.

## Persisted memories

- Archive search accepted
- Archive trace erased
- Relay restored
- Message decrypted
- Message preserved
- Wired Phantom encounter started
- Wired Phantom defeated

Archive search and archive deletion are mutually exclusive. Message decoding
and message preservation are mutually exclusive.

## Behavior across slots

The game reads Echo Save at startup and keeps the runtime memories when
starting a new game, loading a different slot, or deleting a slot. Keeping one
shared Echo Save lets the player see narrative memories across timelines,
including memories recorded after an older normal save was made.

Echo memories affect narrative text through the separate Echo state.
Gameplay progression and final-boss prerequisites come from the normal save.
An absent or invalid Echo file at startup leaves the game with empty Echo
memories until new memories are recorded.

## Safe updates

Echo updates are written to `echo_01.tmp`, validated, and then replace the
primary file. The previous primary is retained as `echo_01.bak`. Failed
updates do not change the current runtime narrative or normal save.
