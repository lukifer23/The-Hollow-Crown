# Persistence and recovery

The current disk format is **29**. A player slot has two generations. There are three independent player slots and a fourth pair for settings. Use the [whole data directory](../TEKKO.md#launcher-and-updates) for recovery. On Linux the default comes from SDL_GetPrefPath with Dawnforge and HollowCrown. Keep tests in new disposable folders.

## Commit path

1. A simulation change raises a save request. [finishSave](../../src/game/loop.c) indexes the book and takes a safe profile snapshot. The snapshot must be safe to resume after a ride, trip, fight or puzzle is interrupted.
2. [save.c](../../src/platform/save.c) locks the directory, checks storage, reads both generations and selects the current revision. It checks the tag sequence, checksum, length, slot, ranges, prerequisites, inventory and safe location. The little-endian record starts with DAWN, version, owner and generation. Encoded length varies.
3. Encode and verify. Create the pending file, write, sync it and close it. Preserve a rejected bank in a free .badN when necessary. Rename the new generation and sync the directory. Keep errors visible even when the rename already succeeded. Never let an unverified or newer layout be overwritten.
4. Only a successful return updates the saved state, notices and completed-story feedback. The timed section includes book work and the notice board. A slow finishSave may be CPU work. [Timing definitions](../PERFORMANCE.md)

## A change to the record

Start at [profile.h](../../src/game/profile.h). Check every reserved range and unknown-data fixture in the **current** reader and writer. 1.34 reserves 0x20005b through 0x20006a for further contact words and 0x40040 through 0x40045 for the map. See [the bounds](../../src/platform/savebounds.h) for the limit shared by the reader and scratch-profile copies. A bank may occupy 8,192 bytes. Old short records still decode with absent words zero. See [capacity and live sizes](capacity.md). Never allocate by copying the next number from an old release note. Keep field order strictly increasing and old meanings stable. An omitted optional value must have a valid default. Recheck both read and write order at an exact word boundary. Count the largest legitimate combination as well as measuring real saves.

[Migration cases](../../tests/migration.py) keep older layouts and malformed variants. [Failures](../../tests/failures.c) exercises writes, file and directory sync, rename and capacity. [Shelf tests](../../tests/shelf.c) cover interrupted erasure, reuse and recovery. Never take a real profile into these tests. A newer or inaccessible bank is protected. With two bad generations keep the slot locked, preserve the directory and explain the error to the player.
