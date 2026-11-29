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

## Merge behavior

Echo memories are loaded independently during startup and after loading a
normal save. They merge only selected story flags into the existing
`NarrativeState`.

The merge is deterministic and idempotent:

- Player attributes, position, inventory, and equipment are unchanged.
- Quest status and reward state are unchanged.
- Quest rewards are not replayed.
- Instability is unchanged.
- Archive, relay, and message flags merge only when their story state is
  compatible.
- Phantom defeat merges only after the encounter-started memory is present.
- Echo data cannot activate a quest or bypass final-boss progression.

A missing Echo file is treated normally. An invalid Echo file produces a
warning and the normal save remains authoritative.

## Safe updates

Echo updates are written to `echo_01.tmp`, validated, and then replace the
primary file. The previous primary is retained as `echo_01.bak`. Failed
updates do not change the current runtime narrative or normal save.
