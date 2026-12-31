# iOS roadmap

Order is deliberate; exit evidence is required before claiming a milestone.
Upstream gameplay version and iOS port version are independent.

## 0.1 — Foundations

Worktree/branch, baseline record, macOS engine build and headless tests,
asset pipeline, native Xcode project/schemes, Apple platform layer, simulator
build, ARM64 device compile, real application startup.

Exit: legitimate native build launches and runs real game initialization.

## 0.2 — First Light

Real renderer with real geometry, shaders and bundled original assets; title,
traveler presentation, Windmere; original font pipeline; audio initialization;
correct aspect-preserving viewport; first visual evidence.

Exit: game world and interface render well enough to inspect and navigate
through real engine behavior.

## 0.3 — Touch of Avarra

Movement, camera, interaction, sprint, combat, ranged/aim, magic/chords,
multitouch ownership, input reset, context-sensitive controls, physical
controller support and switching.

Exit: start a journey, move, explore, talk, interact and complete
representative combat without external controls.

## 0.4 — The Traveler's Hand

Touch-native direct selection for every menu path, scrolling, map/shop/
crafting/dialogue/special mechanics, complete action-by-context coverage
matrix, mobile guidance.

Exit: every existing action and required menu path reachable by touch alone.

## 0.5 — Safe Keeping

Application Support saves, format 29 compatibility, both banks, data
protection, durability, failure recovery, lifecycle/background/resume, audio
interruptions, input cancellation, cross-platform fixtures, import/export.

Exit: progress survives normal play, interruption, relaunch and tested
failure scenarios without silent loss.

## 0.6 — A Kingdom Unfolded

Folded/unfolded landscape, full-width world with preserved vertical FOV,
adaptive HUD/menus, safe areas, dynamic resizing, transition preservation,
controller/touch switching, representative geometry tests.

Exit: deliberately usable in both configurations and safe through supported
transitions. Physical Duo acceptance remains pending until tested on hardware.

## 0.7 — The Whole Road

Full gameplay inventory against actual repository content, automated journey
coverage on the canonical engine, endings, Another Dawn, cross-platform state
comparison, remaining accessibility gaps.

Exit: evidence of substantial full-game parity; unverified paths listed.

## 0.8 — The Engineer's Review

Release-build profiling: frame pacing, dense scenes, saves, memory, thermal,
battery, sustained stability; Metal backend default where needed; optimization
without art/content regression.

## 0.9 — The Final Crossing

Full regression, clean-checkout build, device install, touch-only and
controller playthroughs, background/save endurance, visual review,
documentation and upstream sync review.

## 1.0 — The Hollow Crown

Complete native parity edition, installable and playable, no known critical
blockers or unreachable required touch actions, accurate evidence. Owner
acceptance is separate and not declared by engineering.

## Deferred enhanced edition

Not part of parity: advanced Metal effects, denser world, deeper NPC
simulation, enhanced combat/character presentation, optional local AI. Record
ideas only; keep the parity build deterministic and offline.
