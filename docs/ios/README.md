# The Hollow Crown · The Second Dawn

This directory is the working plan and record for the `ios/duo` branch, a
native Apple-platform edition of The Hollow Crown (Avarra) alongside the
existing Tekko One / Linux edition.

The canonical game still lives in `src/`. The iOS work adds an Apple platform
layer, build definition, resources and tests. Gameplay, content and save
format remain shared. The current campaign is **2.0 Definitive Edition**. See
[the integration record](UPSTREAM.md) for the exact revision and save checks.

## Start here

* [Simulator gallery](gallery/README.md) — captured gameplay and touch screens.
* [HANDOFF.md](HANDOFF.md) — current state, what works, next task.
* [ROADMAP.md](ROADMAP.md) — The Second Dawn and the current priorities.
* [Obligation register](OBLIGATIONS.md) — open work, dependencies and exit checks.
* [ARCHITECTURE.md](ARCHITECTURE.md) — target structure and platform boundaries.
* [BUILD.md](BUILD.md) — reproducible setup and build commands.
* [CONTROLS.md](CONTROLS.md) — touch play, controls and gestures.
* [PARITY.md](PARITY.md) — gameplay and visual parity inventory.
* [VALIDATION.md](VALIDATION.md) — what was actually run, where, and with what result.
* [PERFORMANCE.md](PERFORMANCE.md) — measurements only; no estimates.
* [KNOWN_ISSUES.md](KNOWN_ISSUES.md) — active defects and blockers.
* [UPSTREAM.md](UPSTREAM.md) — source baseline and integration record.

## Identity

The initial port keeps the existing title, opening, story, art and save
identity. It is offline, account-free, ad-free and purchase-free. The game's
version and the iOS port's version are recorded in [UPSTREAM.md](UPSTREAM.md).
