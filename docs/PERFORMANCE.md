# Performance on the Tekko One

Use [the device table](TEKKO.md#what-each-unit-ran) for provenance. These are scripted runs. Automated execution time is a poor estimate of how long somebody spends in Avarra.

## Comparable baselines

[2.0](archive/releases/2.0.md#tried-on-the-handhelds) · Two hours of Odyssey on the original with the final package. 394,522 frames, 53.3 Hz in play, no play frame over 54.5 ms. Memory from 45.5 to 72.5 MB.

[1.121](archive/releases/1.121.md#two-hours-in-one-go) · Two hours of Odyssey without a stop on the original. 394,518 frames, 53.3 Hz in play, level from start to finish. Memory from 45.9 to 73.0 MB. Compare quarters of an hour within the run.

[1.125](archive/releases/1.125.md#handhelds) · Lamp, Adventure and Midwinter on the original and second, level with 1.124, and the start of Odyssey against it. Planning a route no longer stops the picture in Hearthvale.

[1.124](archive/releases/1.124.md#handhelds) · Lamp, Adventure and Midwinter on the original and second, level with 1.119.

[1.119](archive/releases/1.119.md#handhelds) · Lamp, Adventure and Midwinter on the original and second, level with 1.109 after ten passes of new rooms, clutter and stories. No play frame reached 60 ms.

[1.109](archive/releases/1.109.md#handhelds) · Lamp, Adventure and Midwinter on the original and second, in line with 1.107. The longest waits were saves in the foreground.

[1.108](archive/releases/1.108.md#before-and-after) · The same cuts of the opening and Lamp with saves in the foreground and the background, on the original and second. [53,207 earlier saves](archive/releases/1.108.md#how-often-it-froze) show how often the card is slow. Journeys timed with `--save-times` still save in the foreground, so their saves compare with older rows and their hitches are worse than a player’s.

[1.107](archive/releases/1.107.md#before-and-after) · Matched runs of Lamp, Midwinter and Homestead against 1.106 on the original and second. From here the game and its packaged journeys run at 640 wide. Compare older rows at 480 with care.

[1.106](archive/releases/1.106.md#handhelds) · Lamp on the original and the second from the same archive, with two short visits home. Lamp’s 817 play frames ran at 47.6 Hz on both, with 125 above 30 ms.

[1.105](archive/releases/1.105.md#handhelds) · Seven trips including the whole treasure hunt. The earlier controller could ask for a save while planning a route. Count physical requests from the actual player and group them by presented frame. [What changed](archive/releases/1.105.md#the-extra-saves).

[1.104](archive/releases/1.104.md#handhelds) · The opening and Lamp share controls with 1.103. Four additional Crypt trials use paired Odyssey saves in isolated test storage. Compare their individual requests with the frames in which they land.

[1.103](archive/releases/1.103.md#handhelds) · The return after breakfast uses the two 1.102 Odyssey banks. Count its requests separately from the four packaged recordings. The first throw moves fourteen shared routes onto slightly different timings. Use matching controls for performance comparisons.

[1.102](archive/releases/1.102.md#handhelds) compares the same seven routes on both units. Separate the new commissions from Adventure, Lamp and Warmbrick when comparing releases.

[1.101](archive/releases/1.101.md#handhelds) repeats Adventure and Lamp, adds Warmbrick to both and exchanges the two ending routes between devices. Compare the common stretch to Owlhold separately.

[1.100](archive/releases/1.100.md#handhelds) follows three shared routes with a different ending journey on each device. Compare the common inputs separately from those two longer journeys.

[1.99](archive/releases/1.99.md#handhelds) repeats Warmbrick and Midwinter on both handhelds. At Ashbank and the fair the earlier pauses did not repeat. [Midwinter frame 2,406](archive/releases/1.99.md#from-ashbank-to-the-vault) took 203.22 ms in ordinary play on the original. File sync took 191.76 ms. On the second unit the same play frame took 18.29 ms. The [three extra trips](archive/releases/1.99.md#taking-the-long-way-round) start after Odyssey, outside the packaged roster. [The wait by the wagon](archive/releases/1.99.md#standing-by-the-caravan) gives a repeatable stationary view for testing frame pacing, separate from the save spikes.

[1.98](archive/releases/1.98.md#handhelds) pairs Adventure, Lamp, Warmbrick, Gone Fishing and Midwinter across both units. The longer Day Out route includes every teapot landing on the original. [100 matched desktop samples](archive/releases/1.98.md#a-second-look) separate added geometry from the cost of looking in a different direction. [Ashbank](archive/releases/1.98.md#the-pause-at-ashbank) took 180.02 ms to resume play on the original. Directory sync alone took 166.14 ms there and 168.50 ms on a separate 183.75 ms Midwinter transition.

[1.97](archive/releases/1.97.md#handhelds) adds the same sled journey on both devices, the Crypt on the original and Kingsrest on the second. The [regulator ceiling](archive/releases/1.97.md#gears-in-view) limits submitted geometry. Examine frame times separately.

[1.96](archive/releases/1.96.md#handhelds) adds the three Saltwake calls on both units, the windmill and other regional doors on the original and the full search on the second. [Four repeat runs](archive/releases/1.96.md#repeating-the-opening-walks) had similar pacing to 1.95. See the 95 matched durable requests on each unit separately from the longer, different walks.

[1.95](archive/releases/1.95.md#handhelds) repeats both short opening walks and the foundry and fishing on the second. [Six direct comparisons](archive/releases/1.95.md#repeating-the-194-runs) show similar play pacing. On the original, frame 854 recovered but activity revision 43 took 187.95 ms in a menu. [Matched model outputs](archive/releases/1.95.md#drawing-the-same-faces) and [repeated host laps](archive/releases/1.95.md#repeated-arrivals) separate drawing cost from whole-frame pacing and retention.

[1.94, three matched routes](archive/releases/1.94.md#checking-the-three-common-routes). Adventure frame 854 wrote 232 bytes at revision 20. On the original this took 218.08 ms, including 212.56 in file sync. The play frame took 225.17 ms. The same request took 11.79 ms on the second and [14.04 ms on the original in 1.93](../benchmarks/tekko/1.93-original-adventure-full-480-stages.csv.gz). A separate title transition in Treasures on the second included 165.63 ms of file sync. All writes were durable. Repeat the matched point and check surrounding requests before attributing a delay to the build or the card.

[The 1.90 comparison](archive/releases/1.90.md#two-full-journeys) covers 394,485 presentations and 3,171 durable writes on each of two Tekkos, with external memory samples. [Seven matching 1.91 journeys](archive/releases/1.91.md#comparing-the-same-journeys) and [repeated Lamp travel](archive/releases/1.90.md#two-more-lamp-runs) show shorter workloads. Measure the same actions before drawing conclusions about storage.

[1.89 on the second Tekko](archive/releases/1.89.md#handhelds). Four of 690 writes above 30 ms. Only 11 of 2,658 late play intervals included a save. [Matched repeats on the second and third](archive/releases/1.89.md#matched-card-writes) separate recurring route costs from intermittent card waits.

[1.88 on the second Tekko](archive/releases/1.88.md#handhelds). Four journeys, 60,679 frames and 512 durable saves. Of 2,079 gameplay intervals over 30 ms, 1,972 were in the Field. One 67.26 ms transition included 57.05 ms of file sync in the Drowned March. No gameplay interval crossed 60 ms.

[1.87 on the second Tekko](archive/releases/1.87.md#handhelds). Warmbrick frame 10,064 took 190.80 ms on the load table. Directory sync took 179.12 ms of the 186.69 ms write. The same revision at that point took 11.54 ms on 1.79. Compare the checkpoint across cards. Hearthvale contributed 1,157 of 1,470 late play intervals.

[1.86 on the second Tekko](archive/releases/1.86.md#handhelds). The same Briar controls gave 144 then 157 gameplay intervals above 30 ms out of 19,970 on 1.85 and 1.86. The camera and visible actors changed. Across four routes the only interval over 60 ms was a Bellbough transition. Compare map construction there separately from sync and keep Hearthvale in the timing set.

[1.85 on the second Tekko](archive/releases/1.85.md#handhelds). Recheck Foundry frame 709 across cards. A page save coincided with a 136.86 ms transition. Directory sync used 109.67 of the 126.03 ms write. Preserve the checkpoint, measure it separately from gameplay and compare with the other recorded storage tails. Briar’s two consecutive late frames and Hearthvale’s 641 intervals over 30 ms on these routes still need separate treatment.

[1.84 on the second Tekko](archive/releases/1.84.md#handhelds). Lamp on 1.77 and 1.84 had the same 817 play inputs in Hearthvale, 111 and 110 frames over 30 ms and different geometry. Across five routes 2,541 of the 2,871 late play intervals were in Hearthvale. The four stalls above 60 ms were transitions. Keep map construction separate from durable writes in the next comparison.

[1.83 on the second Tekko](archive/releases/1.83.md#handhelds). On Ride, 231 of 1,396 play intervals in Hearthvale exceeded 30 ms. A single 203 ms transition included 187 ms of file sync. See the per-write trace before comparing it to the earlier directory waits.

[1.79 on the second Tekko](archive/releases/1.79.md#handhelds). On Evening In, 418 of 1,725 Hearthvale play intervals exceeded 30 ms. None of the 300 in the Snug did. On Warm Brick, 119 of the 141 late play intervals were in Hearthvale. Peak transition 59.36 ms across the two recordings. All 344 saves finished, the slowest in 41.22 ms. These different routes still point to a busy outdoor scene. Keep the matched villager comparison and longer storage samples.

[1.78 on the second Tekko](archive/releases/1.78.md#handhelds). All 5,496 play intervals over 30 ms on the working day occurred outdoors in Hearthvale (25,183 play intervals there, 759 indoors). At most two in a row. The pail and yard averaged 52.63 presentations/s, the working day 45.45. The two routes cover different work. Profile the busy street with the same camera and population. Across the four runs no play interval reached 60 ms. The slowest durable write took 38.99 ms. Keep the older long tails in scope.

[1.77 on the second Tekko](archive/releases/1.77.md#handhelds). In the same 817 play intervals on the trip to Reed, 1.73 recorded 135 over 30 ms, 1.74 had 106 and 1.77 had 111. All three packaged inputs match byte for byte. At 48.42 presentations/s, the 1.77 run included two consecutive late frames. Keep busy Hearthvale in the performance review. A single visit per build leaves run-to-run variation open.

[1.74 over two hours](archive/releases/1.74.md#the-full-odyssey) kept full population and sound. Seven transitions and one ordinary play interval exceeded 60 ms. The long play interval included 119.49 ms in directory sync. See separate request and frame counts below.

[1.74 under matched conditions](archive/releases/1.74.md#same-input-on-the-second-tekko). Keep the poses current when somebody walks off screen. Skip invisible body geometry and filter smaller groups of remaining triangles. With the same people present, late intervals on the two Reed and Len runs went from 134 each to 110 and 104. Market Pail went from 197 to 172. [Five same-unit route repeats](archive/releases/1.74.md#repeating-a-route) separate Hearthvale from the costs still visible in the March.

[1.73 on both units](archive/releases/1.73.md#handhelds). Across the two new journeys, 1,062 of 1,078 play intervals over 30 ms were in Hearthvale. Three of those 1,078 intervals included saves. On the second unit use [Reed and Len](../benchmarks/tekko/1.73-second-lamp-full-480.csv.gz) as the next baseline, with all villagers present. Play averaged 47.15 Hz, with 135 of 817 intervals over 30 ms. [Practice](archive/releases/1.73.md#handhelds) repeated 1.72 at 54.63 Hz. The [third unit’s March](archive/releases/1.73.md#third-tekko) averaged 54.49 Hz. Keep cold approaches, changes to the crowd and the tails of individual saves visible.

[1.72 Practice](archive/releases/1.72.md#handhelds) on the second unit repeated [1.71](archive/releases/1.71.md#handhelds) with identical input, 18,809 matching frame contexts and 276 matching save triggers. Play averaged 54.61 Hz against 54.65. P99 rose from 20.09 to 27.63 ms. The longest save took 48.89 ms including 43.49 in file sync. On the two shorter cart trips 492 of 494 late play intervals (>30 ms) were in Hearthvale. Keep the populated approaches and the longer sync tails in the 1.74 review.

[1.70.5 in the rain](archive/releases/1.70.5.md#handhelds). On the second Tekko the same Button Ferry recording as 1.70 averaged 50.47 Hz in play against 50.50. All 10,221 frame contexts and 100 save triggers matched. The separate wildlife trip has [one slow file sync](../benchmarks/tekko/1.70.5-second-neighbors-full-480-stages.csv.gz) and [two slow arrivals](../benchmarks/tekko/1.70.5-second-neighbors-full-480.csv.gz). Keep them separate in the long circuit.

[1.69 · Overnight in Hearthvale](archive/releases/1.69.md#handhelds). On the second Tekko, frames 18,448–26,313 inclusive on [livingday](../benchmarks/tekko/1.69-second-livingday-full-480.csv.gz) have no stick or button input. Of 7,866 play intervals, 2,626 exceeded 30 ms. Median simulation, draw and swap times were 1.18, 13.83 and 5.42 ms with no measured streaming. Compare the same street, camera, hour, villagers and light before attributing the missed frames to a particular draw. Keep the earlier experiments below.

[1.65 Pail](archive/releases/1.65.md#handhelds) on the same second unit as [1.64](archive/releases/1.64.md#handhelds). Compare the first 1,563 presentations (3,126 input ticks through Talla). All 15 marks, area, play phase, page, clock, rain and static triangle counts agreed. Actor counts differed on 69 presentations and moving triangles on 493. In Hearthvale 154 → 152 of 790 play intervals reached 30 ms (46.10 → 46.25 presentations/s), in Windmere 13 → 11 of 720. Treat this as a repeat of the problem. Each build had one run. The longer 1.65 tail includes the visit and 51 late intervals in 213 Hearthvale play frames. Comparing whole runs would hide that change in workload.

[1.64 delivery](archive/releases/1.64.md#handhelds) on the second unit. Pail had 170 of 908 play intervals at or above 30 ms in Hearthvale and 13 of 720 in Windmere. None were consecutive. The camera, scenery and company change between the two parts. For work on the market, compare the same stall, hour, cargo and view.

[1.63 controlled draws on the second unit](archive/releases/1.63.md#second-tekko-field-comparisons) put the cost of villagers ahead of wildlife and party on Reed’s route. At full detail 136/817 intervals reached 30 ms. With only villager drawing suppressed for diagnosis it was 27/817. In late Hearthvale, skipping party drawing still left 433/3,949. Keep these routes separate for comparison. The restored March window had seven isolated late frames in 714. Check again over the full journey.

[1.62 complete Odyssey](archive/releases/1.62.md#full-journey) on the second unit took 118.01 minutes. The table counts frames with save work. Four carried two requests. All 2,954 completed durably. Of 16,465 late play frames, 15,585 came from Hearthvale. Use the separate [short journeys](archive/releases/1.62.md#handhelds) for Reed, navigation and Osier.

[1.61 on the second unit](archive/releases/1.61.md#handhelds) covers Reed, both sleds, the paper courier and the last 2,746 frames of Odyssey with the armor. All 318 measured saves were durable. Keep the short segment separate from full journeys.

[1.60 on the second unit](archive/releases/1.60.md#handhelds) covers both palace routes and the full Reed trip. Only the last 2,937 frames of Odyssey ran on the handheld. The crews used the full Warmbrick recording. All 271 saves completed. One file sync took 58.81 ms in Cinder Cut.

[The 1.59 comparisons](archive/releases/1.59.md#handhelds) replay the same inputs on the original before and after. The third handheld and the [return of the second](archive/releases/1.59.md#installed-on-the-second) provide separate evidence. In these runs a dash marks fewer than 20 saves. The table’s final column counts saves. Use the frame traces for late presentations.

The two 1.33 rows and their [1.34 comparisons](archive/releases/1.34.md#matched-full-peak-runs) use the same standalone peak route at 480 wide with sound and a fresh card traveler. Of 43,757 intervals, 31,600 are marked play. The other routes provide context only.

| Build, unit and trace | Play/s | Play p50 / p95 / p99 / max, ms | Peak KiB | Save frames | Save p50 / p95 / max, ms | Over 60 / over 100 |
|---|---:|---|---:|---:|---|---|
| [1.90 original, complete Odyssey](../benchmarks/tekko/1.90-original-odyssey-full-480.csv.gz) | 52.1 | 18.14 / 35.48 / 36.39 / 55.92 | 71,028 | [3,167](../benchmarks/tekko/1.90-original-odyssey-full-480-stages.csv.gz) | 13.04 / 17.29 / 47.77 | 0 / 0 |
| [1.90 second, complete Odyssey](../benchmarks/tekko/1.90-second-odyssey-full-480.csv.gz) | 52.1 | 18.14 / 35.45 / 36.39 / 54.42 | 66,140 | [3,167](../benchmarks/tekko/1.90-second-odyssey-full-480-stages.csv.gz) | 12.61 / 15.10 / 45.40 | 0 / 0 |
| [1.74 second, complete Odyssey](../benchmarks/tekko/1.74-second-odyssey-full-480.csv.gz) | 52.2 | 18.14 / 35.40 / 36.39 / 145.58 | 64,216 | [3,097](../benchmarks/tekko/1.74-second-odyssey-full-480-stages.csv.gz) | 12.56 / 15.08 / 128.97 | 1 / 1 |
| [1.62 second, complete Odyssey](../benchmarks/tekko/1.62-second-odyssey-full-480.csv.gz) | 52.4 | 18.14 / 32.60 / 36.39 / 50.42 | 64,496 | [2,950](../benchmarks/tekko/1.62-second-odyssey-full-480-stages.csv.gz) | 12.51 / 14.73 / 40.53 | 0 / 0 |
| [1.58 original, Reed and Len](../benchmarks/tekko/1.58-original-lamp-full-480.csv.gz) | 45.8 | 18.18 / 36.32 / 37.02 / 37.81 | 46,176 | [16](../benchmarks/tekko/1.58-original-lamp-full-480-stages.csv.gz) | 12.06 / — / 13.97 | 0 / 0 |
| [1.58 original, Ashbank to the high walk](../benchmarks/tekko/1.58-original-warmbrick-full-480.csv.gz) | 54.5 | 18.14 / 18.32 / 35.10 / 37.72 | 50,320 | [176](../benchmarks/tekko/1.58-original-warmbrick-full-480-stages.csv.gz) | 11.56 / 15.15 / 41.05 | 0 / 0 |
| [1.61 second, Reed and Len](../benchmarks/tekko/1.61-second-lamp-full-480.csv.gz) | 46.7 | 18.17 / 36.30 / 36.49 / 37.37 | 46,020 | [16](../benchmarks/tekko/1.61-second-lamp-full-480-stages.csv.gz) | 12.24 / — / 14.14 | 0 / 0 |
| [1.61 second, the White Road and paper courier](../benchmarks/tekko/1.61-second-warmbrick-full-480.csv.gz) | 54.6 | 18.14 / 18.28 / 24.40 / 37.39 | 50,308 | [276](../benchmarks/tekko/1.61-second-warmbrick-full-480-stages.csv.gz) | 11.56 / 14.02 / 38.36 | 0 / 0 |
| [1.61 second, the armor and the watch](../benchmarks/tekko/1.61-second-odyssey-watch-480.csv.gz) | 52.7 | 18.14 / 19.46 / 36.36 / 37.45 | 48,996 | [26](../benchmarks/tekko/1.61-second-odyssey-watch-480-stages.csv.gz) | 12.86 / 15.51 / 15.65 | 0 / 0 |
| [1.60 second, Reed and Len](../benchmarks/tekko/1.60-second-lamp-full-480.csv.gz) | 46.6 | 18.17 / 36.31 / 37.04 / 39.73 | 45,696 | [16](../benchmarks/tekko/1.60-second-lamp-full-480-stages.csv.gz) | 12.06 / — / 14.86 | 0 / 0 |
| [1.60 second, the crews and the brick cart](../benchmarks/tekko/1.60-second-warmbrick-full-480.csv.gz) | 54.6 | 18.14 / 18.29 / 26.87 / 37.36 | 50,200 | [218](../benchmarks/tekko/1.60-second-warmbrick-full-480-stages.csv.gz) | 11.54 / 13.25 / 64.06 | 1 / 0 |
| [1.60 second, the armor and the watch](../benchmarks/tekko/1.60-second-odyssey-palace-480.csv.gz) | 54.5 | 18.14 / 18.34 / 33.15 / 37.03 | 46,956 | [37](../benchmarks/tekko/1.60-second-odyssey-palace-480-stages.csv.gz) | 12.75 / 16.60 / 39.43 | 0 / 0 |
| [1.59 original, Reed and Len](../benchmarks/tekko/1.59-original-lamp-full-480.csv.gz) | 45.2 | 18.19 / 36.30 / 36.92 / 37.36 | 46,776 | [16](../benchmarks/tekko/1.59-original-lamp-full-480-stages.csv.gz) | 12.48 / — / 14.47 | 0 / 0 |
| [1.59 original, Ashbank to the high walk](../benchmarks/tekko/1.59-original-warmbrick-full-480.csv.gz) | 54.6 | 18.14 / 18.29 / 35.14 / 37.44 | 50,700 | [176](../benchmarks/tekko/1.59-original-warmbrick-full-480-stages.csv.gz) | 11.92 / 16.52 / 38.01 | 0 / 0 |
| [1.59 third, Reed and Len](../benchmarks/tekko/1.59-third-lamp-full-480.csv.gz) | 45.3 | 18.18 / 36.32 / 36.53 / 59.45 | 46,600 | [16](../benchmarks/tekko/1.59-third-lamp-full-480-stages.csv.gz) | 12.23 / — / 43.51 | 0 / 0 |
| [1.59 third, Smith and training bout](../benchmarks/tekko/1.59-third-foundry-full-480.csv.gz) | 46.5 | 18.16 / 36.35 / 37.09 / 38.20 | 46,732 | [21](../benchmarks/tekko/1.59-third-foundry-full-480-stages.csv.gz) | 11.91 / 14.62 / 22.86 | 0 / 0 |
| [1.59 second, Reed and Len](../benchmarks/tekko/1.59-second-lamp-full-480.csv.gz) | 45.6 | 18.18 / 36.32 / 37.02 / 39.48 | 46,212 | [16](../benchmarks/tekko/1.59-second-lamp-full-480-stages.csv.gz) | 12.26 / — / 14.81 | 0 / 0 |
| [1.59 second, Ashbank to the high walk](../benchmarks/tekko/1.59-second-warmbrick-full-480.csv.gz) | 54.5 | 18.14 / 18.31 / 35.28 / 37.55 | 50,480 | [176](../benchmarks/tekko/1.59-second-warmbrick-full-480-stages.csv.gz) | 11.51 / 13.28 / 37.83 | 0 / 0 |
| [1.56 original, Odyssey by the rose](../benchmarks/tekko/1.56-original-odyssey-abbey-480.csv.gz) | 54.1 | 18.14 / 18.91 / 35.47 / 37.10 | 46,864 | [36](../benchmarks/tekko/1.56-original-odyssey-abbey-480-stages.csv.gz) | 13.90 / 28.96 / 30.30 | 0 / 0 |
| [1.58 second, The Audience](../benchmarks/tekko/1.58-second-warmbrick-full-480.csv.gz) | 54.6 | 18.14 / 18.30 / 35.21 / 37.44 | 50,120 | [176](../benchmarks/tekko/1.58-second-warmbrick-full-480-stages.csv.gz) | 11.49 / 13.86 / 35.11 | 0 / 0 |
| [1.58 second, Odyssey on the high walk](../benchmarks/tekko/1.58-second-odyssey-relay-480.csv.gz) | 54.3 | 18.14 / 18.93 / 35.18 / 37.28 | 46,736 | [32](../benchmarks/tekko/1.58-second-odyssey-relay-480-stages.csv.gz) | 12.62 / 15.99 / 16.91 | 0 / 0 |
| [1.58 second, Reed and Len](../benchmarks/tekko/1.58-second-lamp-full-480.csv.gz) | 46.1 | 18.18 / 36.30 / 36.59 / 37.39 | 46,096 | [16](../benchmarks/tekko/1.58-second-lamp-full-480-stages.csv.gz) | 12.29 / 14.35 / 14.35 | 0 / 0 |
| [1.58 second, Andarna at the flag](../benchmarks/tekko/1.58-second-glasscoast-flag-480.csv.gz) | 54.8 | 18.13 / 18.37 / 19.22 / 33.14 | 44,932 | [3](../benchmarks/tekko/1.58-second-glasscoast-flag-480-stages.csv.gz) | 12.40 / 13.43 / 13.43 | 0 / 0 |
| [1.57 third, Odyssey by the triphammer](../benchmarks/tekko/1.57-third-odyssey-ram-480.csv.gz) | 54.3 | 18.14 / 18.89 / 34.61 / 37.35 | 47,064 | [72](../benchmarks/tekko/1.57-third-odyssey-ram-480-stages.csv.gz) | 12.62 / 15.24 / 38.87 | 0 / 0 |
| [1.57 second, Works and the night shift](../benchmarks/tekko/1.57-second-warmbrick-full-480.csv.gz) | 54.5 | 18.14 / 18.32 / 34.83 / 37.34 | 50,396 | [151](../benchmarks/tekko/1.57-second-warmbrick-full-480-stages.csv.gz) | 11.60 / 14.41 / 37.40 | 0 / 0 |
| [1.57 second, Odyssey by the triphammer](../benchmarks/tekko/1.57-second-odyssey-ram-480.csv.gz) | 54.3 | 18.14 / 18.86 / 35.05 / 37.21 | 46,944 | [72](../benchmarks/tekko/1.57-second-odyssey-ram-480-stages.csv.gz) | 12.83 / 16.78 / 26.49 | 0 / 0 |
| [1.56 second, Kiln Yard and the choir](../benchmarks/tekko/1.56-second-warmbrick-full-480.csv.gz) | 54.5 | 18.14 / 18.35 / 35.48 / 46.55 | 49,956 | [116](../benchmarks/tekko/1.56-second-warmbrick-full-480-stages.csv.gz) | 11.50 / 13.99 / 33.16 | 0 / 0 |
| [1.56 second, Odyssey by the rose](../benchmarks/tekko/1.56-second-odyssey-abbey-480.csv.gz) | 54.2 | 18.14 / 18.94 / 35.59 / 37.27 | 46,356 | [36](../benchmarks/tekko/1.56-second-odyssey-abbey-480-stages.csv.gz) | 12.69 / 15.82 / 20.91 | 0 / 0 |
| [1.55 second, Grey Mile by the kettle](../benchmarks/tekko/1.55-second-warmbrick-full-480.csv.gz) | 54.5 | 18.14 / 18.37 / 35.76 / 37.22 | 49,436 | [78](../benchmarks/tekko/1.55-second-warmbrick-full-480-stages.csv.gz) | 11.53 / 13.68 / 37.99 | 0 / 0 |
| [1.55 second, Odyssey to the post](../benchmarks/tekko/1.55-second-odyssey-ridge-480.csv.gz) | 54.6 | 18.14 / 18.29 / 29.63 / 37.32 | 46,416 | [27](../benchmarks/tekko/1.55-second-odyssey-ridge-480-stages.csv.gz) | 12.65 / 16.11 / 16.30 | 0 / 0 |
| [1.54 second, Ashbank under cover](../benchmarks/tekko/1.54-second-warmbrick-full-480.csv.gz) | 54.2 | 18.14 / 18.90 / 36.15 / 37.97 | 49,784 | [42](../benchmarks/tekko/1.54-second-warmbrick-full-480-stages.csv.gz) | 11.61 / 12.71 / 13.18 | 0 / 0 |
| [1.54 second, Odyssey over the ridge](../benchmarks/tekko/1.54-second-odyssey-ridge-480.csv.gz) | 54.3 | 18.14 / 18.90 / 36.23 / 45.34 | 46,260 | [27](../benchmarks/tekko/1.54-second-odyssey-ridge-480-stages.csv.gz) | 12.67 / 18.59 / 41.03 | 0 / 0 |
| [1.53 second, pearleaf, take a tray](../benchmarks/tekko/1.53-second-pearleaf-green-480.csv.gz) | 54.2 | 18.14 / 18.93 / 36.17 / 37.08 | 46,624 | [25](../benchmarks/tekko/1.53-second-pearleaf-green-480-stages.csv.gz) | 12.14 / 13.40 / 28.82 | 0 / 0 |
| [1.53 second, Odyssey, an extra chair](../benchmarks/tekko/1.53-second-odyssey-green-480.csv.gz) | 48.6 | 18.15 / 36.34 / 36.50 / 38.19 | 46,756 | [29](../benchmarks/tekko/1.53-second-odyssey-green-480-stages.csv.gz) | 12.69 / 15.00 / 16.62 | 0 / 0 |
| [1.52 second, complete Odyssey](../benchmarks/tekko/1.52-second-odyssey-full-480.csv.gz) | 52.0 | 18.14 / 35.44 / 36.39 / 45.92 | 64,376 | [2,704](../benchmarks/tekko/1.52-second-odyssey-full-480-stages.csv.gz) | 12.42 / 14.56 / 197.79 | 1 / 1 |
| [1.51 second, glass coast, from the gap](../benchmarks/tekko/1.51-second-glasscoast-fromgap-480.csv.gz) | 55.1 | 18.14 / 18.29 / 19.07 / 32.23 | 46,072 | [75](../benchmarks/tekko/1.51-second-glasscoast-fromgap-480-stages.csv.gz) | 11.81 / 13.67 / 25.50 | 0 / 0 |
| [1.51 second, buttonline, corrected build](../benchmarks/tekko/1.51-second-buttonline-fromloftfinal-480.csv.gz) | 54.7 | 18.14 / 18.31 / 19.32 / 37.01 | 47,148 | [39](../benchmarks/tekko/1.51-second-buttonline-fromloftfinal-480-stages.csv.gz) | 11.73 / 13.00 / 36.62 | 0 / 0 |
| [1.51 second, buttonline, at the loft (first candidate)](../benchmarks/tekko/1.51-second-buttonline-fromloft-480.csv.gz) | 54.6 | 18.14 / 18.33 / 22.73 / 36.97 | 46,264 | [39](../benchmarks/tekko/1.51-second-buttonline-fromloft-480-stages.csv.gz) | 11.70 / 14.05 / 26.81 | 0 / 0 |
| [1.51 second, odyssey, at the loft (first candidate)](../benchmarks/tekko/1.51-second-odyssey-fromloft-480.csv.gz) | 52.8 | 18.14 / 19.20 / 36.36 / 37.32 | 47,304 | [46](../benchmarks/tekko/1.51-second-odyssey-fromloft-480-stages.csv.gz) | 12.51 / 14.15 / 38.91 | 0 / 0 |
| [1.50 second, farstep](../benchmarks/tekko/1.50-second-farstep-480.csv.gz) | 55.1 | 18.14 / 18.26 / 19.04 / 37.25 | 49,628 | [199](../benchmarks/tekko/1.50-second-farstep-480-stages.csv.gz) | 11.62 / 13.14 / 37.63 | 0 / 0 |
| [1.50 second, odyssey, at the camp](../benchmarks/tekko/1.50-second-odyssey-fromcamp-480.csv.gz) | 55.1 | 18.14 / 18.26 / 19.01 / 25.75 | 47,080 | [35](../benchmarks/tekko/1.50-second-odyssey-fromcamp-480-stages.csv.gz) | 12.87 / 15.99 / 42.84 | 0 / 0 |
| [1.49 second, trestle](../benchmarks/tekko/1.49-second-trestle-480.csv.gz) | 55.1 | 18.14 / 18.27 / 19.07 / 42.89 | 49,424 | [173](../benchmarks/tekko/1.49-second-trestle-480-stages.csv.gz) | 11.59 / 13.39 / 39.84 | 0 / 0 |
| [1.49 second, odyssey, mooring](../benchmarks/tekko/1.49-second-odyssey-mooring-480.csv.gz) | 55.1 | 18.14 / 18.25 / 18.99 / 20.21 | 46,852 | [45](../benchmarks/tekko/1.49-second-odyssey-mooring-480-stages.csv.gz) | 12.48 / 14.40 / 45.53 | 0 / 0 |
| [1.48 second, sundrift](../benchmarks/tekko/1.48-second-sundrift-480.csv.gz) | 55.1 | 18.14 / 18.28 / 19.11 / 37.30 | 49,252 | [133](../benchmarks/tekko/1.48-second-sundrift-480-stages.csv.gz) | 11.58 / 13.91 / 27.52 | 0 / 0 |
| [1.48 second, odyssey, garden](../benchmarks/tekko/1.48-second-odyssey-garden-480.csv.gz) | 55.1 | 18.14 / 18.25 / 19.01 / 19.78 | 46,448 | [43](../benchmarks/tekko/1.48-second-odyssey-garden-480-stages.csv.gz) | 12.64 / 13.81 / 14.49 | 0 / 0 |
| [1.47 second, tallrain](../benchmarks/tekko/1.47-second-tallrain-480.csv.gz) | 55.1 | 18.14 / 18.28 / 19.12 / 37.62 | 49,564 | [123](../benchmarks/tekko/1.47-second-tallrain-480-stages.csv.gz) | 11.68 / 13.69 / 34.30 | 0 / 0 |
| [1.47 second, odyssey, ferry](../benchmarks/tekko/1.47-second-odyssey-ferry-480.csv.gz) | 55.1 | 18.14 / 18.25 / 19.01 / 20.05 | 46,852 | [55](../benchmarks/tekko/1.47-second-odyssey-ferry-480-stages.csv.gz) | 12.61 / 15.19 / 36.93 | 0 / 0 |
| [1.46 original, long table](../benchmarks/tekko/1.46-original-longtable-480.csv.gz) | 55.0 | 18.14 / 18.30 / 19.20 / 37.30 | 48,976 | [81](../benchmarks/tekko/1.46-original-longtable-480-stages.csv.gz) | 11.97 / 15.47 / 34.86 | 0 / 0 |
| [1.46 original, odyssey, pantry](../benchmarks/tekko/1.46-original-odyssey-pantry-480.csv.gz) | 55.0 | 18.14 / 18.29 / 19.10 / 37.28 | 47,312 | [49](../benchmarks/tekko/1.46-original-odyssey-pantry-480-stages.csv.gz) | 12.99 / 15.02 / 28.86 | 0 / 0 |
| [1.46 second, long table](../benchmarks/tekko/1.46-second-longtable-480.csv.gz) | 55.0 | 18.14 / 18.29 / 19.18 / 44.30 | 48,956 | [81](../benchmarks/tekko/1.46-second-longtable-480-stages.csv.gz) | 11.74 / 13.14 / 37.03 | 0 / 0 |
| [1.46 second, odyssey, pantry](../benchmarks/tekko/1.46-second-odyssey-pantry-480.csv.gz) | 55.0 | 18.14 / 18.29 / 19.10 / 37.30 | 47,456 | [49](../benchmarks/tekko/1.46-second-odyssey-pantry-480-stages.csv.gz) | 12.66 / 14.14 / 14.60 | 0 / 0 |
| [1.45 original, thursday, all three towns](../benchmarks/tekko/1.45-original-thursday-480.csv.gz) | 54.4 | 18.14 / 18.67 / 36.05 / 38.38 | 52,928 | [86](../benchmarks/tekko/1.45-original-thursday-480-stages.csv.gz) | 12.14 / 14.84 / 66.31 | 1 / 0 |
| [1.45 original, odyssey, the music box](../benchmarks/tekko/1.45-original-odyssey-toybox-480.csv.gz) | 47.7 | 18.15 / 36.36 / 36.98 / 52.88 | 46,628 | [15](../benchmarks/tekko/1.45-original-odyssey-toybox-480-stages.csv.gz) | 14.22 / 39.51 / 39.51 | 0 / 0 |
| [1.44b original, complete Odyssey](../benchmarks/tekko/1.44b-original-odyssey-full-480.csv.gz) | 51.5 | 18.14 / 36.12 / 36.41 / 54.75 | 63,840 | [2,374](../benchmarks/tekko/1.44b-original-odyssey-full-480-stages.csv.gz) | 12.77 / 16.82 / 205.98 | 1 / 1 |
| [1.44b original, hammer, west yard](../benchmarks/tekko/1.44b-original-hammer-480.csv.gz) | 54.0 | 18.14 / 18.95 / 36.18 / 37.14 | 49,484 | [31](../benchmarks/tekko/1.44b-original-hammer-480-stages.csv.gz) | 12.98 / 18.82 / 38.58 | 0 / 0 |
| [1.44b original, footlights, bellbough](../benchmarks/tekko/1.44b-original-footlights-480.csv.gz) | 54.8 | 18.14 / 18.30 / 19.18 / 37.06 | 48,616 | [34](../benchmarks/tekko/1.44b-original-footlights-480-stages.csv.gz) | 11.86 / 17.14 / 28.98 | 0 / 0 |
| [1.44b original, millrace, last crossing](../benchmarks/tekko/1.44b-original-millrace-480.csv.gz) | 54.6 | 18.14 / 18.32 / 22.23 / 37.58 | 49,840 | [67](../benchmarks/tekko/1.44b-original-millrace-480-stages.csv.gz) | 12.04 / 14.30 / 61.65 | 1 / 0 |
| [1.44b original, odyssey, last crossing](../benchmarks/tekko/1.44b-original-odyssey-480.csv.gz) | 53.2 | 18.14 / 19.09 / 36.35 / 51.23 | 50,932 | [162](../benchmarks/tekko/1.44b-original-odyssey-480-stages.csv.gz) | 12.71 / 16.10 / 35.68 | 0 / 0 |
| [1.44a original, hammer, west yard](../benchmarks/tekko/1.44a-original-hammer-480.csv.gz) | 53.8 | 18.14 / 19.00 / 36.22 / 37.12 | 50,480 | [31](../benchmarks/tekko/1.44a-original-hammer-480-stages.csv.gz) | 12.75 / 15.48 / 16.40 | 0 / 0 |
| [1.44a original, footlights, bellbough](../benchmarks/tekko/1.44a-original-footlights-480.csv.gz) | 54.8 | 18.14 / 18.28 / 19.19 / 37.12 | 49,200 | [34](../benchmarks/tekko/1.44a-original-footlights-480-stages.csv.gz) | 11.88 / 14.80 / 38.71 | 0 / 0 |
| [1.44a original, millrace, last crossing](../benchmarks/tekko/1.44a-original-millrace-480.csv.gz) | 54.6 | 18.14 / 18.33 / 29.58 / 37.38 | 49,840 | [67](../benchmarks/tekko/1.44a-original-millrace-480-stages.csv.gz) | 12.18 / 18.76 / 38.46 | 0 / 0 |
| [1.44a original, odyssey, last crossing](../benchmarks/tekko/1.44a-original-odyssey-480.csv.gz) | 53.2 | 18.14 / 19.08 / 36.35 / 46.02 | 51,320 | [162](../benchmarks/tekko/1.44a-original-odyssey-480-stages.csv.gz) | 13.01 / 16.49 / 39.61 | 0 / 0 |
| [1.44 original, millrace, first candidate](../benchmarks/tekko/1.44-original-millrace-first-480.csv.gz) | 54.2 | 18.14 / 18.89 / 36.19 / 37.42 | 53,816 | [276](../benchmarks/tekko/1.44-original-millrace-first-480-stages.csv.gz) | 12.13 / 17.34 / 41.07 | 0 / 0 |
| [1.44 original, odyssey, first candidate](../benchmarks/tekko/1.44-original-odyssey-first-480.csv.gz) | 53.4 | 18.14 / 19.05 / 36.34 / 37.60 | 50,732 | [141](../benchmarks/tekko/1.44-original-odyssey-first-480-stages.csv.gz) | 12.91 / 18.21 / 40.83 | 0 / 0 |
| [1.44 original, millrace, correction](../benchmarks/tekko/1.44-original-millrace-480.csv.gz) | 54.6 | 18.14 / 18.36 / 28.55 / 37.23 | 49,764 | [67](../benchmarks/tekko/1.44-original-millrace-480-stages.csv.gz) | 12.33 / 16.53 / 27.21 | 0 / 0 |
| [1.44 original, odyssey, correction](../benchmarks/tekko/1.44-original-odyssey-480.csv.gz) | 53.4 | 18.14 / 19.06 / 36.34 / 37.44 | 50,624 | [141](../benchmarks/tekko/1.44-original-odyssey-480-stages.csv.gz) | 13.02 / 16.30 / 31.20 | 0 / 0 |
| [1.43b original, whatnow map probe](../benchmarks/tekko/1.43b-original-map-probe-480.csv.gz) | 47.4 | 18.15 / 36.35 / 36.64 / 38.04 | 46,040 | [52](../benchmarks/tekko/1.43b-original-map-probe-480-stages.csv.gz) | 12.72 / 16.10 / 43.35 | 0 / 0 |
| [1.43b original, end of footlights](../benchmarks/tekko/1.43b-original-footlights-480.csv.gz) | 54.8 | 18.14 / 18.30 / 19.19 / 46.46 | 48,872 | [34](../benchmarks/tekko/1.43b-original-footlights-480-stages.csv.gz) | 11.83 / 19.41 / 48.07 | 0 / 0 |
| [1.43b original, immediate](../benchmarks/tekko/1.43b-original-bell0-480.csv.gz) | 54.2 | 18.14 / 18.95 / 36.11 / 37.17 | 48,284 | [42](../benchmarks/tekko/1.43b-original-bell0-480-stages.csv.gz) | 12.42 / 17.97 / 27.16 | 0 / 0 |
| [1.43b original, read for 15](../benchmarks/tekko/1.43b-original-bell15-480.csv.gz) | 54.3 | 18.14 / 18.88 / 35.79 / 36.63 | 48,208 | [42](../benchmarks/tekko/1.43b-original-bell15-480-stages.csv.gz) | 11.95 / 17.66 / 34.54 | 0 / 0 |
| [1.43b original, read for 30](../benchmarks/tekko/1.43b-original-bell30-480.csv.gz) | 54.3 | 18.14 / 18.96 / 35.37 / 36.37 | 48,168 | [42](../benchmarks/tekko/1.43b-original-bell30-480-stages.csv.gz) | 12.10 / 16.17 / 41.83 | 0 / 0 |
| [1.43b original, read for 60](../benchmarks/tekko/1.43b-original-bell60-480.csv.gz) | 54.4 | 18.14 / 18.69 / 35.84 / 37.11 | 48,196 | [42](../benchmarks/tekko/1.43b-original-bell60-480-stages.csv.gz) | 12.26 / 15.76 / 34.25 | 0 / 0 |
| [1.43b original, change course](../benchmarks/tekko/1.43b-original-bellchange-480.csv.gz) | 54.3 | 18.14 / 18.68 / 36.15 / 37.04 | 48,928 | [42](../benchmarks/tekko/1.43b-original-bellchange-480-stages.csv.gz) | 12.13 / 16.62 / 24.27 | 0 / 0 |
| [1.43b original, whatnow](../benchmarks/tekko/1.43b-original-whatnow-480.csv.gz) | 47.4 | 18.15 / 36.33 / 36.50 / 37.79 | 45,896 | [52](../benchmarks/tekko/1.43b-original-whatnow-480-stages.csv.gz) | 11.95 / 17.72 / 34.66 | 0 / 0 |
| [1.43a third, notices](../benchmarks/tekko/1.43a-third-notices-480.csv.gz) | 53.6 | 18.14 / 19.02 / 36.31 / 37.25 | 45,792 | [15](../benchmarks/tekko/1.43a-third-notices-480-stages.csv.gz) | 11.97 / 13.73 / 13.73 | 0 / 0 |
| [1.43a third, whatnow](../benchmarks/tekko/1.43a-third-whatnow-480.csv.gz) | 47.6 | 18.15 / 36.37 / 36.65 / 40.15 | 45,608 | [52](../benchmarks/tekko/1.43a-third-whatnow-480-stages.csv.gz) | 11.55 / 13.10 / 25.74 | 0 / 0 |
| [1.43a third, end of odyssey](../benchmarks/tekko/1.43a-third-odyssey-480.csv.gz) | 53.1 | 18.14 / 19.11 / 36.35 / 55.44 | 46,412 | [74](../benchmarks/tekko/1.43a-third-odyssey-480-stages.csv.gz) | 12.33 / 13.77 / 43.85 | 0 / 0 |
| [1.43 third, end of footlights](../benchmarks/tekko/1.43-third-footlights-480.csv.gz) | 54.7 | 18.14 / 18.36 / 20.80 / 39.09 | 48,464 | [34](../benchmarks/tekko/1.43-third-footlights-480-stages.csv.gz) | 11.68 / 13.16 / 14.22 | 0 / 0 |
| [1.43 third, end of odyssey](../benchmarks/tekko/1.43-third-odyssey-480.csv.gz) | 53.0 | 18.14 / 19.14 / 36.36 / 37.39 | 46,508 | [74](../benchmarks/tekko/1.43-third-odyssey-480-stages.csv.gz) | 12.20 / 13.71 / 41.02 | 0 / 0 |
| [1.42 original, end of footlights](../benchmarks/tekko/1.42-original-footlights-480.csv.gz) | 54.9 | 18.14 / 18.30 / 19.18 / 36.93 | 49,228 | [34](../benchmarks/tekko/1.42-original-footlights-480-stages.csv.gz) | 11.62 / 14.94 / 14.99 | 0 / 0 |
| [1.42 third, end of footlights](../benchmarks/tekko/1.42-third-footlights-480.csv.gz) | 54.7 | 18.14 / 18.36 / 19.51 / 36.46 | 48,568 | [34](../benchmarks/tekko/1.42-third-footlights-480-stages.csv.gz) | 11.57 / 13.48 / 36.80 | 0 / 0 |
| [1.42 third, end of odyssey](../benchmarks/tekko/1.42-third-odyssey-480.csv.gz) | 53.0 | 18.14 / 19.14 / 36.35 / 41.36 | 46,560 | [74](../benchmarks/tekko/1.42-third-odyssey-480-stages.csv.gz) | 12.14 / 13.55 / 38.12 | 0 / 0 |
| [1.41 third, full thirdcup a](../benchmarks/tekko/1.41-third-thirdcup-a-480.csv.gz) | 55.0 | 18.14 / 18.33 / 19.37 / 36.43 | 48,872 | [86](../benchmarks/tekko/1.41-third-thirdcup-a-480-stages.csv.gz) | 11.62 / 13.13 / 26.53 | 0 / 0 |
| [1.41 third, end of odyssey a](../benchmarks/tekko/1.41-third-odyssey-a-480.csv.gz) | 54.8 | 18.14 / 18.32 / 19.21 / 37.30 | 46,652 | [62](../benchmarks/tekko/1.41-third-odyssey-a-480-stages.csv.gz) | 12.71 / 14.21 / 35.42 | 0 / 0 |
| [1.41 third, end of thirdcup b](../benchmarks/tekko/1.41-third-thirdcup-480.csv.gz) | 55.0 | 18.14 / 18.30 / 19.10 / 37.16 | 48,320 | [53](../benchmarks/tekko/1.41-third-thirdcup-480-stages.csv.gz) | 11.69 / 14.53 / 37.30 | 0 / 0 |
| [1.41 third, the bookcase d](../benchmarks/tekko/1.41-third-eveningin-d-480.csv.gz) | 54.9 | 18.14 / 18.31 / 19.43 / 35.67 | 46,112 | [16](../benchmarks/tekko/1.41-third-eveningin-d-480-stages.csv.gz) | 11.56 / 13.20 / 13.20 | 0 / 0 |
| [1.41 original, end of thirdcup d](../benchmarks/tekko/1.41-original-thirdcup-d-480.csv.gz) | 55.0 | 18.14 / 18.29 / 19.11 / 36.50 | 48,856 | [53](../benchmarks/tekko/1.41-original-thirdcup-d-480-stages.csv.gz) | 12.62 / 18.17 / 37.78 | 0 / 0 |
| [1.41 third, end of thirdcup d](../benchmarks/tekko/1.41-third-thirdcup-d-480.csv.gz) | 55.0 | 18.14 / 18.28 / 19.12 / 36.20 | 48,332 | [53](../benchmarks/tekko/1.41-third-thirdcup-d-480-stages.csv.gz) | 11.66 / 13.06 / 39.11 | 0 / 0 |
| [1.40 third, end of midwinter b](../benchmarks/tekko/1.40-third-midwinter-480.csv.gz) | 54.6 | 18.14 / 18.41 / 28.23 / 42.85 | 45,596 | [95](../benchmarks/tekko/1.40-third-midwinter-480-stages.csv.gz) | 11.56 / 12.62 / 40.88 | 0 / 0 |
| [1.40 third, full pockets](../benchmarks/tekko/1.40-third-pockets-480.csv.gz) | 51.8 | 18.14 / 36.15 / 36.42 / 40.26 | 46,024 | [118](../benchmarks/tekko/1.40-third-pockets-480-stages.csv.gz) | 11.51 / 13.33 / 38.60 | 0 / 0 |
| [1.40 third, end of odyssey](../benchmarks/tekko/1.40-third-odyssey-480.csv.gz) | 53.8 | 18.14 / 18.96 / 36.35 / 37.41 | 47,556 | [36](../benchmarks/tekko/1.40-third-odyssey-480-stages.csv.gz) | 12.35 / 14.06 / 38.67 | 0 / 0 |
| [1.39 third, end of yard, final](../benchmarks/tekko/1.39-third-yard-final-480.csv.gz) | 55.1 | 18.14 / 18.24 / 19.01 / 19.56 | 48,908 | [20](../benchmarks/tekko/1.39-third-yard-final-480-stages.csv.gz) | 11.44 / 13.26 / 13.26 | 0 / 0 |
| [1.39 third, end of odyssey, final](../benchmarks/tekko/1.39-third-odyssey-final-480.csv.gz) | 54.7 | 18.14 / 18.84 / 24.08 / 36.47 | 48,828 | [24](../benchmarks/tekko/1.39-third-odyssey-final-480-stages.csv.gz) | 12.43 / 14.56 / 14.79 | 0 / 0 |
| [1.39 third, full yard, first](../benchmarks/tekko/1.39-third-yard-first-480.csv.gz) | 54.8 | 18.14 / 18.33 / 19.21 / 37.19 | 51,996 | [50](../benchmarks/tekko/1.39-third-yard-first-480-stages.csv.gz) | 11.64 / 13.17 / 38.08 | 0 / 0 |
| [1.39 third, end of odyssey, first](../benchmarks/tekko/1.39-third-odyssey-first-480.csv.gz) | 54.7 | 18.14 / 18.50 / 23.63 / 36.28 | 48,708 | [24](../benchmarks/tekko/1.39-third-odyssey-first-480-stages.csv.gz) | 12.40 / 14.83 / 15.35 | 0 / 0 |
| [1.38 third, end of midnight](../benchmarks/tekko/1.38-third-midnight-final-480.csv.gz) | 55.1 | 18.14 / 18.27 / 19.06 / 34.24 | 45,652 | 34 | 11.59 / 13.30 / 34.27 | 0 / 0 |
| [1.38 third, end of odyssey](../benchmarks/tekko/1.38-third-odyssey-final-480.csv.gz) | 54.9 | 18.14 / 18.30 / 19.13 / 36.48 | 46,052 | 37 | 12.38 / 22.27 / 39.73 | 0 / 0 |
| [1.38 candidate, third, end of midnight](../benchmarks/tekko/1.38-third-midnight-short-480.csv.gz) | 55.1 | 18.14 / 18.27 / 19.05 / 34.48 | 45,868 | 34 | 11.61 / 13.58 / 191.37 | 1 / 1 |
| [1.38 third, end of odyssey, candidate](../benchmarks/tekko/1.38-third-odyssey-short-480.csv.gz) | 54.9 | 18.14 / 18.30 / 19.15 / 36.48 | 46,128 | 37 | 12.19 / 14.31 / 38.66 | 0 / 0 |
| [1.37 third, full casebook](../benchmarks/tekko/1.37-third-casebook-480.csv.gz) | 48.7 | 18.15 / 36.31 / 36.54 / 55.19 | 46,656 | 78 | 11.51 / 13.04 / 39.84 | 0 / 0 |
| [1.37 third, end of odyssey](../benchmarks/tekko/1.37-third-odyssey-short-480.csv.gz) | 43.4 | 18.20 / 36.34 / 37.02 / 37.49 | 45,556 | 21 | 13.06 / 14.47 / 15.16 | 0 / 0 |
| [1.36 third, full nightpost](../benchmarks/tekko/1.36-third-nightpost-480.csv.gz) | 52.9 | 18.14 / 19.17 / 36.36 / 41.92 | 50,224 | 377 | 11.52 / 12.46 / 40.51 | 0 / 0 |
| [1.36 third, end of odyssey](../benchmarks/tekko/1.36-third-odyssey-short-480.csv.gz) | 55.1 | 18.14 / 18.27 / 19.04 / 26.81 | 44,856 | 23 | 12.34 / 14.69 / 14.97 | 0 / 0 |
| [1.35 third, roost from the chalk](../benchmarks/tekko/1.35-third-roost-short-480.csv.gz) | 54.2 | 18.14 / 18.94 / 36.15 / 37.12 | 47,332 | 42 | 11.55 / 13.26 / 41.74 | 0 / 0 |
| [1.35 candidate C third, late odyssey](../benchmarks/tekko/1.35-candidate-third-odyssey-short-480.csv.gz) | 52.8 | 18.14 / 19.21 / 36.35 / 38.15 | 50,200 | 398 | 12.19 / 13.78 / 35.56 | 0 / 0 |
| [1.34a third, crosswinds return only](../benchmarks/tekko/1.34a-third-crosswinds-short-480.csv.gz) | 54.6 | 18.14 / 18.48 / 23.25 / 96.17 | 44,340 | 23 | 11.56 / 13.62 / 18.73 | 0 / 0 |
| [1.34 third, peak](../benchmarks/tekko/1.34-third-peak-480.csv.gz) | 52.6 | 18.14 / 20.00 / 36.36 / 40.97 | 49,844 | 347 | 11.51 / 12.54 / 39.25 | 0 / 0 |
| [1.33 original, peak](../benchmarks/tekko/1.33-original-peak-480.csv.gz) | 52.2 | 18.14 / 33.78 / 36.40 / 84.53 | 55,864 | 347 | 13.64 / 74.76 / 99.39 | 106 / 0 |
| [1.33 third, peak](../benchmarks/tekko/1.33-third-peak-480.csv.gz) | 52.2 | 18.14 / 35.18 / 36.40 / 100.65 | 56,196 | 347 | 12.03 / 73.14 / 93.58 | 106 / 0 |
| [1.31 second, sixkinds](../benchmarks/tekko/1.31-second-sixkinds-480.csv.gz) | 52.4 | 18.1 / 20.9 / 36.4 / 81.2 | 55,692 | 289 | 12 / 72 / 100 | 106 / 0 |

**Full Odyssey.** [98 minutes of real-time playback](archive/releases/1.44b.md#the-whole-road) found a 197 ms directory sync, 33 consecutive slow frames in the March and a warm return from Osier. All 2,374 saves completed. Full and shortened inputs can see different cache contents.

**Travel.** Across [nine matched recordings per build](archive/releases/1.44b.md#original-handheld), uploads fell from 122.6 to 72.8 MB and intervals over 100 ms from five to three on the original. [Cold and prepared arrivals](archive/releases/1.44b.md#where-time-went) include saves, including a separate 159.76 ms file delay on the 1.44a repeat. Continue to report the full interval and its parts.

**Timed controls.** [1.44a](archive/releases/1.44a.md#corrections-and-checks) exempts the loose hammer, trial floor, Whorl, Rattlefin and the swim from the live menu delay. Check the pauses, release window and input in a live session. The scripted benchmark already skipped that delay. Keep earlier handheld measurements labeled with their own builds.

**Return from the mill.** [Both Windmere approaches](archive/releases/1.44.md#arriving-in-windmere) repeated across both 1.44 candidates on the original. Streaming took 80–82 ms on four arrivals. Keep separate baselines for each approach and the Bellbough trip from Osier. The first two 1.44 rows cover the build before the Osier notice correction.

**1.52 on the second handheld.** [Full Odyssey](archive/releases/1.52.md#the-whole-journey) ran for 111.30 minutes with sound. All 2,704 requests were durable across 2,703 save frames. A single page write included 188.33 ms in directory sync. The 567 area changes peaked at 89.08 ms. The table links to individual writes where a stage log is available.

**1.52 travel on the second handheld.** [Seven comparisons and their raw traces](archive/releases/1.52.md#cold-and-prepared-arrivals). Cold Windmere and the first Bellbough picture took 104.36 and 101.49 ms. Warm returns cost no additional scenery upload. Both the slower and faster intervals include the time spent saving.

**Cold and prepared.** [Seven runs on the original](archive/releases/1.43b.md#where-the-time-goes). The first Footlights frame in Bellbough took 131.63 ms with no save. Windmere and Blackroot took 119.79 and 110.48 ms on immediate selection. Give each 30 preview frames and the confirmation intervals were 36.25 and 32.15 ms. Include discarded work in any future comparison. Run `python3 tools/arrivals.py benchmarks/tekko/1.43b-original-bell0-480.csv.gz` for the full breakdown.

**Time windows matter.** The frame interval includes synchronous saving. The play summary excludes menu and transition frames. In sixkinds, frame 5,012 spent 99.739 ms on saving during a 106.032 ms transition. The longest interval overall was 141.226 ms. [The full breakdown](archive/validation/32-131.md#physical-131) reconciles the apparently shorter worst play frame. Save time covers all of finishSave, including notice updates. Two ticks can request writes in one interval.

**Two kinds of geometry limit.** The [busy view test](../tests/weight.py) measures submitted triangles at the 95th percentile for each region on readyornot and dayout. That budget differs from storage for vertices, allocated buffers and the maximum of a single frame. In 1.33 Windmere reached 40,461 and 40,163 of 40,500. In 1.34 it measured 33,415 and 32,885. Check a ground approach and a high flight. Capture counts for moving geometry, near and horizon cells, draw calls, overdraw, resident bytes and new uploads. [Older frame studies](SPEED.md)

**Where the delay went.** A [profiled odyssey](archive/releases/1.34.md#a-sustained-journey-on-the-third-tekko) made 1,907 durable saves in 85.93 minutes on the third unit. The revised board took 0.195 ms at p95. File and directory sync account for three outlying saves over 100 ms. The frame log shares the card. A further six transitions over 100 ms spent most of the time drawing. Separate those from storage and from ordinary movement. Use the [timing probe](BUILD.md#timing-the-save-path) to compare.

In [Crosswinds](archive/releases/1.34a.md#third-handheld), use the late odyssey segment starting at theOnesThatAreUs for repeat measurements. The candidate crossed into Blackroot in 106.214 ms and Windmere in 120.017 ms, with saves of 12.50 and 11.77 ms. Keep area changes separate from ordinary play percentiles. The shorter final return flight tests the rescue and reward and misses both of these crossings.

**Check the first frame.** The [1.39 return to Bellbough](archive/releases/1.39.md#reading-the-timings) took 124.29 ms on the first benchmark interval. An initial map build and upload accounted for most of it. The four recordings now include matching individual write stages.

**Follow a slow save.** On the first midnight run the worst play interval was 34.48 ms. Returning to the title took 204.12 ms including 191.37 ms saving. [Two repeats of that same save](archive/releases/1.38.md#third-handheld) took 12.10 and 12.20 ms. Add `--seed folder` to the separate saveprobe after any `--tekko` flag to replay a checked segment. The probe times the stages on new runs. The exact stage responsible for the original pause remains unknown.

**Wait on a destination.** Use the [same recording and starting banks](archive/releases/1.37.md#reading-the-waybell) on both releases. Holding the cursor over Windmere for 60 presentations gave the game enough time to prepare the landscape. The arrival took 36.28 ms instead of 114.61. Confirming immediately can still stall. Include costs while browsing in each comparison.

**Count the time between areas.** The longest play frame in nightpost was 41.92 ms. The longest [transition](archive/releases/1.36.md#third-handheld) was 105.02 ms at Windmere. A save on that frame took 11.74 ms. Compare the full interval as well as the play distribution.

**Open the same page.** On the third device, the [matched meeting segment](archive/releases/1.35.md#third-handheld) fell from 92.02 to 35.98 ms on the frame that opens the book. Peak memory fell by 6,180 KiB. Two fast waybell transitions in the final roost segment still took 115.68 and 104.03 ms. Most of that time went into building and sending the new landscape.

## Closing the Hush Below map

At frame 446 of [Whatnow](../benchmarks/tekko/1.43b-original-whatnow-480.csv.gz), press B to go back to the book. In the released 1.43b, simulation spent 63.12 ms out of 67.45 ms on that interval. On the [same original unit and recording](../benchmarks/tekko/1.43b-original-map-probe-480.csv.gz) with the map change it took 0.20 of 18.10 ms. Both showed the same 6,969 triangles. Neither streamed or saved. Both played all 3,687 frames and verified the traveler on reload. These are isolated runs. The diagnostic program (SHA-256 `da06d61f14b3573461aa6e918646ed66a0e2356725adca7a08b146dd74ac290e`) left the installed copy on 1.42.

[The book](../src/game/journal.c) used to count all the rows before closing. [Filtering the map](../src/game/spots.c) classified doors across the world before asking which sites could appear here. Now closing asks no directions. The first list uses local candidates and shares one row of first steps to other areas. Only static roads are cached. Query current visitors and story conditions every time.

* The cold Hush close dropped from 143,774 route queries to zero. A host comparison from the Hush, Windmere, Hearthvale and Hushwater found identical rows for 128 maps and directions for 1,339 sites. One sweep from the Hush after closing and listing it took 112.42 ms of host CPU time before and 5.04 ms after.
* [The permanent check](../tests/headroom.c) found 25,927 first-use queries across 128 maps and no repeat queries when reading the rows, on Linux, under sanitizers and under ARM emulation. Check the budget again when adding destinations.
* A separate problem remains in Hearthvale. On the probe, play intervals in the valley over 30 ms had a median of 36.29 ms (557 frames). The other 1,450 had a median of 18.13. Compare geometry, draw and swap at matching viewpoints before choosing a change. On [the same Reed walk](archive/releases/1.59.md#handhelds), 35 frames ran late in three recordings. Both drawing work and waiting for the display rose at those viewpoints.

### Cost of following a direction

On the host, compare `build/adventure` with the previous version in fresh synthetic stores. Numbered checks 37 and 5 exercise five outlying destinations at 24 departure times each and the collision and camera sweep. In a development comparison the [terrain and prompt changes](architecture/simulation.md) took those from 5.22 to 4.76 and 2.09 to 1.58 CPU seconds. A separate change in [check 52](../tests/signposts.c) tests each leg of 2,256 plans once and uses the same result in the diagnostic and assertion. One matched sample went from 4.88 to 4.44 CPU seconds. All three printed identical results in their respective pairs.

The rebuilt game matched all 150 [1.59](archive/releases/1.59.md) input files and all marker files byte for byte. Native, sanitizer and interpreted ARM builds agreed on checks 37 and 52 and passed capacity checks. These host samples leave physical frame timing and whole-release cost to measure.

## The March crossing

The second handheld reproduced the slow stretch with the footprints visible. Each vertex of a webbed print searched every street segment for its height. [Ground prints](../src/render/roadlife.c) now measure the dry radius once per print. Inside that radius each vertex still samples its own step or slope. Outside it the original street and water test runs. The [edge check](../tests/paving.c) compares the shortcut against a full height query around every March trail. In two matched desktop runs all 84,784,336 bytes of road life vertices agreed.

[Isolated second Tekko, 480 wide, same card and sound](../benchmarks/tekko/1.59-second-march-approach-480.csv.gz). A uses 1.58 and B changes only the print calculation. Both include the same [diagnostic timing](../tests/fieldprobe.c). Times below are medians in ms over Odyssey 174306–174326 inclusive. Late means at least 30 ms.

| Run order | Road life | Scene construction | Draw | Interval | Late in 21 | Late in 715 March play frames |
|---|---:|---:|---:|---:|---:|---:|
| A1 | 18.367 | 21.650 | 28.327 | 31.145 | 21 | 68 |
| B1 | 2.190 | 5.522 | 13.634 | 18.137 | 1 | 6 |
| B2 | 2.216 | 5.587 | 13.602 | 18.137 | 1 | 8 |
| A2 | 18.345 | 21.644 | 28.284 | 31.300 | 21 | 67 |

Counts and order matched for areas, pages, actors, calls, static and moving triangles, sampled vertices and 18 saves per run. All 72 saves reached durable storage. The two remaining late intervals in the short window were both at 174323 with no save and 19.49 / 17.84 ms in swap. The timings include driver waits. Road life is inside scene construction. Avoid adding nested stages or inferring GPU time. Sampled current RSS spanned 50,600–51,672 KiB across these short runs. Retention needs a longer circuit.

To reproduce on the same content, run [segment](../tests/segment.c) with the 1.58 Odyssey trace, route odyssey and limit 173750 in an empty temporary directory. Use the resulting synthetic seed and the first 9,586 command lines after the reported byte offset (frame 170422). Restore the same two banks before every run. Build the separate [field probe](../tests/probe.mk) and pass `report.csv 3550 1061 1 --bench game.csv --trace march.txt --frames 4793 --width 480 --seed isolated --save-times saves.csv` with the usual [isolated handheld options](TEKKO.md). Use new output names each time. The probe reserves at most 8,192 rows up front. Current process RSS comes from Linux statm where available, with −1 for unavailable. The ordinary benchmark records peak RSS. The CSV retains only matched frame data and save timings. Blank fields are unsampled or have no save.

## Reed and the crowded road

Three isolated **1.62 development** builds on the second Tekko used the same 1.61 Lamp recording (SHA-256 `2fffbd0fd9867f4ad214f001ce0a40c7c3f4db8974d66411df82c00bee7d3d19`), empty stores, 480-wide world, sound and the same card. Each row covers 817 Hearthvale play frames out of 929. The installed game stayed at 1.61. These builds predate the terrain cache changes. The expanded trip has 944 frames and a different Friends sequence.

| Build and ARM SHA-256 prefix | Site median / p95 ms | Assembly median / p95 ms | Presentations/s | ≥30 ms / longest run | Play p99 / worst ms | [Durable saves](../tools/save_report.py) |
|---|---|---|---|---|---|---|
| [Scan](../benchmarks/tekko/1.62-second-lamp-survey-480.csv.gz) `017d9344069c` | 1.891 / 2.818 | 4.425 / 5.685 | 46.96 | 137 / 2 | 36.494 / 37.337 | [17](../benchmarks/tekko/1.62-second-lamp-survey-480-stages.csv.gz) |
| [Nearby sites](../benchmarks/tekko/1.62-second-lamp-window-480.csv.gz) `feeb903bdcdb` | 1.586 / 2.465 | 4.163 / 5.420 | 47.71 | 123 / 3 | 36.467 / 37.443 | [17](../benchmarks/tekko/1.62-second-lamp-window-480-stages.csv.gz) |
| [Rejected face shuffle](../benchmarks/tekko/1.62-second-lamp-shuffle-480.csv.gz) `ccef256644fe` | 1.820 / 2.846 | 4.595 / 5.941 | 46.48 | 147 / 4 | 37.054 / 41.528 | [17](../benchmarks/tekko/1.62-second-lamp-shuffle-480-stages.csv.gz) |

The 84 gameplay and geometry columns agreed frame for frame, as did each save event through durability. All 56 sampled host images across the two Lamp trips matched within each trip. Nearby lookup reduced median site time by 0.305 ms in this pair. The longest late streak grew and the slow tail remains. One recording apiece cannot establish a sustained rate. Repeating the first coordinate of each joint and using vector lane shifts cost more time here. Kept the original face calculation.

Add `--scene-times` to a developer `--bench` and `--trace` run. Compare identical inputs, device, bank bytes, width, sound and start before interpreting differences. [scene_report.py](../tools/scene_report.py) checks the entire trace before filtering play. Times are CPU elapsed, including driver waits. Walker, sites, wildlife and party sit inside assembly. The sky column includes opaque actors and retained objects. The moving column covers blending and first-person equipment. Keep [fieldprobe](../tests/fieldprobe.c) for sampled current RSS and narrower subgroups. The ordinary benchmark reports peak RSS.

```sh
python3 tools/scene_report.py --frames 929 --area 0 benchmarks/tekko/1.62-second-lamp-*-480.csv.gz
```

## Measuring a change

1. Hold executable, trace, starting banks, width, sound, supervisor and power conditions constant across units. Then change only the executable on one unit. Check the command count, final rewards, CPU frequency or thermal readings where exposed, filesystem and free space. Record when the device must write the CSV on the same card.
2. Use fresh and mature synthetic travelers, one ordinary route and a burst of changes. Measure the beginning and end of a 60–90 minute real-time run when a dedicated unit is available. Keep one gate for duplicate writes and a separate one for repeated payouts. Re-test recovery on disposable data.
3. Separate request, generation, bytes, serialization, snapshot, old-bank reads, file creation, write, file sync, rename, directory sync and post-save work. Join by tick and frame. Report median, p95, p99 with enough observations, maximum and counts above 60 and 100 ms. Track consecutive late frames, command-to-presentation time, audio gaps, peak and steady RSS, load and shutdown. A callback gap alone cannot establish an audible glitch.
4. Review repeatable matched regressions around 5%, any new interval over 100 ms, missed input and unexplained memory growth. Compare both play and all phases. Keep synchronization, movement frequency and essential visibility intact. Publish the method, trace hash and data with the release.

[Full historical measurements](archive/validation/README.md) · [Active investigations](KNOWN_ISSUES.md)
