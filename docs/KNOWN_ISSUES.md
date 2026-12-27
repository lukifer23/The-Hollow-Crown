# Issues to reproduce

[Handoff](HANDOFF.md) · [Measurements](PERFORMANCE.md) · [Human questions](PLAYTESTING.md)

## Confirmed in earlier builds

| Severity and version | Reproduce and observe | Expected and affected code | Status and retest |
|---|---|---|---|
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
| Medium · 1.45 | Replay Odyssey from the last save before aboveTheTeaJars on the original. | Frames 2,400–3,799 run at 40.7 presentations/s on the way home. The theater keeps up. Aim for 50–55 outdoors. | [Recording](archive/releases/1.45.md#original-handheld). Match the approach across builds and inspect dense views and draw time separately. |
| Medium · 1.44b | Full Odyssey on the original, dialogue frame 93,896. | A save took 206 ms, including 197 ms in directory sync. Preserve durable order and investigate pauses over 100 ms. | [One of 2,374](archive/releases/1.44b.md#the-whole-road). Compare the same card and input before changing the writer. |
| Medium · 1.44b | Cross the Drowned March on Odyssey around frame 174,300. | 33 play frames in a row above 30 ms. Aim for consistent control at the normal cadence. | [Full run](archive/releases/1.44b.md#the-whole-road). Check draw work and camera direction. |
| Medium · 1.44–1.44b | Confirm Windmere after Emberfall on Millrace or Osier on Odyssey. | Four [1.44 arrivals](archive/releases/1.44.md#arriving-in-windmere) exceeded 110 ms on the original. Keep a complete first frame and shorten the delay. | [1.44b](archive/releases/1.44b.md#where-time-went) kept Windmere ready twice on Millrace, 31.47 and 32.7 ms. The short Odyssey took 116.4 ms. The [full journey](archive/releases/1.44b.md#the-whole-road) kept Windmere ready, 28.895 ms. Check cold packing costs. |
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
