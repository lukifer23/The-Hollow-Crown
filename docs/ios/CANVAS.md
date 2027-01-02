# Every Corner of Avarra

The first pass covers the first playable view of each of the 160 areas
in the campaign runs. Review the [arrival sheets](gallery/README.md#arrivals)
beside the [measurements](arrivals-6ff0936c.tsv). An area can contain
many approaches, interiors, camera angles and encounters. One view
establishes a sample of the entrance only.

## Subject index

Search the [index](canvas.tsv) by name or ID. Each subject has 15
independent review dimensions. The [evidence](coverage.tsv) records
only the dimensions actually examined. A missing dimension means
**inventoried**. A picture of Sasha in Friends says nothing about her
stride at the garden gate. A shared rig review cannot qualify a boss.

The index has 3,876 records in 84 groups, including the six
[kittens](gallery/README.md#six-hiding-places) and three
[borrowers](gallery/README.md#a-house-with-legs) by name. Groups overlap by
design. For instance an encounter, its species and its illustrated
plate are separate. The register covers the 160 areas, 26 districts,
1,618 sites, individual houses, landmarks, roads, gates and trails,
156 authored profiles, 97 plates, 61 combat species, 152 encounters,
181 habitats, 93 stories, 76 jobs, 130 screens, 17 combat forms,
141 score entries and 70 sound events. The [additional subjects](subjects.tsv)
link named characters, mounts, motion, activities and shared drawing
routines to source symbols. Add hand-authored cases there as they
surface. In particular, scripted scenes outside the encounter tables,
occupations, interior props, alternate outfits and light transitions
still need individual inspection.

The first 178 subjects with evidence included all 160 entrances. Run the check below for the live count.
Each arrival contributes only a camera, visibility and Mac performance
sample at the recorded tick of `6ff0936c`. A review of that same subject
and dimension takes precedence in the export. Keep the older sheet,
film and cost record when updating a judgment. Other gallery and test
records still need to be associated one by one.

```sh
bash <<'SH'
set -eu
source tools/ios/env.sh
source tools/ios/xcode-env.sh
"$MAKE_BIN" -f tools/ios/host.mk CFLAGS=-ffp-contract=off build/ios-host/canvas
"$IOS_PY" tools/ios/canvas.py --check
"$IOS_PY" tools/ios/test_canvas.py
"$IOS_PY" tools/ios/canvas.py --find foe/2
"$IOS_PY" tools/ios/canvas.py --find foe/ --missing movement
"$IOS_PY" tools/ios/canvas.py --find Plimsoll
"$IOS_PY" tools/ios/canvas.py --export "$(mktemp -d build/coverage.XXXXXX)/review.tsv"
SH
```

Use `--write` to regenerate the index after inspecting table changes.
IDs use the native number, authored key or explicit subject key.
Check for shifted IDs before committing, especially among encounters
with the same name. The check rejects a changed reviewed name, stale
references, duplicate dimensions, absent evidence and missing entrances.
The 15 dimensions are model and silhouette, materials, detail, animation,
movement, contact, VFX, sound, lighting, shadow, camera, interaction,
performance, accessibility and visibility during play. Each can be
`sampled`, `reviewed`, `improved`, `verified`, `accepted` or `deferred`.
Use `hardware` or `human` for a pending device or player check. Explain
the scope, reason and next check in the last column. Verification applies
only to the cited check and build.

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
| 4 | Crooked Field 88 | Hay and furrows stop abruptly in flat green. | [Field margins, furrows and rush reviewed](gallery/README.md#the-crooked-field). [The first rush and the side of the rick](gallery/README.md#one-last-corner) now stay visible with assist. Check the other two stacks and the [wrapper](gallery/README.md#four-hidden-finds) behind the traveler. |
| 5 | Dripping Pool 89 | A pale ring appears to be painted on the field. | Mossy rim improved. Keep the drain paving walkable. [Wishes reviewed](gallery/README.md#four-hidden-finds). [Pump, attacks and tipping bucket](gallery/README.md#the-spout) reviewed. [Return gate](gallery/README.md#four-ways-back) reviewed. Check wet stone, flat banks and drains. |
| 6 | Draughty Corrie 90 | The floor loses its shape in bright light. Snow boulders are near duplicates. | [Ice, working door and camera reviewed](VALIDATION.md#the-corrie-crossing). Try the [basket](gallery/README.md#four-hidden-finds) on the phone and the other two gates. |
| 7 | Humming Hollow 91 | Flat ground between two green blocks leads to a repeated row of tree tips. | [Stool reviewed](gallery/README.md#four-hidden-finds). Grade the leaf litter into the clearing. Keep the hive, inhabitants and incoming attacks distinct. |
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
