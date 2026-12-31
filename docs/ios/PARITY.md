# Parity inventory

Status: initial; no iOS milestone claimed.

## Source baseline

Game 1.106 (`main` `3e16d37b`), content 93 stories and 64 jobs as recorded in
`docs/HANDOFF.md`. The canonical source is compiled unchanged; parity is
measured against actual repository content and existing upstream checks.

## Layers

1. **Engine state** — journeys, rules, saves, migration, failures.
2. **Rendering** — actual scene geometry, shaders, art, fonts, UI composition.
3. **Input** — every action in every context reachable by touch and controller.
4. **Menus/UX** — direct touch selection, scrolling, safe areas, dialogue,
   confirmation, trading and special mechanics.
5. **Persistence/lifecycle** — saves, banks, background/resume, interruption.
6. **Display** — aspect correctness, folded/unfolded states, resizing.
7. **Performance/endurance** — measured on hardware where available.

## Evidence status

| Area | macOS host | iOS Simulator | Physical device |
|---|---|---|---|
| Canonical simulation build | yes (headless) | not run | not run |
| Existing headless journey runner enters/runs | yes on initial cases | not applicable | not applicable |
| Save format round-trip/failures | pending full run | not run | not run |
| Rendering | not run | not run | not run |
| Touch/menus | tests pending | not run | not run |
| Audio | not run | not run | not run |
| Save/lifecycle on Apple | tests pending | not run | not run |

Unverified paths must be listed here rather than implied by a green build.
