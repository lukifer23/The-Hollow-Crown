# Issues to reproduce

[Handoff](HANDOFF.md) · [Measurements](PERFORMANCE.md) · [Human questions](PLAYTESTING.md)

[Severity and release decisions](roadmap/forging.md#release-decisions) apply now. Fix destructive or blocking defects immediately. Keep unresolved player reports separate from related automated fixes.

## Save refusal after asking Ivi

High • reproduced in automation, [corrected for 1.67](archive/releases/1.67.md#ivi-and-the-copied-notice). On earlier versions, asking about the biggest track using only a copied notice could prevent a save until another sign supplied the evidence. If a save fails, stay in play, find a track for An Ear to the Ground and confirm a successful save before leaving. Retain both banks. No corresponding player report.

## Open travel reports

The [unaided return walk](PLAYTESTING.md#finding-the-way) is still open, including the first clues for Reed and Andarna. The fixes below cover specific reproductions. A passing recording cannot identify the original wrong turn.

* Arrival can leave the next action unclear, appear to miss completion or immediately direct a return. The reported adventures remain unidentified. In 1.59, [Barley at the mill](../tests/roost.c), [24 visits](../tests/discover.c) and [optional challenges](../src/game/challenges.c) now keep a useful direction indoors. Check both sides, story versus pin, the action, reward and reload. Continue the [whole-road review](roadmap/whole-road.md) against any specific examples.
* A selectable waybell appeared behind a door. The reported location is unconfirmed. In 1.59 we moved four obstructed bells clear of scenery at Bellbough, the March, the Low Crypt and Osier. The [arrival test](../tests/bellview.c) checks the traveler and two or more walkable views of the bell at every stop. Check the ordinary camera and the reported route again on a handheld.

### Dragon House map

Critical on affected earlier builds. Opening the room map could crash the game. [Reproduced and fixed in 1.70](archive/releases/1.70.md#a-missing-map-description). Until updated, leave the Dragon House before opening the map. No report of save damage.

### Ivi’s frames

[Leaving a watch](gallery/button.md#back-in-brindlewick) no longer holds the camera on empty ground after a waybell trip. In [1.70.5](archive/releases/1.70.5.md) the coat cleared the portraits and Ivi began counting frames on the first visit. [Check zero through eight](../tests/neighbors.c), a full purse, payment on the first visit and no second payment on return. The recorded views and reward checks leave unaided understanding open.

### At the hot stone

At the forge the new address book could take the prompt while the traveler faced Pip’s duck. Vico’s awning could also hide the duck. [Both approaches](archive/releases/1.69.md#whose-press) now have controller and camera checks.

A camera nudge in Emberfall exposed a cut through a towel. A separate issue flipped the lit side of a lantern on Topsy. Both were [reproduced and corrected for 1.69](archive/releases/1.69.md#two-older-views). Keep the same approach and both lantern poses. These observations came from offscreen playback.

### Close to a door

The [two paths through the big room](gallery/portrait.md#past-the-fish-tank) showed a wider seam flickering beside the rug. The [floor repair](archive/releases/1.67.md#under-the-rug) covers rooms built with the same joinery. Check low walking views of the fish tank, the bookcase and another house on the handheld. The close edges of the nut jar and a distant shelf are still worth watching.

In the [1.66 walking views](gallery/tooth.md#two-old-doorways) a camera nudge caught the cottage boards flickering and a brace across the traveler’s face in the West Yard. Both isolated routes now pass. Try turning while backing up to the Owlhold exit and walking in with the whole party at home. The automated checks sample particular moving views.

### The road to Windmere and the last star

* On the [first walk west](gallery/setting.md#the-road-west), the bell story can still point east. The needle now identifies Orrin. Verify that a player can explain the turn and take a detour without losing the original lead. The unidentified turn-back reports remain open.
* The loaded cart could hide the traveler at the gate. [The matched walk](gallery/wheel.md#the-gate) now clears the view. Try following alongside it with a large companion and then turning back.
* A sparkle on the teapot came from overlapping sides of the handle. [The camera test](../tests/flashes.py) keeps that view as the journey grows. These are separate from the waybell report.

### Reproduced during the 1.62 review

These are development corrections. Keep the field reports above open for an independent attempt.

* **Wrong lead after a detour.** Reading a quest map could replace the chosen trip. The cottage door could give Orla priority over an invitation. [Detour](../tests/detour.c) and [early travel](../tests/journal.c) keep the original destination. A job from Snaffle Gully now uses its actual road. Visiting a friend and saving inside keeps that visit until the greeting.
* **Arrival without an action.** At a named Hearthvale landmark, the needle could resume the old quest over an unrelated A prompt. [Arrival checks](../tests/forks.c) hold the name until inspection or departure. At Osier, the trip back to the jetty now says to show Rill the ticket. The skate lesson checks the actual tile. Captain Clack's rematch stays live while he is testing you.
* **Two requests for one person.** Ivi could start a dragon lesson instead of hearing the traveler's news. [Test both orders](../tests/kinds.c). Give the cloak, step lesson or lamp its own reply. Keep the lamp available after other visits. Back and Stories pressed together now follow Back.
* **Losing the purchase price or a find.** A full purse could swallow part of a sale. A chest could move on without giving the traveler everything. [Exercise the exchange](../tests/money.c) at both limits. A conversation award deliberately pays only the coins that fit. Watch whether the changed amount and the [growth page](guide/skills.md#how-you-grow) are understood.
* **A bird across the lens.** [The approach to Reed](gallery/compass.md#four-places-to-get-your-bearings), the diving hood and the perch by the flag have matched captures. Check other angles during real play. A clear frame alone gives no guarantee about the crossing.
* **Late saves.** The [second handheld](archive/releases/1.62.md#handhelds) paused at the directory sync on Footlights and file sync on Detour. The [Bellwater save](archive/releases/1.70.5.md#handhelds) took 136 ms, including 131 ms of file sync. Keep measuring separately from cold arrival and ordinary play.

## Confirmed in earlier builds

| Severity and version | Reproduce and observe | Expected and affected code | Status and retest |
|---|---|---|---|
| Medium · 1.66 candidates | Take a detour into the Tooth Gate before returning to Orrin. Approach the latch after quieting the watch. | A lead outside the field could point at village coordinates. The gate marker could send the traveler into danger. | [Use the exit](../src/game/journal.c) for outside work and the near side for the handle. Keep the [two walks](../tests/flockwalk.c) and ask about the turn after a break. The wider arrival reports remain open. |
| Medium · 1.64 | Walk west to Windmere or east to the falls before talking to Orrin. | A return arrow gave a direction without saying why. | [Both gates](../tests/wheelchecks.c) now name Orrin only on his errand. Covers the four guidance settings, manual overrides, clearing and meeting Orrin. Independent retest open. |
| Medium · 1.65 candidates | Follow the sheepfold errand in the morning or come to the bell after supper. | Marn left during the request and Pip could block the approach. | Moved market time and changed the route to the loom. Kept [both days](../tests/livingday.c), the older journeys and [held visits](../tests/settingchecks.c). |
| Medium · 1.61 candidates | Read the longer notice, carry a letter or watch the upper spar. | Keep both choices legible, point to the next stove and separate the planks on the rail. | [Corrected and replayed](archive/releases/1.61.md#things-that-went-wrong). [Unaided retest](PLAYTESTING.md) open. |
| Medium · 1.60 candidates | Follow the lift between the court and the table, then inspect the tower from outside. | The lift was absent from the map. The shutters were edge-on and some signs still implied one hand controlled all the heat. | [Both directions](../tests/discover.c), active markers, [two sets of windows](gallery/winter.md) and replies tied to the signed agreement. Recheck the route home without an escort. |
| Medium · 1.59 candidates | Follow Uncle Loft’s first lead, look at the little stove, Hall doors, Drover’s notch, the six dragons or the names on the oars. | An early path was unavailable. At 480 wide, detail disappeared, overlapped or changed with tiny movements. | [Restored lead](archive/releases/1.59.md#what-the-checks-found) and [matched pictures](gallery/quiet.md). |
| Medium · 1.58 | Put on the concert before meeting Orrin. Follow the bell story, or try the stand again. | The book sent you to the bell. Pressing A restarted the song while four people were busy. | [1.59 concert check](../tests/band.c) points to the bandstand until the last note. The old directions then return. |
| Medium · 1.58 candidate | Look through the high window, or at the gables behind the four bells. | The camera skipped its portrait pose and two little roofs overlapped. | [Face, eye and moving scene checks](archive/releases/1.58.md#final-checks) after correcting both. |
| Medium · 1.58 candidate | Ask for the last page of the Book of Everybody while up on the high walk. | The needle looked for snow in the traveler’s room. Check the ground in Hearthvale. | [All pages](../tests/everybody.c) and all hours from the high walk, including winter and the weather drawers. |
| Medium · through 1.57 | Try to find Reed or Andarna before learning their names in Friends. | Missing names and the closed coast gave little direction. | [Changing clues](../tests/pets.c) and landmarks in 1.58. [Unaided retest](PLAYTESTING.md) pending. |
| Medium · 1.55 candidate | Enter the Bellows on Odyssey, then look towards the tuning-room door. | Two leaves in the same plane flashed at the entrance. [One wall and one door](archive/releases/1.55.md#final-checks), both routes checked against full geometry. |
| Medium · 1.55 candidate | Ask the field book where to find Neris before clearing the road. | The needle could lead past the closed gate. It now starts with Pellen and waits for the road to open. Both location captions fit the page. |
| Medium · 1.54 candidate | Ask Sennet about the post after coming up behind him. Speak to the bakers as the smoke turns. | The camera saw a hood instead of the speaker. Winnow also snapped round one frame into the handoff. | [Fixed the two kinds of turn](archive/releases/1.54.md#what-caught). Checked 86 views, both journeys in motion and the 480-wide conversation frames. |
| Medium · 1.53 candidate | Walk into the Copper Kettle, out to the yard and back. | The map skipped the inn at its front door. Each door should advance just one room. | [Fixed the connection](archive/releases/1.53.md#what-caught). Retested all four crossings, map, collision and needle. |
| Medium · through 1.51 | Follow The Bell in the Water in Bellbough. Read Leave a Light On, open its map, press Start, B, B. | The journal jumped to the tracked page. A completed page should stay open and the other journey keep its needle. | Fixed in [journal](../src/game/journal.c). [Before](shots/return/old.png) · [after](shots/return/return.png). [Two-way checks](../tests/reader.c) also go through the world map. |
| Medium · through 1.51 | Follow Dot’s Little lights near an unlit site. Try the wildlife frames in a second habitat for the same animal. | An area alone gave no nearby light to aim for. From a second habitat the map could point to another region. Both buttons should agree with the needle. | Fixed in [farmap](../src/game/farmap.c) and [wilds](../src/game/wilds.c). [Check the light](../tests/again.c) and [nearby creatures](../tests/neighbors.c). |
| High · through the first 1.51 build | Stand just behind the beach shell on the Glass Coast at low tide. Press A. | The sea came in over the traveler and saving failed. Keep low tide while the player stands on the flats. | [Fixed and retested in 1.51](archive/releases/1.51.md#what-caught), including an ordinary traveler at the tideline. |
| Medium · 1.51 candidate | Read the first four pulls in the galley. The bell took the room over budget and the instructions hid the pull. | Read the rule and see the moving rope together within 205 KiB. | [Reworked bell and framing](archive/releases/1.51.md#what-caught). Both routes exercised, including the return. |
| Medium · 1.50 candidate | Play the forest fight, draw the bow and watch the hand and guard. | Keep the grip and the guard distinct in motion. | [Separated the surfaces and checked both crossings](archive/releases/1.50.md#what-caught). |
| Medium · 1.49 candidate | Board with all earlier ports open. The pennants put moving deck detail at 5,336 triangles. | Stay within 5,300 at all distances. | [Changed distant fittings, retested at 5,222](archive/releases/1.49.md#what-caught). |
| Low · 1.48 candidate | Look up Tavi in the valley pages. The first address exceeded the type allowance. | Keep addresses within 268 pixels. | [Shortened to 219 and checked at 480](archive/releases/1.48.md#the-striped-awning). |
| Low · 1.43b | Sit at the first shared bench with 99,994 XP and a friend. | The delayed note said full after giving five XP. | Fixed in 1.44a. Keep the accepted amount with the pending note. [Retested](../tests/together.c) below, at and across the limit and on a repeat visit. |
| Medium · 1.43a–1.43b | Whatnow, frame 446. B from the Hush Below map. | Rebuilding the list on close took most of a 67 ms frame. Return to the book directly. | [Fix after 1.43b](PERFORMANCE.md#closing-the-hush-below-map). Matched original-unit replay, 18.10 ms. |
| Medium · 1.41–1.43 | Start a traveler, click a stick and keep asking for More ideas. Only one of 15 actionable notices appeared. | Rotate all available invitations while preserving the selected route. [Shared ordering](../src/game/contents.c) and [suggestions](../src/game/whatnext.c). | [1.43a](archive/releases/1.43a.md#following-a-real-traveler) retested all 599 saved states with multiple options. |
| Medium · through 1.42 | Speak to Major Toots from behind the show tent, visit the baths or load a long traveler name. | A hat or pool edge could hide the speaker and numbers could run off the panel. | [1.43](archive/releases/1.43.md#what-the-camera-sees) checks real face crops and the longest name, level and time together. |
| High · 1.41 candidate | Run tests/battered.py 25 141. Change the big room to the Snug before using the red book, then light the fire. | A record without the visit should fail at load. It opened and the next save failed. | [Fireside reader](../src/game/fireside.c) · [retest](archive/releases/1.41.md#checks-and-corrections). Fixed in build D. Keep the other bank if this record is rejected. |
| High · 1.40 candidate | Run tests/battered.py 25 140. Seven routes share a change from Warm Rock to the fair. Serve dishes and the next save fails. | The reader should reject a fair or shed location with no arrival. | Fixed in [1.40](archive/releases/1.40.md#checks-and-corrections). Check 105, full damage sweep and a real fair visit in isolated handheld replay passed. |
| High · 1.34a candidate | A checksum-correct edit can put a traveler in Warm Rock before it opens. Reproduce with tests/battered.py 25 1341. | Refuse impossible visits before restoring a traveler. See [save checks](archive/releases/1.34a.md#save-and-navigation-checks). | Fixed at four destinations. All 131 routes retested. |
| Medium · 1.34a candidate | Follow Wobble's star from the big room or the far side of the loft. It can lead back to the cottage or omit the shortcut. | The [journal](../src/game/journal.c) and [roads](../src/game/roads.c) tell you which way out. | Fixed. Both room exits, waypoints and earlier hints retested. |
| High · 1.31–1.33 | Run sixkinds or peak on card. In [peak](archive/validation/32-131.md#physical-133), 106 of 347 save intervals on **each** unit take over 60 ms in finishSave. Input and presentation wait. | Durable saves with responsive presentation. Check post-save notice and map lookups as well as storage. | Fixed in 1.34. Repeated notice lookups cost more than the write. [Matched runs](PERFORMANCE.md) on both units cleared the 60 ms tail with both syncs intact. |
| Medium · 1.33 | Change regions in peak. A transition reached 146.52 ms on the third while save work was only 12.16 ms. | Smooth transitions. Separate map construction, stream/upload, display and save work. | [Final 1.34](archive/releases/1.34.md#matched-full-peak-runs) took 119.595 ms at Windmere and 81.856 ms at Bellwater on the third unit. Windmere still needs work. |
| Capacity risk · 1.33 | Run the [busy-view check](../tests/weight.py). Windmere uses 40,461 of 40,500 submitted triangles at p95 on readyornot. | Leave room for landmarks and flight. Check the separate packed vertex limit too. | 1.34 retested at 33,415 of 40,500 on the busier route. Watch the separate 16,583 welded vertices left in [one regional slot](architecture/capacity.md). |
| Medium · through 1.33 | Run python3 tests/folio.py after a desktop build. Twelve creature leaves have home or type captions wider than the 240-pixel allowance. The longest spans 374 pixels. | A caption stays within the left-hand page without squeezing type. See [field book](../src/render/fieldbook.c). | Fixed in 1.34. Shorter captions and directions checked across the book. |
| Medium · 1.34 diagnostic | Open meeting at finaleBell. A 124 ms pause and 7,040 KiB peak increase on the long run. | The renderer should fetch one picture for the page. | [Matched 247-frame segment](archive/releases/1.35.md#third-handheld) after the page-cache change. 92.02 to 35.98 ms for the first picture. |

## Pause and input

| Severity and version | Reproduce | Behavior and expected result | Next check |
|---|---|---|---|
| Medium · 1.44 | Disconnect a controller at the mill, theater or west yard. | A bout could keep running. Those pages also used a menu delay absent from benchmark playback. | In 1.44a [live input](../src/platform/main.c) uses the action path and pauses a bout. [Tested](../tests/hammer.c) loss twice and recovery. Check live handheld pacing separately. |
| Low · 1.43b–1.44 | Pause a yard trial, Rattlefin or Whorl and wait. | Time on these pauses counted toward the [traveler clock](../src/game/travels.c). No effect on progress or rewards. | Fixed in 1.44a. [Tests](../tests/hammer.c) hold each pause for 30 seconds of synthetic time and verify both totals and the visit. |

## Continuing investigations

| Severity and version | Reproduction | Actual and expected behavior | Evidence and next check |
|---|---|---|---|
| Medium · 1.53 | From greenLintel, return across Hearthvale on the connected trip. | 666 of 3,992 play frames over 30 ms. Aim for a steady walk with companions even on a late traveler. | [Two different profiles](archive/releases/1.53.md#second-handheld). Repeat the same route and inspect moving submissions before changing detail. |
| Medium · 1.52 | Full Odyssey on the second, 26 frames before aBiggerBasket. | One 209.65 ms page frame, 188.33 in directory sync. Keep input responsive without weakening durable saves. | [One of 2,704 writes](archive/releases/1.52.md#the-whole-journey). Compare matched isolated runs before changing the writer. |
| Medium · 1.45 | Replay Odyssey from the last save before aboveTheTeaJars on the original. | Frames 2,400–3,799 run at 40.7 presentations/s on the way home. The theater keeps up. Aim for 50–55 outdoors. | [Recording](archive/releases/1.45.md#original-handheld). Match the approach across builds and inspect dense views and draw time separately. |
| Medium · 1.44b | Full Odyssey on the original, dialogue frame 93,896. | A save took 206 ms, including 197 ms in directory sync. Preserve durable order and investigate pauses over 100 ms. | [One of 2,374](archive/releases/1.44b.md#the-whole-road). Compare the same card and input before changing the writer. |
| Medium · 1.44b | Cross the Drowned March on Odyssey around frame 174,300. | [33 in a row](archive/releases/1.44b.md#the-whole-road) on the original, [21 on the second](archive/releases/1.52.md#the-whole-journey). | [Ground print fix](PERFORMANCE.md#the-march-crossing) reduced the matched 21 to one on the second. Verify on the original when available. |
| Medium · 1.44–1.44b | Confirm Windmere after Emberfall on Millrace or Osier on Odyssey. | Four [1.44 arrivals](archive/releases/1.44.md#arriving-in-windmere) exceeded 110 ms on the original. Keep a complete first frame and shorten the delay. | [1.44b](archive/releases/1.44b.md#where-time-went) kept Windmere ready twice on Millrace, 31.47 and 32.7 ms. The short Odyssey took 116.4 ms. The [full journey](archive/releases/1.44b.md#the-whole-road) kept Windmere ready, 28.895 ms. Check cold packing costs. |
| Medium · 1.63 | Walk with Reed and Len, then compare the separate late Hearthvale stretch. | Uneven frames in both. Villager drawing has the largest measured influence in the first. | [Matched controls](archive/releases/1.63.md#second-tekko-field-comparisons). Reduce the cost with the full cast in view before adding crowds. |
| Medium · 1.43a | Play Whatnow through Hearthvale. | 548 of 549 ordinary play intervals over 30 ms are here. Aim for smooth travel on the same route. | [Third unit](archive/releases/1.43a.md#third-handheld). [Original probe](PERFORMANCE.md#closing-the-hush-below-map) also shows a slow group. Compare draw and swap by viewpoint. |
| Medium · 1.38 | Use midnight from westOfTheSquare. Return to title after naming the porter. | 191.37 ms saving, 204.12 ms between pictures. Investigate every pause over 100 ms. | [Release frame 1,335 and two instrumented repeats](archive/releases/1.38.md#third-handheld). Did not recur. Compare the full frame and sync stages on another card. Preserve both bank and directory sync. |
| Medium · 1.35 | From markedInChalk on roost, use the waybell for Windmere and Blackroot. | Landscape work holds two transitions over 100 ms. Both should stay responsive even when confirming quickly. | [Measured CPU, upload and save times](archive/releases/1.35.md#third-handheld). [Preparation during map browsing](archive/releases/1.37.md#reading-the-waybell) took both below 37 ms for a 60-frame pause. [1.44b on the original](archive/releases/1.44b.md#where-time-went) still took 116–117 ms at Windmere and 98–99 at Blackroot with immediate confirmation. Check the cost of packing on ARM. |
| Medium · 1.34 diagnostic | Full odyssey on the third unit with logging on the card. | Three of 1,907 saves took over 100 ms. Sync latency can hold up presentation. | [Stage log](archive/releases/1.34.md#a-sustained-journey-on-the-third-tekko). Compare logging in memory and a second card when available. Never interrupt a pending save. |

## Visual checks and remaining questions

| Priority | Place and starting point | What to look for | Next check |
|---|---|---|---|
| Medium | Stand with a sword, switch to bow, draw and release in an open field. | Prior review noted a flat sword pose, sudden appearance and disappearance, and little visible draw. Hands should stay on the grip and a shot should show tension and recovery. | [1.35 draw and recovery](shots/roost/draw.jpg) and pose checks passed. Ask a player how easy the release is to read. |
| Low | Start Stellum’s trick near the wooden posts in the small circus. | A post may intersect the camera. The trick and companion should stay visible. | 1.35 retested the sequence with the post clear of the camera. Keep an eye on other trick views. |

If a save warning appears, [keep the system powered](TEKKO.md#keeping-your-place). Preserve both banks. New findings need the version, route, starting state, exact actions, expected and actual result, safe recovery, subsystem, evidence and the build that passed a retest. Store personal profiles and device logs privately.
