# The Whole Road Again

[Roadmap](../ROADMAP.md) · [Ashen Kingdom](ashen-kingdom.md) · [Defects](../KNOWN_ISSUES.md) · [Human questions](../PLAYTESTING.md)

[What shipped in 1.62](../archive/releases/1.62.md) · [How the compass works](../architecture/navigation.md) · [What still needs a player](../KNOWN_ISSUES.md#open-travel-reports). Keep these five passes together for each whole-world review. Reserve time to fix, replay and look again. Leave new adventures to content releases.

| When | What a player should notice | Evidence before moving on |
|---|---|---|
| 1.59, before the palace | Arrive in sight of the bell. Get a useful next action at a door. Recover anywhere from the bakery to the high walk. | Chase the reported returns, compare the map, journal, button and result on both sides. Inspect every landing. Revisit all five Ashen stories with interrupted mechanisms, changed heat, gear, spells and saves. Retain matched timing and memory evidence. |
| 1.62, directions | Follow a lead through to its consequence with just the ordinary controls. | Start with every journal story and every job. Cover each stage and alternative, including travel before acceptance, an early solution, a closed door, a missing friend, leaving mid-task and a reload. Check the next available action in play, its prompt, hint, map and compass. Confirm the interaction actually changes the right state once. Record untested branches. |
| 1.62, people and continuity | Conversation makes sense before, during and after an adventure. Earlier friends, decisions and useful objects still matter. | Inspect portraits, voice, line length, choices, cancel, input held over a page turn, controls and sound off. Check changed routines, old and alternate endings, visitors, companions and an unaffiliated traveler. Trace each new reaction to evidence the character could know. |
| 1.62, growth | Returning travelers can see what they earned and still have interesting choices. Peaceful and action paths both work. | Audit XP, levels, effective bonuses, coin sources and sinks, cap feedback, item and quest limits, teacher requirements, techniques, trade, full packs and saved preparations. Compare fresh, mixed, late, old and linked travelers on shared challenges. Test interrupted rewards, duplicate claims and reversible choices. |
| 1.62, motion and places | Faces, feet, equipment, attacks, terrain and landmarks stay readable while moving. | Check matched views and consecutive frames around turns, occlusions, light changes, impacts, arrivals and landings. Include residents, friends, ordinary animals, enchanted enemies and flying or swimming creatures. Look at actual motion as well as draw-order differences. Audit interaction positions against collision and the visible scene. |
| 1.62, engineering | Travel, play and saving stay responsive over a long evening. | Recheck Hearthvale, the March, cold and prepared arrivals, dense scenes, input, audio, hot and retained resources, and sync tails. Compare direct playback against a shared render with the same inputs, banks, time, seeds and checkpoints. Run clean release checks on the final build and account for each device separately. |

For each pass keep concise coverage, reproduced problems, fixes, representative comparisons and open questions in the release evidence. A replay that already knows the answer cannot tell us whether someone understood the clue. Follow the [session cards](../PLAYTESTING.md) when invited. Continue independent checks while awaiting feedback.

**Sequencing.** These broaden the two existing reviews. The palace and ordinary morning shipped together in 1.60, followed by [Practice](../guide/practice.md) in 1.61. The return note, guides, paired routes and checks in 1.62 give the next review its starting point. The resulting paths, persistence tests and measured costs feed [Living Roads](living-roads.md) from 1.63. Reuse the checks through its 1.74 review and [final qualification](forging.md). Preserve [optional action](action.md) in gameplay releases.

## The Traveler’s Compass

This is the player experience standard for the five passes above, starting with new work now. Each pass can ship corrections in stages. Leave time to play the corrected game across passes before closing 1.62. The [current implementation](../architecture/navigation.md) already supports directions, hints and detours. The following are **acceptance criteria**, including work still to build.

| Responsibility | Main pass | What to prove together |
|---|---|---|
| 1. Trust the directions | Directions | Inventory every story, job and activity family by stable ID. At each stage reconcile the journal, map, needle, speech, prompt and action. Check outside, inside, above, below and on return. Track branches, exceptions and untested combinations. |
| 2. Know when something happened | Directions and growth | Distinguish arrival, availability, action, handoff, reward, ending and optional return. Show the useful verb or a concrete reason to wait or try elsewhere. A full pack, busy actor, held button or failed write must never bury a required step or pay twice. |
| 3. Choose how much help to get | Directions and engineering | Build the four guidance choices below on one route. Follow, clear, browse, detour and resume without stealing focus. Test unsolicited clues, requested help, safety and spoiler boundaries separately. |
| 4. Find a friend | People and continuity | From home without a pin or unlocked travel, trace every recruit through clue, meeting, friendship, selection, dismissal, reunion and reload. Keep specific journeys for Reed, Andarna and Sasha. Check Friends, outfits, restricted travel, event absences and the trip alone. |
| 5. Remember and relearn | People, growth and engineering | Build the optional return view below. Explain actions plainly alongside the story voice. Show how to find and use rewards, recover earlier teaching and reconsider consequential choices. Test mute play, buttons held over transitions and independent settings. |
| 6. See the way | Motion and places | Walk in from more than one side and arrive by travel. Align landmark, camera, collision, prompt and action. Check light, crowds, weather, animation and unusual heights. Prefer silhouettes, signs and clear approaches to extra HUD. Keep hidden discoveries hidden. |
| 7. Learn from players | All five passes | Follow what is shown from ordinary saves as well as rehearsed routes. Preserve separate [human questions](../PLAYTESTING.md#finding-the-way), comparisons, hardware evidence and unexplained reports. Turn each reproduced failure into a regression. |

### Choice and recovery

* Offer **Explorer** for self-directed walks with optional tracking, **Traveler** for familiar guidance and quiet arrival cues, **Pathfinder** for landmarks, floors, handoffs and missing conditions, and **Helping Hand** for explicit verbs, controls and recovery. Keep interaction and danger cues in every mode. Adapt to existing settings, prefer a reversible choice per traveler and preserve older preferences. Keep combat, reading aids, rewards, achievements and stories independent.
* Give clues in stages, from a recognizable landmark to an explicit action only when requested. Let players ask again. Give individual companions optional, occasional ways to help through movement or attention. Keep them clear of doors, the camera and combat. A player traveling alone must have a fair route.
* Make **What was I doing?** easy to open and dismiss. Show where I am, what I chose, a known development, who is with me, the immediate step and any obstacle. Explain how to pick it up again, leave or get home. When wandering or finished, offer interests without assigning a quest. Test fresh, old, busy, fully settled and untracked travelers. Derive facts from play. Never guess which event was most recent or require a clock or network.

### Carry it onward

Apply this to the [palace and Practice](ashen-kingdom.md), then require the tested guarantees before [Living Roads](living-roads.md) increases traffic. Keep them through the 1.75 reunion, the final Compass review and maintenance. For each changed journey, demonstrate the ordinary path, a wrong turn, an interruption and an independent choice. Preserve difficult challenges, satisfying peaceful routes and long quiet walks.
