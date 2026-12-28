# The Living Roads of Avarra

[Schedule](../ROADMAP.md) · [Optional fights and peaceful routes](action.md) · [Play invitations](../PLAYTESTING.md#on-the-living-roads) · [What moved](#what-moved)

[1.63 baseline](../archive/releases/1.63.md) established after [The Ashen Kingdom](ashen-kingdom.md). Carry the [1.62 review gaps](../archive/releases/1.62.md) into each release. A child setting out from the cottage with no story selected might follow Sasha to an abandoned wheel, recognize its owner in another town a week later, or walk the whole way undisturbed. Keep all three possible.

## From the cottage and back

Build each step on the preceding work. The right column is evidence to collect, not a report of passing checks. Two engineering windows add no adventures.

| Release | What changes | How to tell |
|---|---|---|
| 1.63 · Before the Roads Wake | Engineering. [Local searches](../architecture/simulation.md#local-searches), measured limits and the existing clock. The first encounter belongs to 1.64. | Publish matched traces, resource limits, save headroom and replay equivalence before adding population. |
| 1.64 · The Road Has Company | A runaway wheel, an incoming merchant, a wet-weather find and optional trouble in a signed yard. | Follow one delivery end to end, in both directions, then prove an empty road stays quiet. |
| 1.65 · Everybody Has Somewhere to Be | Extend Everybody’s Day. Follow the delivery to work, a visit and supper. Let an earlier friend help an apprentice. | Find each required person across weather, shift, travel and story changes, including halfway through a transaction. |
| 1.66 · Teeth in the Tall Grass | Meet a coordinated patrol and learn to read, redirect or skirt the edge of its territory. | Test each role alone, together, from behind, near cover and at the boundary. Recover from retreat and defeat. |
| 1.67 · The Traveler’s Portrait | See your actual outfit, companion, gear and preparation. Compare a change, try it and put it back. | Read every page at all widths and on the handheld. Cancel, swap and reload old and new slots. |
| 1.68 · The Things We’ve Learned | Old teachers recognize practical mastery. Choose a distinction or none. Learn new ways to guard a moving load or guide it to shelter. | Compare decisions and recovery on the same road with ordinary, specialized and mixed preparations. |
| 1.69 · From Mine to Market | A late shipment connects the forge, an inn and established suppliers. Find out why the wrong goods arrived. | Follow stock, cash, visible workshop improvements and the commission from either end. Interrupt every purchase. |
| 1.70 · When the Woods Are Awake | Whimsy. A goose with a map, a procession of mice and a button. Watch animals react to rain, companions and one another. | Inspect motion in quiet and busy places with and without sound. Confirm that wildlife, doors and camera stay safe. |
| 1.71 · A Bad Night on the King’s Road | Search for someone overdue. Defend the last cart against two patrols or open the sheltered way. | Recover every passenger by both routes. Vary magic, equipment, company and the order of discoveries. |
| 1.72 · The Things We Leave Behind | Remember who arrived and who helped. Return to changed work, friendships and invitations. | Compare assisted, declined, late and unseen events, both Ashen endings and a traveler who stayed home. |
| 1.73 · The Long Way Home | Fit an old map to real landmarks. Decide who will keep a reopened road and whom it serves. | Vary witnesses and clue order. Test both sides of the junction and prove essential access under each outcome. |
| 1.74 · A Quiet Morning Somewhere Else | Engineering. Revisit the full world for compatibility, memory, pacing, persistence, balance and polish. | Repeat the baseline and long circuit, stress overlapping obligations, publish a clean final release run. |
| 1.75 · All Roads Lead Somewhere | Walk the road you chose. Deliver the last misdirected parcels. Two old correspondents meet. Stay for the ordinary morning. | Revisit the route, shops and letters, test postgame and linked replay in separate slots. Invite unscripted play. |

## The wheel that went ahead

[Jemima’s delivery](../guide/wheel.md) in 1.64 goes from Windmere to Vico’s stall in Brindlewick. Players can find it from either end of the road without choosing a story. The reeds, Sasha, Ama, three schools, a packing case, a bought spare and a signed practice yard all lead back to one axle. The road stays safe.

[One More Setting](../guide/wheel.md#one-more-setting) in 1.65 puts the spare lid to work for Marn. Pip’s round connects Talla and Ivi. Follow Vico’s onions, read with the apprentice and eat outside the Copper Kettle, in the yard or under canvas. Keep [both forecasts, held visits and the dawn errand](../archive/releases/1.65.md) in the schedule checks.

[The Tooth Gate](../guide/wheel.md#the-tooth-gate) in 1.66 keeps the road safe. The [iron watch](../architecture/simulation.md#the-tooth-gate) shares a whistle beyond a signed boundary. Keep [both ways through](../archive/releases/1.66.md), the market walk and all surviving groups as examples for 1.71. Compare preparations in the same field before adding another patrol.

Use [one clock and one receipt](../architecture/simulation.md#a-delivery-on-the-road). At the stall distinguish waiting from unloading. Only the latter pays. Talla’s hooks let the buckets stay behind as a working instrument. Carry the [return cases](../archive/releases/1.64.md) into the next visit. Weather can reveal the smaller cups without gating the delivery.

Later, bells turn up in an orchard and an inn receives hinges. A letter dated tomorrow leads to a missed meeting. Trace sightings to the bad night, then compare an older survey with what the roads serve today. The route remembers *addresses*, not the cause of the long night. Keep the stakes local. A fast public crossing and a sheltered road maintained by neighbors both cost somebody something. Change actual traffic, stalls and greetings. Walk the last letter to its door. Leave the goose some credit.

Open decisions include the missing friend, the old survey’s keeper and the final route choices. Check names and foreknowledge against [the campaign](../lore/campaign.md), the riders, the Far Shore and Veska before casting. For each return, record who knows, what changed, what happens without the player and what an ordinary traveler can still do.

## Seven things to prove together

* **Wilderness.** Small C tables select between travelers, repairs, natural finds, magic, signed danger, absurdities and silence. Use stable IDs, route and terrain anchors, sight lines, game time, weather, local access, conflicts and cooldowns. Reserve people and places once. Never appear on the player, obstruct travel or require luck. Separate ambient visits, returns, permanent restorations and one-time claims.
* **People.** Extend [routines](../../src/game/routines.c) with work, social stops, shelter and occasional journeys. Animate nearby, stagger regional steps and reconstruct distant stops on entry. No off-map pathfinding or visible jumps. Hold conversations, payments and puzzles. Story overrides, current directions and an accessible fallback take precedence. Derive a few personal memories from real decisions.
* **Danger.** Reuse signed encounters, readable tells and safe retreat. Alternate guard, flanker, ranged, heavy and interruptible support turns. Give territorial creatures a warning and a leash. Constructs react to the ground. Test elites with a clue, distinct silhouette, bestiary entry, openings, retry and bounded prizes. Frost delays, Glow exposes and Growing shelters. Keep weapon and peaceful answers, view-safe attacks and safe reloads.
* **Identity.** One model and shared [gear actions](../architecture/workshop.md), shallow pages for traveler, equipment, mastery, magic and recognition. Audit XP and the damage cap before touching the curve. Preserve every point, technique and outfit. Teach blades, archery, magic, defense, exploration and craft through a safe lesson and a different practical use. Derive titles and Nightwarden trust from evidence or a short demonstration. Let players decline, retrain and mix [builds](equipment.md).
* **Trade.** Audit all eight businesses, income, resale, recipes, storage and late spending by play style. Connect mine to smith and catch to inn, then garden, ship, timber and restored heat where earned. Give a merchant a home, route, specialty and alternative source. Test empty and full purse, bags and storage, repeated rest, alternate orders, interrupted purchase, reload, refund and resale. No essential investment, debt, absence penalty or free production loop.
* **Life.** Compare species-specific feeding, curiosity, rest and shelter. Sasha can investigate a track and settle at the fire. A dragon can wait for warmth. Keep paths clear and interactions reliable. Match people’s hands to their work, feet to ground, wind to signs, smoke and rigging. Review close motion sequences, warning contrast and sound-off cues. Budget voices and leave space between incidental sounds.
* **Engineering.** Reserve measured limits before adding actors. Persist only phase, necessary time or route, decisions and claims. Derive transient activity separately from cached scenery. Keep [bank rotation and sync](../architecture/storage.md). Save consequential changes together. Test corrupted, interrupted, older and unknown records. No writes for each step, clock tick or bird.

## Evidence before and after

Carry [the Compass](whole-road.md#the-travelers-compass) through all seven strands. At 1.63 budget the cost of finding a destination on fresh and mature travelers. Before each schedule ships, follow the actual clue during work, sleep, travel, weather, events and permanent moves. Hold a conversation or transaction across the change. Check last-known hints, a reachable alternative and guidance after reload. Keep secret destinations secret. Repeat on changed roads with wildlife, merchant deliveries, danger, equipment and companion choices. A cached street must never restore yesterday’s resident.

Record the actual [capacity](../architecture/capacity.md) after 1.62. Check music masks and box selection across word boundaries, story and job IDs, action masks, bestiary, people, 256-area wildlife limit, preparation, standing, recurrence overflow and writer allowance. Set and enforce per-scene and per-update limits for events, residents, travelers, wildlife, fighters, companion actions, props, effects, searches, scheduled and distant transitions, and additional bytes per save.

Keep [device evidence](../PERFORMANCE.md) separate. Match camera, route, hour, weather, build, storage and unit. Vary party and population one factor at a time in Hearthvale. Reproduce the long Drowned March cluster. Separate simulation, visibility, actor pose and submission, collisions, static and moving geometry, water, weather, audio, swap and save stages. Identify estimates and unobservable GPU costs. Test [cold and prepared travel](travel.md), canceled choices and return to changed regions. Preserve population and atmosphere.

Measure **current** and peak resident memory and live allocations separately. Repeat cottage, crowded street, delivery, interior, portrait, gear, magic, patrol and retreat, flight, sea and cottage at the same camera. Separate initial cache fill from retained growth and account for diagnostic storage. Aim for two hours mixed play on an available idle unit with private synthetic slots and bounded logs.

Stress deterministic seeds across regions, shifts, weather, rest, jobs, trade, fast travel, profile migration and linked replay. Reject missing or duplicate actors, invalid anchors, broken hints and repeated rewards. Compare representative shared and direct checkpoints including both banks, input, simulation time, seed, selected event and relevant audio and pose state. Never share on appearance alone. Keep the full final run distinct from corrective retests. [Human observations](../PLAYTESTING.md#on-the-living-roads) remain separate.

## What moved

[Original sequence](../archive/roadmaps/ash.md#163-to-186). The later work moves together by thirteen releases so that the Ashen ending and review have room, the roads can use their consequences and the small world still gets its own change of scale.

| Previous | Now | Dependency and evidence to keep |
|---|---|---|
| 1.54–1.62 | Unchanged | Ashbank through Practice, reliability before the palace and whole-road review afterward. Check both endings and the morning after. |
| After 1.62 | 1.63–1.75 | The reviewed kingdom supports the road journeys above. Carry the resulting decisions forward. |
| 1.63–1.70 | 1.76–1.83 | After the reunion, tea at the cottage. Cross floorboards, grass, night bakery, bell tower and pond in 1.77–1.81. Test Sasha is a Mountain at 1.82 and the open door after Big Again at 1.83. |
| 1.71 | 1.84 | Safe and Sound, Fourth Time. Full interaction sweep and scale, save and return checks only. |
| 1.72–1.78 | 1.85–1.91 | Found and name the valley. Place, paint, reload and visit houses, shops, school and harbor at 1.86–1.89. Matched pictures for the 1.90 art pass before Its Own Bell. |
| 1.79–1.86 | 1.92–1.99 | The Moon follows the first festival. Win or befriend each guardian at 1.93–1.97. Replay the whole game on available units at 1.98, the Platinum Edition, before Goodnight, Everybody. |

Keep [Age of Dawn and the wider campaign](../ROADMAP.md#commitments-beyond-the-schedule). Check [the action schedule](action.md) across every move.
