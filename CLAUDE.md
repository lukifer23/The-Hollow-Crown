# The Hollow Crown

A native C11 fantasy RPG for Tekko One handhelds (ARMv7, 640 × 480) and Linux desktops. SDL2, generated assets, no engine. It is made for the owner's children.

Read first: `docs/HANDOFF.md` (current state), `docs/ROADMAP.md` (order), `docs/roadmap/forging.md` (every obligation and its owner), `docs/KNOWN_ISSUES.md`.

## Build and check

* `./build.sh desktop`, `./build.sh tekko`. Builds share a lock. Don't run two at once.
* One rule check: `build/adventure DIR checkN` (0 to 162). One journey: `build/adventure DIR name`. Save faults: `build/failures DIR`. Fourteen people living here: `make check-lives`.
* `python3 tests/action.py` and `python3 tests/docs.py` after changing the schedule or any page.
* Release: `CHECK_SEED=<a new number> ./build.sh check-release`, then the package. About 23 minutes. Don't edit the tree while it runs.
* Recordings follow the test binary. Any change to code or tests means recording again.

## Rules that are easy to break

* Site, tune, person and story IDs are saved by number. Add new ones at the end.
* A new save field needs a tag, a limit, a migration case and a failed write. Old games must refuse what they can't read. Never remove a file or directory sync.
* Pay for work goes through `setAside` or `payInFull`. `giveCoins` is for presents and drops what won't fit.
* A new journey needs an end state in `src/platform/replay.c`. Without one it always reports as incomplete.
* The newest site ID is caught by the `i >= …` chains in `story.c`. Handle it before them.
* Spoken lines stay under 158 characters. Shapes have depth. New places have detail.
* Never weaken a test to pass. Say what was scripted and what a person did.

## Devices and saves

Follow `docs/TEKKO.md`. Check identity, activity and both banks first. Never drive a real traveler with a test, interrupt a player or overwrite newer progress. Keep personal saves and identifiers out of git.
