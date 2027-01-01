# Every Corner of Avarra

The first pass covers the first playable view of each of the 160 areas
in the campaign runs. Review the [arrival sheets](gallery/README.md#arrivals)
beside the [measurements](arrivals-6ff0936c.tsv). An area can contain
many approaches, interiors, camera angles and encounters. One view
establishes a sample of the entrance only.

## Ten views to improve

This is a visual judgment based on the 160 entrance views and the
linked gameplay evidence. The order reflects how much readability or
character the view loses during play. Recheck changes at the original
camera and along the route before retiring a finding.

| Priority | Subject | What the player sees | Next check |
|---|---|---|---|
| 1 | High Tide 109 and Old Post Road 119 | At High Tide the horizon shows through the traveler's head. At the post office exit the hair covers the route. | [Camera change reviewed](gallery/README.md#over-the-reef). Check thumb clearance, detours and return travel on the phone. |
| 2 | Briar Edge 36 and Thornwild 37 | The two thresholds read as much the same wall of dark green wedges. | Distinguish the tended edge from the wild thorns. Keep both gaps, lamps and warnings legible. |
| 3 | Snaffle Gully 82 | Rows of identical white caps read as pieces on a board. | [Crags and lee drifts reviewed](gallery/README.md#seven-turns-on-the-ice). Check the distant ridgeline and watch the lookout from the huts. |
| 4 | Crooked Field 88 | Hay and furrows stop abruptly in flat green. | Carry trampled straw and field margins toward the entrance. Inspect the warning line and the approach to the fight. |
| 5 | Dripping Pool 89 | A pale ring appears to be painted on the field. | Mossy rim improved. Keep the drain paving walkable. Inspect the actual wishing pool, pump and wet stone. |
| 6 | Draughty Corrie 90 | The floor loses its shape in bright light. Snow boulders are near duplicates. | [Ice, working door and camera reviewed](VALIDATION.md#the-corrie-crossing). Inspect the basket from both grips and the other two gates. |
| 7 | Humming Hollow 91 | Flat ground between two green blocks leads to a repeated row of tree tips. | Grade the leaf litter into the clearing. Keep the hive, inhabitants and incoming attacks distinct. |
| 8 | Osier 100 | The bell stands alone on a bare sheet of green in front of the lake. | Give the landing a worn path, bank and vegetation. Check the boat from shore and from the water. |
| 9 | Tallrain 131 | A perfectly straight strip cuts through evenly spaced, bare trunks. | Set the path into the forest floor. Keep the stall and chart interaction visible. |
| 10 | Drowned Stage 127 | [The last seat](gallery/theatre-seat.jpg) has a square back and a bright rail in front of the performer. | Inspect the joinery and material under the stage lights at choice distance. Play both endings. |

The next candidates are the washed-out floor of the Airing Cupboard
(121), the repeated rocks in the Dark Bit (116), the Sorting Office
counter (118) and the back yard (85). Review these in motion before
choosing the next priority. Keep earlier comparisons when the list
changes.

## Reproduce the entrance survey

Run from the iOS checkout with the build tools in [BUILD](BUILD.md).
Use a fresh output directory on each run. Pillow reads the recorded
screens. ImageMagick is needed only to assemble the optional sheets.

```sh
export REVIEW_DIR="$(mktemp -d build/arrivals.XXXXXX)"
REVIEW_WIDTH=960 REVIEW_HEIGHT=660 REVIEW_QUALITY=2 REVIEW_BENCH=8 \
    MTL_DEBUG_LAYER=1 DF_METAL_DIAGNOSTICS=1 tools/ios/replay.sh --arrivals --all
.venv-ios/bin/python tools/ios/arrivals.py "$REVIEW_DIR" \
    --table "$REVIEW_DIR/measurements.tsv" --gallery "$REVIEW_DIR/sheets"
```

The replay verifies every original marker. The first PLAY frame for
each area retains the traveler's pose and gear, environment, HUD,
camera and active target. The table records the final camera and lens,
local time, weather, draw counts, eight warm samples as medians and
the dimensions of the exported image. The originals stay in the local
replay directories. Do not compare phone refresh with the Mac timers.

Pass `--reference` with a previous directory to require equal game state
and exact pixels. List the precise IDs under `--art` for visual changes
at a fixed lens or `--view` for camera changes. The check rejects
additional changes, missing differences and unrelated changes in
route, traveler, environment, actor count or interaction state. Review
the images yourself even when the comparison passes.
