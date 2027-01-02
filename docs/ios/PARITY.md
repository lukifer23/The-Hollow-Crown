# Parity inventory

The reference is game 2.0, with 93 stories and 76 jobs. The iOS target
compiles the original campaign, simulation, render builders and save code.
Compiling every source does not prove that touch can complete every route.

| Area | Current evidence | Remaining gate |
|---|---|---|
| Simulation | All 345 host routes and checks including migration | Repeat after engine changes and verify movement with touch |
| Campaign replays | 181 Metal replays verify 16,849 checkpoints and final game state | Scripted commands cover additional activities beyond the simulator journeys |
| Hushwater | [Pans, lake, low song and the Big Dim](VALIDATION.md#the-lamp-in-hushwater) | Verify direct taps, split clues, both display transitions and manual Jump timing |
| The Drowned Stage | [Three catches without combat, the red rail and both choices at the seat](VALIDATION.md#three-peaceful-catches) | Check the trip from Osier to Rill and back with uninterrupted device gestures |
| Dragon post | [Both steering grips, Rime's bag, Rain earned and six night deliveries](VALIDATION.md#two-thumbs-in-the-sky) across host and simulator | Check both physical screens, a real two-thumb landing and the course under a display change |
| Shadow Shepherd | [Earned first call](VALIDATION.md#the-first-whistle), staying, both flights and landing on the cover simulator | Check camera and perch contact in motion and repeat on physical screens |
| Field spells | [Guard, Guide, Grow and the two lights](VALIDATION.md#cress-and-the-missing-light) on earned travelers. Guard slides use the original command, availability and costs. | Test both grips with a fast beacon, VoiceOver actions and interruption on the Duo |
| Hounds | [Guarded and missed bites, interrupt and Bolt’s drive](VALIDATION.md#guarded-bite-and-clockwork-rush) with the original combat ticks | Read warning and reach from both physical displays |
| Images and Metal | Metal validation, all 448 terrain pages, six safe areas and matched landscape and river views | Compare far terrain, weather, dense towns, combat and interiors |
| New game | Simulator creates Duo, opens both charts, drags and zooms the chart, sets a flag, cancels removal, removes it and saves | Reopen after cold launch on hardware |
| Progressed save | Homestead creates a valid Scout with three weapons and three completed quests | Installed in slot 3 on the Duo. Recheck both generations before the next install |
| Touch | Name grid, book, equipment, settings, notices, [Talla’s bench and range](VALIDATION.md#from-the-string), [both live drills](VALIDATION.md#under-the-hammer), [direct exits from the pack and accounts](VALIDATION.md#return-to-play), [job choices and receipts](VALIDATION.md#the-washing-line), [three pot exchanges and the mast lamp](VALIDATION.md#a-house-with-legs), flags, maps, people, [doors](VALIDATION.md#a-keyhole-like-the-bell), place filters and equipped travel on simulator. Host touch branches for clocks, loom, lamps, wire, boats, home improvements, window, lock and fishing | Exercise rarer activities, gamepad handoff and edge cases |
| Audio | Full score, positional effects, exact mono fold-down and simulator queue traces | Listen through the phone, route changes and interruptions |
| Lifecycle | Simulator app switch, resume, cold reopen, short hold protection, erase and restore | Physical device lock and audio interruption runs |
| Direct world interaction | Five host visits on six layouts, UIKit conversations, posted leads, map and vault fight | Verify all special interactions with both grips and VoiceOver on the phone |
| Frame delivery | 30–120 Hz fixed-step tests and [actual 2.0 presentation timings](PERFORMANCE.md#definitive-edition-on-the-physical-cover) | Sustained Release device run with heat and power measurements |

The earlier physical prototype and current simulator revision have different
coverage. See [validation](VALIDATION.md) and [performance](PERFORMANCE.md).
