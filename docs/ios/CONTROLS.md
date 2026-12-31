# Controls

Status: design established; implementation pending. This file will hold the
action-by-context matrix from actual source, not an assumed mapping.

## Canonical action bits (`src/game/game.h`)

`A, B, X, Y, L, R, START, SELECT, UP, DOWN, LEFT, RIGHT, SPRINT, SHOT, WONDER`,
plus analog `x`, `z`, `turn`, `tilt`. Existing semantics distinguish held,
newly pressed, tap latched across ticks, navigation repeat, blocked-until-release
and controller wait-for-center.

## Physical controllers

GameController framework (extended gamepad), producing the same held/hit Cmd as
the upstream mapping: A/B/X/Y, L/R shoulder, Start/Select, D-pad, stick clicks
(WONDER), analog sticks, trigger thresholds with hysteresis (`0.44` press /
`0.26` release). Hot-plug at launch and during play; touch controls hide while
a controller is active and return on touch.

## Touch design

* Left-hand floating movement joystick (optional fixed), full analog strength,
  shape/dead-zone matching upstream `shapeStick`.
* Right-hand camera drag; sensitivity and invert-Y preferences.
* Contextual action cluster, not a permanent full gamepad: exploration shows
  movement/camera plus interaction, back, attack/jump, sprint and look; combat
  adds guard/dodge/cast-shoot with hold and release; modifiers remain available
  (for example hold L then tap A/Y/X).
* Menus use direct tap on semantic hit regions, vertical drag/scroll and
  explicit close/back. Consumed touches remain locked until lifted so one tap
  cannot confirm on two pages.
* Preferences: handedness, joystick mode/position, scale, opacity, camera
  sensitivity/inversion, haptics, HUD/text scale, reset defaults.

## Coverage rule

The port is incomplete while any required action in any gameplay state is
unreachable without a physical controller. Build the matrix by scanning
`held`/`hit` consumers per page dispatch (`src/game/loop.c`) and verify each
entry with a deterministic test. `docs/ios/CONTROLS.md` is not allowed to mark
an action covered without that evidence.
