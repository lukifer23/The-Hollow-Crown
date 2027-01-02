# Measuring the iOS renderer

## On the hooks

Matched Mac High captures at 1280 × 880 from the [gallery](gallery/README.md#on-the-hooks).
Both Underdeep passes reached the same 158 markers over 89,672
steps and peaked at 120,368 KiB reported Metal allocations.

| Step | Scene | Triangles before → after | Uploaded bytes before → after | Draws both |
| ---: | --- | ---: | ---: | ---: |
| 77,778 | Too big | 45,578 → 45,815 | 172,384 → 186,604 | 8 |
| 78,092 | Birthday pans | 45,748 → 46,047 | 173,264 → 191,204 | 8 |
| 78,862 | Seven crystals | 45,989 → 46,267 | 184,928 → 201,608 | 8 |
| 81,592 | Hum | 19,347 → 19,319 | 157,424 → 155,744 | 7 |
| 82,274 | Eye | 19,546 → 19,502 | 166,856 → 164,216 | 7 |

Four passes in each case. The panels reuse the existing ink batch.
The largest added upload among these five frames is 17,940 bytes.
Recheck presentation, audio and touch response on the Duo.

## A lamp for three shadows

Mac Metal with validation, High, 864 × 594, 30 warmup steps.
A matched 550-frame passage at 60 Hz used replay
`473ddc378327f2db` and then `97858d037033aa24`. Median GPU time
1.952 → 1.948 ms, P95 2.629 → 2.583 ms, peak reported Metal
110.89 MiB both times. One pair gives no evidence of a speed
change. The extra damage text changed triangle totals on the
47 affected frames only. Peak 25,774 → 25,790 triangles.
Shadow counts, actors, camera, page and route agreed. Measure
the whole [journey](#the-lamp-in-hushwater) on the phone.

## Papers on the bell tower

Using the 594 × 432 safe rectangle and sampling rule below, the
move from `e256580c` to the outer column preserves every central
count in the table. Exploring empty-handed, the left grip now
catches 23,373 of 256,608 safe points (9.11%) and the right grip
33,316 (12.98%). Most of that difference comes from placing
buttons in the usable strip outside the left inset. They still
occupy screen space. In the lower 55% on the stick side the
corresponding counts change from 8,436 to 4,588 and from
11,576 to 12,027. Stick to Book measures 109 points between
centers with either grip. Confirm reach and interference with
a real hand before judging the trade.

## A clear path to the Watch

The shortcut change moves touch targets out of the middle of the
view. It changes the total area very little. Sample each whole
point of the safe area at its center through `dfControlHit`, with
the same inventory and visibility. Count hits between 20% and
80% of the width and 20% and 70% of the height. Compare
`01c4bbfc` to `e256580c` on a 678 × 466 cover with an 84-point
left inset and 594 × 432 safe area. Each pair shows row → column.

| State | Central points taken, stick left | Stick right |
| --- | ---: | ---: |
| Exploring without a weapon | 3,745 → 551 | 3,357 → 163 |
| Sword | 7,933 → 4,739 | 5,360 → 2,166 |
| Bow | 5,930 → 2,736 | 3,357 → 163 |
| Riding | 3,593 → 399 | 3,301 → 107 |
| Gear with Rowan and maul | 22,254 → 19,060 | 17,674 → 14,480 |

Each state gives **3,194** central points back to the camera
drag area. The whole safe area gains 11 captured points after
rounding. Without a weapon this means 32,551 → 32,562 on
the left and 33,302 → 33,313 on the right. The lower 55% on
the movement side gains 3,883 captured points, the trade for
putting Book closer to the thumb. At 951 × 635 safe the same
five states gain 157 central points of camera drag and lose
four captured points overall, on both sides. These are hit
paths including slop. They exclude finger size, text, enemy
motion, contrast and the opacity of a resting control.

## The lamp in Hushwater

January 2. [Underdeep simulator route](VALIDATION.md#the-lamp-in-hushwater),
High, 678 × 466 points, 594 × 432 safe, 2034 × 1398 drawable,
60 Hz request, muted. 89,507 frame records including menus,
89,504 GPU readings over 1,494.65 s of route time. Took eleven
screenshots during play. Zero timed presentations. Use the
following windows to reproduce the workload on both physical
displays. These measurements describe the simulator only.

| View | First to last step | Submitted | GPU samples | Peak triangles |
| --- | --- | ---: | ---: | ---: |
| First Glow | 78,410–78,633 | 224 | 224 | 57,086 |
| Gold line | 84,480–84,624 | 145 | 145 | 29,866 |
| Two puffs | 84,704–85,327 | 624 | 624 | 36,894 |
| Return fight | 86,625–87,376 | 752 | 752 | 37,691 |
| Big Dim | 87,504–87,950 | 447 | 447 | 26,298 |
| At the lamp | 87,951–88,199 | 249 | 249 | 24,508 |
| Last glimmer | 88,652–88,846 | 195 | 195 | 30,445 |

Peak RSS 273.86 MiB at tick 192. Across 1,492 samples,
footprint rose from 43.64 to 67.96 MiB. Compressed memory
rose by 28 MiB and external pages fell by 16.91 MiB while
the 152-byte reference records reached 13 MiB. There were no
Metal allocation readings here. Keep memory categories
separate on device. These observations cannot resolve the
Choir growth on the phone.

## A bit of dark and a candle cap

January 2. Four ABBA sets on the Mac GPU at 864 × 594 High,
30 warm-up steps, `underdeep` 84704–85327. Every pass used the
same 624 frames at a scripted 60 Hz. The reference links the
`52159ab7` motion and combat draws to the same recorder.
Executable prefixes `3c9b4a0b53c550d6` and `1fee3b243af839ac`,
Metal library `1535fe5ac80f6445`. See the
[film](gallery/README.md#a-bit-of-dark-and-a-candle-cap) at higher resolution.

| Median of eight runs | Prior | New |
| --- | ---: | ---: |
| Mean submitted triangles | 24,252 | 26,359 |
| Peak submitted triangles | 25,679 | 29,063 |
| Mean shadow triangles | 47,364 | 51,581 |
| Peak reported Metal KiB | 112,992 | 112,992 |
| Mean GPU ms | 0.5449 | 0.5512 |
| P95 GPU ms | 0.5872 | 0.5910 |

Paired differences for the mean ranged from −0.0080 to +0.0110 ms,
median +0.0053. The earlier mesh at full detail throughout this
crossing added 4,063 triangles per frame and a paired median
0.0231 ms across six pairs. Keeping a simpler body in the distance
roughly halved the extra triangles. Turning without approaching
ceased to toggle the far cap on consecutive steps. The new cap
still uses full detail as it falls. Retain the 0.6611 ms reference
P95 outlier. These short, offscreen GPU samples do not measure
frame pacing, CPU cost, phone memory or sustained load.

## The Big Dim's wave

January 2. Metal host, 1017 × 699, same earned traveler, camera,
attacks and 60 Hz input as the [film](gallery/README.md#the-big-dims-wave).
Built the baseline from the affected sources at `08bb1751` with
the same capture harness as the candidate. Executable hashes
`16a836c62e91c787` and `a02e82f2a105ef49`. Three ABBA sets,
six pairs, no image writes during timing. Compare 45 steps from
tick 829 to 873 per run, from the windup through the last contact
window. The 241-step state logs matched across timing and capture.

| Median of six means | Before | After |
| --- | ---: | ---: |
| Host frame call, ms | 1.0485 | 1.0488 |
| GPU work, ms | 0.6035 | 0.6012 |
| Submitted triangles | 24,583 | 24,586 |
| Peak reported Metal KiB | 100,672 | 100,672 |

The paired change in frame call time ranged from −0.0105 to
+0.0148 ms, median −0.0030 ms. Treat this as parity. UIKit,
presentation delay and real touch latency need the phone.

## Cress and the missing light

January 2, M3 Mac, optimized host code. Compared the eligibility
function used by the touch menu with a separate build of the
original `askGlow` from `f196dc2b` at recorded points. For each
sample, copied the live game twice. Checked every byte of the game
and the remaining command after each implementation ran. Verified
that the eligibility query alone left the source unchanged.

| Recording | Steps | Samples | Instant | Windup | Denied | Median µs | P95 µs |
|---|---:|---:|---:|---:|---:|---:|---:|
| Odyssey | 789,044 | 3,448 | 59 | 869 | 2,520 | 0.013 | 0.031 |
| Millrace | 96,904 | 138 | 36 | 17 | 85 | 0.012 | 0.077 |

One in 101 armed play steps after learning Glow, plus every Jump
press while armed after the lesson. Each time is the mean for
256 repeated queries on one snapshot, with warm data. Maximum
batch means were 1.298 and 0.086 µs. All 3,586 comparisons agreed.
No nearby pulse in those samples. A separate comparison on
every armed step with Glow learned in the Unlit Rooms found 4,631
more matches in `underdeep`, including 75 near an incoming pulse.
Another Glow was active in the recorded fight, so the pulse still
needs a separate check without it. These measurements exclude UI
updates, frame pacing and presentation on the phone.

## Eight inscriptions and a red flag

January 2. [Release cover simulator](VALIDATION.md#eight-inscriptions-and-a-red-flag),
678 × 466 points, 594 × 432 safe, 2034 × 1398 drawable.
The 40,192 steps took 669.93 s. Received 40,157 frame records
including menus and 40,154 GPU readings. Peak RSS 269.9 MiB.
No Metal allocation readings or display callbacks in this trace.
The simulator had a 60 Hz request and muted audio. Screenshots
were taken during play. Treat these as coverage checks only.

| [Matched windows](#five-suns-through-the-gate) | Submitted | GPU samples | Timed presentations | Peak triangles |
| --- | ---: | ---: | ---: | ---: |
| Last mist | 102 | 102 | 0 | 53,387 |
| Through the gate | 204 | 204 | 0 | 51,725 |
| Hall | 386 | 386 | 0 | 53,241 |
| Return | 69 | 69 | 0 | 82,175 |

The 152-byte records use 5.83 MiB at 40,192 commands before
page rounding. Keep this separate from the [flight table](#the-shepherd-in-real-time).
Repeat on both displays with physical input, audio, presentation
timestamps and thermal readings.

## Five suns through the gate

January 2. M3 Pro, 2034 × 1398, High with HUD. [Four alternating pairs](BUILD.md#limestone-over-the-laurel-stair),
`ec9ce68a7e927460` → `d4c5a2f8a34af9a6`. GPU milliseconds.

| Watch on foot | Samples per side | Median before → after | P95 before → after |
| --- | ---: | ---: | ---: |
| Last mist | 408 | 1.4425 → 1.4535 | 2.0084 → 2.0434 |
| Through the gate | 816 | 1.3636 → 1.3708 | 1.8738 → 1.9163 |
| Hall | 1,544 | 1.3468 → 1.3463 | 1.9176 → 1.8002 |
| Return | 276 | 1.4408 → 1.3697 | 2.1042 → 1.9070 |
| All | 3,044 | 1.3657 → 1.3653 | 1.9368 → 1.8937 |

Median triangles on approach increased by 1,366. GPU medians
rose in all four pairs there. The return had equal triangle
counts and a large timing swing. No overall speedup established.
Peak Metal 134,256 → 134,336 KiB. The 40 packed rows grew by
89,432 bytes to 5,888,894. All 448 terrain pages passed. Peak
near 7,945 of 8,000 triangles and peak distant row 9,653.

A [second set](VALIDATION.md#five-suns-through-the-gate)
stopped before its third pair finished. Excluded all its
samples here, including the first pair's 8.8340 ms peak.
Repeat the run on the phone before assessing play.

## A clear path at the perches

January 2. M3 Pro, High, 2034 × 1398. [Two sets](BUILD.md#limestone-over-the-laurel-stair)
of four alternating pairs, [matched cameras and pilot](VALIDATION.md#a-clear-path-at-the-perches).
GPU times in milliseconds.

| On foot | Samples per build | Median before → after | P95 before → after |
| --- | ---: | ---: | ---: |
| First approach | 1,112 | 1.6428 → 1.6467 | 2.1493 → 2.1290 |
| Watch | 464 | 1.3769 → 1.3788 | 1.8885 → 1.9358 |
| Stair | 880 | 1.6120 → 1.6126 | 2.1866 → 2.1825 |
| All | 2,456 | 1.6104 → 1.6121 | 2.1594 → 2.1404 |

Six frames over 3 ms before, four after. The new peak was 4.9458
at 6901, 2.2391 or less on seven repeats. At 7785 one sample
reached 4.6512, the other seven stayed under 1.45. The previous
peak was 4.4180 at 6892. No repeatable stall identified. Peak
Metal 133,152 KiB on both builds.

Timed the actual mesh calls separately with a local `clock()`
probe, four interleaved batches each. At 4 m, 2,700 builds
per batch, median batch averages rose from 3.53–3.54 µs per
perch to 5.65–5.73 µs. At 19 m, 8,200 per batch, 1.13–1.15
to 1.10–1.11 µs. Extra slope samples cost CPU time up close.
Check on the phone before inferring an effect on frame delivery.

## The shepherd in real time

January 2. [Real-time coverage](VALIDATION.md#the-shepherd-in-real-time)
in the isolated 2034 × 1398 simulator, Release `08ec77930e45cea1`,
Metal `8935bdd0bf311fc2`, encoder diagnostics. 8,648 callbacks
over 144.47 seconds of device sampling. 1,746 flight submissions
with matching GPU times. The simulator returned no presentation
timestamps. Actual frame delivery and submission delay remain open.

| Sailback | Samples | P95 draw ms | P95 GPU ms | P95 drawable wait ms |
| --- | ---: | ---: | ---: | ---: |
| Rescue | 426 | 2.595 | 0.845 | 0.053 |
| Ascent | 660 | 2.663 | 0.942 | 0.054 |
| Descent | 660 | 2.832 | 0.872 | 0.054 |
| Climb comparison within ascent | 214 | 2.688 | 0.977 | 0.054 |
| Valley comparison within descent | 650 | 2.836 | 0.872 | 0.054 |

Peak RSS 281.4 MiB. Audio started once with silent output. Zero
queue errors or over-budget gaps. Longest refill interval 21.767 ms,
peak game-thread update 255 µs including a 230 µs wait. Repeat
on both physical displays. Keep each flight separate from field play.

## The mist below the Watch

January 2. Two [alternating sets](BUILD.md#limestone-over-the-laurel-stair)
of four pairs on the M3 Pro. Same 35 markers, High, 2034 × 1398.
Peaks of 133,008 KiB Metal on the climb and 133,120 on the descent
matched on all eight pairs. These are Mac GPU times in milliseconds.

| Window | Samples per side | Median before → after | P95 before → after |
| --- | ---: | ---: | ---: |
| Climb | 1,712 | 1.2811 → 1.2872 | 1.7996 → 1.8597 |
| Descent | 5,200 | 1.3188 → 1.3282 | 1.8923 → 1.9150 |
| Both | 6,912 | 1.3099 → 1.3209 | 1.8741 → 1.9038 |

Pooled maximum 3.8044 → 3.8635. P95 rose in the first set
(1.8778 → 1.9800) and fell in the second (1.8731 → 1.8315).
A separate branch to skip the tint at close range changed median
1.3186 → 1.3201 and P95 1.9500 → 1.9283. Dropped that branch.
[Build identifiers and visual checks](VALIDATION.md#the-mist-below-the-watch).
Measure the same crossing on the Duo before estimating a phone cost.

## The roots of the Watch

January 2. [Four alternating pairs](BUILD.md#limestone-over-the-laurel-stair)
on M3 Pro using the same 35-marker Sailback route, High, 2034 × 1398.
3,456 complete gameplay samples per side. Both builds use Metal
library `5db9ec92a0683a4c`. The [two rejected pairs](VALIDATION.md#before-the-descent)
precede these runs. The project simulator was shut down for this set.

| Mac Metal, GPU ms | Median | P95 | Maximum | Median triangles | Peak Metal KiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| `35441040f47365d8` | 1.3047 | 1.8752 | 4.4168 | 42,960 | 132,720 |
| `0202dce2323c0b32` | 1.3074 | 1.8841 | 4.9069 | 49,907 | 133,120 |

The distant ground now takes one immutable indexed draw per
visible row span. Total retained horizon data went from 4,493 to
4,886 KiB. The largest visible increase was 9,634 horizon triangles
at tick 7386. The close mesh and the schedule of page loads
stayed the same. Three GPU medians rose, one fell. Two P95s rose,
two fell. Measure frame construction, GPU time and queue delay
on both Duo displays before drawing conclusions about cadence.

## Limestone over the Laurel Stair

[Matched flight](gallery/README.md#limestone-over-the-laurel-stair) · [Repeat](BUILD.md#limestone-over-the-laurel-stair) · [Checks](VALIDATION.md#limestone-over-the-laurel-stair)

January 2, M3 Pro, Metal API validation, High with game HUD, 2034 ×
1398 offscreen. Four alternating pairs of climbs and descents, 3,456
frames per build. GPU timestamps in ms. The host reads every frame
back and skips video encoding. These numbers exclude UIKit, touch,
presentation and end-to-end frame time.

| Mac replay / library | Median | P95 | Maximum | Peak reported Metal |
|---|---:|---:|---:|---:|
| `b443cf97a63304db` / `b63a9c36ad71d603` | 1.2664 | 1.8604 | 5.5551 | 132,720 KiB |
| `35441040f47365d8` / `5db9ec92a0683a4c` | 1.3086 | 1.8590 | 4.8030 | 132,720 KiB |

Every pass cost more at the median, by 0.039 to 0.048 ms. Three
P95s rose and one fell. Both medians covered 42,960 triangles.
A first pass applied four stone samples on top of the grass work.
The measured build skips the turf path on exposed rock. A cheaper
two-sample version blurred the wall behind the launch platform.
Repeat on the Duo to measure frame pacing in the steepest turns.

## One buffer per tree row

[How it works](ARCHITECTURE.md#one-buffer-per-tree-row) · [Rerun](BUILD.md#one-buffer-per-tree-row) · [Checks](VALIDATION.md#one-buffer-per-tree-row)

January 2, M3 Pro, same High settings and two routes as
[the Gannet grove](#the-road-to-gannet). `6a996b1e` against
`1a519444ccb00155`. Both used library `b63a9c36ad71d603`.
Four alternating pairs per row, 240 steps per visit. The table
shows the median of run medians and the median of run P95s in ms.

| Scene and shadow pass | Peak Metal, KiB | CPU median / P95 | GPU median / P95 |
|---|---:|---:|---:|
| Friends separate | 129,040 → 127,616 | .735 / .912 → .732 / .807 | 1.509 / 2.098 → 1.499 / 2.020 |
| Keeper separate | 128,752 → 127,312 | .646 / .740 → .660 / .755 | 1.475 / 1.847 → 1.460 / 1.944 |
| Friends layered | 129,040 → 127,616 | .646 / .738 → .656 / .749 | 1.492 / 2.062 → 1.485 / 2.012 |
| Keeper layered | 128,752 → 127,312 | .598 / .688 → .602 / .708 | 1.467 / 1.918 → 1.452 / 1.715 |

The GPU medians moved down slightly. CPU medians moved by up
to .014 ms in either direction. Both tails varied. Each
Friends visit kept the upload size at every step. The keeper
saved 45,288 bytes in a single step with all others unchanged.
The total for 40 rows went from 7,707,312 to 5,799,462 bytes.
Only 24 fit at a time. The opening horizon went from 5,901 to
4,493 KiB.

The first attempt (`af9b7a8a2ffb3e5b`) saved storage but
transferred **6,256,170 extra bytes** in a Friends visit and
**12,642,552** in a keeper visit. The renderer copied 16-bit
indices whenever a span followed an odd number of triangles.
The smaller resident allocation hid that work. After correcting
the alignment test, eight alternating pairs per condition with
`1da302e11369c761` showed the same savings as the final build.

### Cost at launch

An initial unpaired village batch reached the title in 71.62 →
77.29 ms. Paint alone moved from 38.36 to 40.78 ms before the
trees loaded. To measure the change more closely, alternate the
two builds on Friends and the keeper. Use 16 launches of each
save per build. Split evenly between layered and separate shadows
and swap order under each mode. Check every final image against
the earlier clean capture. All 64 launches matched.

| Stage | Earlier | Packed | Median paired difference |
|---|---:|---:|---:|
| Paint to terrain, ms | 23.120 | 24.322 | +1.029 |
| Terrain to ready, ms | 4.459 | 4.285 | −.138 |
| Ready to title, ms | 5.576 | 5.482 | −.154 |
| Metal setup through title, ms | 71.46 | 71.97 | +.266 |

Columns two and three are medians across launches. The last
column takes differences within each pair first. At the terrain
sample the median footprint fell from 200,480 to 199,216 KiB.
At the title median peak RSS fell from 149,104 to 147,856 KiB.
Allow for the extra work when building the opening panorama.
Repeat on the phone. The intermittent command failures remain
a separate investigation.

## The road to Gannet

[Validation](VALIDATION.md#the-road-to-gannet) · [Paired views](gallery/README.md#the-road-to-gannet) · [Repeat the comparison](BUILD.md#the-road-to-gannet)

January 2, M3 Pro, High, 2034 × 1398 offscreen. Same two saves
and 240-step route as [the shadow comparison](#shadows-at-the-tree-line).
Reference `48361318` against host `c06fe9f7aaf8d9be` and library
`b63a9c36ad71d603`. Bounded shadows throughout. Each row shows the
median of six run medians and of their P95s in milliseconds.
Alternate the earlier and current build at every pair.

| Scene and shadow pass | Peak main triangles | CPU median / P95 | GPU median / P95 |
|---|---:|---:|---:|
| Friends separate | 65,764 → 79,897 | .697 / .747 → .696 / .807 | 1.449 / 1.607 → 1.495 / 2.059 |
| Keeper separate | 69,751 → 94,394 | .651 / .699 → .642 / .697 | 1.423 / 1.832 → 1.469 / 1.936 |
| Friends layered | 65,764 → 79,897 | .645 / .688 → .646 / .701 | 1.443 / 2.006 → 1.488 / 1.644 |
| Keeper layered | 69,751 → 94,394 | .603 / .643 → .594 / .635 | 1.417 / 1.886 → 1.463 / 2.029 |

The GPU medians grew by .045–.046 ms. Three of four tails
rose. Peak Metal grew from 125,616 to 129,040 KiB with Friends
and 125,104 to 128,752 KiB with the keeper. The initial horizon
itself went from 1,904 to 5,901 KiB. The new shapes cost memory
even as the packed field drops from 433,858 to 392,996 vertices
(190,055 → 191,768 triangles, 24,696 source corners left).
Look for repeated corners in the distant rows. Check both costs
again on the phone.

### Windmere at the packing limit

The first pass through every district failed at Windmere, piece
126. It needed 229,482 packed vertices in a 229,376-vertex slot.
The survey had only used 296,073 of 327,680 source corners.
Adjacent faces kept their own shades and many shared only a point.
Painting corners by height and position brought the same face
packer under the limit. Sharing those corners reduced the transfer
further. The district before the art change used 216,315 vertices.

| Packing on the new mesh | Host | Vertices | Median / P95 ms |
|---|---|---:|---:|
| Previous edge for panels | `7e3c605a64390b3e` | 219,050 | .250 / .336 |
| Search the window throughout | `f5ce41334d19d57c` | 166,702 | .567 / .683 |
| Search for leaves, keep ordinary panels | `97abcb24db51eb72` | 170,893 | .401 / .500 |

Use the last row. Relative to the first it saves 770,512 bytes
at a cost of .151 ms for the full district. The full search costs
another .166 ms to save just 67,056 more bytes. All three packed
the same 296,709 input corners. The Windmere image matched in all
three. Each variant ran 72 loads over six launches in all six
orders. Sum packing time across pieces. This excludes drawing
and the audit that reads every indexed corner back. The shipping
path still spreads the load over multiple frames.

## Shadows at the tree line

[Depth audit](VALIDATION.md#shadows-at-the-tree-line) · [Run it](BUILD.md#shadows-at-the-tree-line)

M3 Pro, macOS 27.4, High, 2034 × 1398 offscreen, API validation
and command diagnostics. Host `6786bb09c8264673`, Metal library
`0d8ea3d8e9a7893c`. Each row covers 12 alternating process pairs
starting from the same earned save. Both sides use the same binary.
The reference keeps every shadow draw. The candidate skips terrain
that cannot reach a layer. Continue directly, take 240 steps as
the game loads the pages, then save one picture. All 48 final images
matched their reference in RGB. Tick, camera, scene triangles, main
draws and upload bytes agreed on all 11,520 pairs of steps.

Each timing in ms is the median of the 12 individual run medians
or P95s. CPU covers frame construction before presentation. GPU
uses Metal command timestamps. Draws and shadow triangles are
totals for one 240-step visit.

| Visit and mode | Shadow draws | Shadow triangles | CPU median / P95 | GPU median / P95 |
|---|---:|---:|---:|---:|
| Friends separate | 25,892 → 11,294 | 29,655,344 → 22,233,661 | .772 / .820 → .697 / .755 | 1.452 / 1.930 → 1.448 / 1.524 |
| Keeper separate | 23,586 → 12,570 | 33,010,592 → 23,274,800 | .719 / .762 → .653 / .703 | 1.425 / 1.721 → 1.421 / 1.988 |
| Friends layered | 12,946 → 6,487 | 29,655,344 → 23,500,300 | .679 / .738 → .645 / .704 | 1.445 / 1.896 → 1.443 / 2.013 |
| Keeper layered | 11,793 → 8,205 | 33,010,592 → 27,053,120 | .625 / .669 → .606 / .650 | 1.418 / 1.972 → 1.417 / 1.961 |

Median CPU time fell in 48 of 48 pairs. Peak reported Metal
allocation per scene held at 125,616 KiB for Friends and 125,104
for the keeper. Median GPU shifts were under .005 ms in either
direction across the four rows. The separate keeper GPU P95 rose
in 10 of 12 pairs. Friends went the other way in 10 of 12.
The layered path had five and six lower GPU P95s respectively for
Friends and the keeper. No consistent gain in GPU tails.

An earlier run of four pairs per condition used host
`eeeb9574f57fd23d` and 60 steps after a photo at refill. All
64 photo pairs matched. The Friends separate GPU P95 went
2.120 → 2.742 ms. Frames above 2.2 ms clustered in steps 1–6.
Removing that photo and forced reload gave 1.886 → 2.028 over
240 steps in the first four new pairs. The twelve-pair repeat
above had the opposite result. Even without intermediate photos,
five layered visits and three separate visits exceeded 2.2 ms
after step 10. One bounded keeper visit had 46 such frames in
a row, steps 195–240. The photo alone cannot explain the spread.
Keep the outliers. Repeat in gameplay on the phone before drawing
conclusions about display pacing, thermal cost or device memory.

## Talla's table

[Film and still](gallery/README.md#tallas-table) · [Tests](VALIDATION.md#tallas-table)

Mac Metal, High, API validation and encoder diagnostics, 960 × 660
offscreen. The same commands and view passed through the two
replay programs. Each comparison used four pairs. The previous build
ran first in pairs one and three. Timing columns show the median of
the four per-run medians or P95s in milliseconds.

| Route, grip and sampling rate | Frames per run | Peak triangles | GPU median | GPU P95 |
|---|---:|---:|---:|---:|
| Crumb, left 60 Hz | 106 | 24,216 → 28,981 | 2.158 → 2.204 | 2.515 → 2.552 |
| Crumb, right 30 Hz | 53 | 24,224 → 28,987 | 2.168 → 2.221 | 2.558 → 2.562 |
| Footbath, left 60 Hz | 179 | 63,263 → 63,263 | 2.393 → 2.497 | 2.744 → 2.896 |

One unpaired right-grip run went from 1.192 to 2.209 ms.
Individual medians in the repeated pairs ranged from 1.466 to
2.178 before and 2.215 to 2.227 after on that view. A single
comparison can overstate the cost. The largest sample at the
spring went from 5.675 to 5.778 ms.

The left-grip kitchen added 4,763 to 4,765 triangles per frame
including up to ten steam sprites. Shadow geometry peaked at
47,488 → 56,978 triangles. The spring gave back up to 190
triangles, drew up to 27 sprites and kept the same peak shadow
count of 125,538. Reported peak Metal allocations for
`opendoors` rose by 176 KiB, from 102,112 to 102,288 KiB.
`emberfall` stayed at 111,984 KiB.
The depth composite and extra shadow work need a device trace.
The sampling rates above describe the replay clock.

## Maps before the hills

[Validation and failures](VALIDATION.md#maps-before-the-hills) · [Run the comparison](BUILD.md#maps-before-the-hills)

On the M3 Pro, maps, type, portraits and materials held **30,757,456
bytes** in temporary texture sources across 12 blits. They previously
remained in the same command as the first 88 terrain draws. Sending
the transfers just before the CPU prepares the landscape preserves
private textures, their mip levels and all 82,599 startup triangles.
The 12,949,472 geometry and stream bytes still travel in full.
A separate experiment limiting the command queue to four outstanding
buffers left the median footprint after warmup at 297,504 KiB in
both groups of 12. That experiment was removed.

Mac Metal, arm64, macOS 27.4, API validation and encoder reports,
separate shadow passes, tile presentation depth, High, 640 × 480
offscreen. Compared the same White Spine, Hop Hill, night post and
Friends travelers. Each had 18 pairs with alternating order, 72
pairs in all. The original instrumented checker was
`03e7d590f26dff07`, the new one `e23d6fe6154acef2`. Both used
`deae1419abb969c0` shaders. Each launch used a fresh process and
save directory. All 144 final frames matched the appropriate earlier
reference. The earlier instrumented build measured three boundaries.
The fourth sample in the new build also includes an earlier reading
before committing the texture copies.

| Measure, median unless noted | Earlier | Maps first |
|---|---:|---:|
| Largest reported Metal total at startup submission, KiB | 108,208 | 78,112 |
| Physical footprint after warmup, KiB | 297,520 | 267,280 |
| Physical footprint at title, KiB | 295,616 | 295,584 |
| Peak resident through title, KiB | 158,728 | 145,512 |
| Summed startup GPU execution, ms | 4.819 | 1.971 |
| Elapsed to terrain ready, ms | 67.862 | 64.673 |
| Elapsed to first title frame, ms | 73.328 | 70.378 |
| P95 elapsed to first title frame, ms | 77.959 | 75.873 |

Elapsed time starts at renderer initialization and ends after
the relevant command completes. The GPU sum covers texture transfer
and terrain, excluding title rendering. Peak resident fell in all
72 pairs. The first title completed sooner in 62. Peak allocation
at submission excludes reservations in between samples. Keep
footprint, RSS and Metal readings separate. The footprint advantage
was gone by the title. These are startup measurements without a
drawable. The earlier [failure history](VALIDATION.md#maps-before-the-hills)
includes later commands too. We have no evidence of a change in
physical phone performance, lifetime peak or fault rate yet.

## The Sleepy Paw

[Matched frames](gallery/README.md#the-sleepy-paw) ·
[Verification](VALIDATION.md#the-sleepy-paw)

Mac Metal validation on, High, 960 × 660, 678 × 466 point canvas,
60 Hz input to the host. Three runs per view and binary, ordered
old, new, new, old, old, new. Each used 421 samples of the same
`opendoors` traveler from pose 70 to 490 before adoption. The
earlier checker at `3d913161` plus the recording harness
(`9f7b015c099772c6`) used the context action. The new checker
(`bd2bb106bb5ed873`) tapped the visible feathers. Both used
`deae1419abb969c0` shaders. The player stood at (−1.609, −1.909)
with yaw −2.862 and pitch 0.53. The third-person camera adjustment
is part of the change. Use first person for the fixed lens.

| View and build | Peak triangles | Peak draws | Median GPU ms | Run P95 GPU ms | Worst GPU ms |
|---|---:|---:|---:|---|---:|
| Behind, earlier | 37,155 | 8 | 0.642 | 1.059, 1.045, 0.911 | 2.819 |
| Behind, new | 44,605 | 8 | 0.703 | 1.428, 2.667, 1.177 | 4.906 |
| First person, earlier | 12,287 | 5 | 0.636 | 1.286, 0.913, 1.287 | 2.792 |
| First person, new | 25,264 | 6 | 0.661 | 1.344, 1.115, 1.058 | 2.429 |

The median column uses the middle of three run medians. Peak
reported allocations went from 97,504 to 97,776 KiB. The 272 KiB
increase is for the scene as a whole. Every frame was read back, with
the stream sent to the null device. During separate captures with a
video encoder the new third-person run reached 5.224 ms and a median
of 2.643 ms. Keep capture load separate. The third-person tail
varied appreciably even without encoding. Recheck the shoulder,
the close mesh switch, memory and presentation on the Duo. These
figures do not measure phone battery use, CPU cost or displayed rate.

## Six hiding places

[Watch the change](gallery/README.md#six-hiding-places) · [Checks](VALIDATION.md#six-hiding-places)

Matched 60 Hz motion exports at 960 × 660, High Mac Metal, movement
on the right. Peak displacement is one frame to the next. The reply
column covers opening and closing. Timings use only play frames and
include Metal validation. Values run from `19193ebd63100bbd` to
`169bf7a55cc97c19`.

| Approach | Largest play step, m | Largest pitch step, rad | Reply step, m | Peak triangles in play | Median GPU ms |
| --- | --- | --- | --- | --- | --- |
| Shadow | 1.2519 → 0.2769 | .2588 → .0579 | .5264 → .0029 | 24,819 → 35,371 | 2.235 → 2.100 |
| Humbug | .2529 → .3124 | .0400 → .0442 | .9212 → .0031 | 43,394 → 43,376 | 2.245 → 2.107 |
| Upstairs | .1787 → .1588 | 0 → .0013 | .9212 → .0020 | 35,486 → 35,471 | 2.555 → 2.388 |

The Sugar Mouse trades some turn speed for a view of the jar. In
Tor's room the revised camera reaches 28,258 moving triangles
at tick 3613. The static room remains at 6,827. Recheck these
views on hardware before inferring a cost or speedup. There are
only 73 or 74 play frames per sample. The final shoulder and
roof tests use the existing camera and room fixtures without
making any new render targets.

## The Sugar Mouse

[Pictures](gallery/README.md#the-sugar-mouse) · [Checks](VALIDATION.md#the-sugar-mouse)

Same 8,166-step recording in both builds. Mac Metal, validation,
High, 1152 × 792, no HUD, 42 warm samples per picture. First
`499542ce` art (`6f860539bd6cc8d4`) then new (`19193ebd63100bbd`),
then repeat in reverse. Same shader `deae1419abb969c0`.
Measurements in ms. Compare before and after within each pair.

| View | Order | Median CPU | Median GPU | P95 GPU | Triangles |
|---|---|---:|---:|---:|---:|
| Inside at tick 238 | Original first | 0.158 → 0.161 | 0.805 → 0.818 | 0.836 → 0.880 | 40,625 → 43,298 |
| Inside at tick 238 | New first | 0.163 → 0.167 | 0.806 → 0.809 | 0.834 → 0.866 | 40,625 → 43,298 |
| Facing the way out | Original first | 0.178 → 0.164 | 0.793 → 0.789 | 0.835 → 0.836 | 40,334 → 43,112 |
| Facing the way out | New first | 0.166 → 0.181 | 0.793 → 0.794 | 0.857 → 0.834 | 40,334 → 43,112 |

Peak reported Metal use over the route rose from 106,544 to
106,688 KiB. The shop is part of one cached mesh, so its triangles
still count on the way out. The identical street view before entry
varied from 0.763 to 1.062 ms median GPU across the four launches.
Small differences at the counter need a hardware repeat. These are
warm offscreen pictures. Time cold entry and presentation separately.

The 2034 × 1398 Scout check showed the following cache cost in bytes.
The first pass retained the mesh at the expense of the floor field and
local light blockers. The revision shortened the jar profiles, used
six faces on the narrow cordial bottles and removed hidden interior
caps in the candy trays. Kept the 720,896 byte limit.

| Shop | Mesh plus maps | Floor | Blockers |
|---|---:|---:|---:|
| Original | 538,292 | 18,432 | 2,304 |
| Rejected | 719,746 | 2,304 | 256 |
| Reviewed | 691,120 | 18,432 | 2,304 |

The same arrival took seven draws, 41,529 → 44,202 triangles,
130,280 → 125,240 dynamic bytes. Humbug sleeps curled up in this
view. Recheck the stream cost as the six kittens change.

## A half hour in the workshop campaign

January 2, 02:54:27 UTC. Physical Duo cover, iOS 27.4, 678 × 466 pt,
594 × 432 safe, 2034 × 1398, High. Signed measurement
`0db656fa0a83fa40` ran the [earned workshop trip](BUILD.md#real-time-campaign-measurement)
with the West Yard changes. This build still rebuilt all controls on
changes of reach. It paid out once in 111,916 simulation steps over
1,865.33 s. That is a continuous 31 min 5 s journey including menus
and the pause inside a round. Only the last portion repeats the drills.
All 375 thermal samples nominal, Low Power off, battery full on USB,
brightness 35–50%. Condition file copies stopped after tick 70,983.
This cannot estimate battery life.

| Displayed within each activity | Target Hz | Intervals | Displayed/s | P99 ms | Gaps over 1.5 periods | Longest ms |
|---|---:|---:|---:|---:|---:|---:|
| Normal play | 120 | 169,236 | 119.32 | 8.335 | 906 | 37.503 |
| Inspection walk | 120 | 7,338 | 119.99 | 8.335 | 0 | 8.335 |
| Loose hammer | 120 | 10,095 | 119.99 | 8.335 | 0 | 8.335 |
| Result cards | 60 | 1,781 | 60.00 | 16.669 | 0 | 16.669 |

205,309 callbacks, 205,289 timestamps, 12 zero and eight unreported.
110.07 displayed/s including all pages. At requested 120 Hz,
169,540 play submissions had a median delay of 16.75 ms, p95 16.87,
p99 16.96. No physical finger timing. Inspection and fight p95 GPU
times were 6.647 and 6.649 ms, drawable waits 0.525 and 0.541 ms.
The cards stepped down to 60 Hz with p95 GPU 8.417 ms.
One audio start, no queue errors or refill overruns, longest active
refill 21.622 ms. Output enabled. Listening is still open.

| Simulation ticks | Play intervals | Displayed/s | P95 GPU ms | Peak RSS MiB | Peak Metal MiB |
|---|---:|---:|---:|---:|---:|
| 1–18,000 | 28,967 | 119.67 | 6.429 | 159.3 | 152.0 |
| 18,001–36,000 | 30,892 | 119.73 | 6.354 | 165.8 | 157.3 |
| 36,001–54,000 | 35,242 | 119.64 | 6.336 | 170.8 | 157.2 |
| 54,001–72,000 | 32,153 | 119.12 | 6.416 | 176.3 | 158.1 |
| 72,001–90,000 | 25,248 | 118.76 | 6.594 | 183.4 | 161.0 |
| 90,001–108,000 | 12,239 | 118.46 | 6.538 | 185.5 | 161.1 |
| 108,001–111,916 | 4,490 | 118.88 | 6.593 | 187.7 | 160.7 |

These windows exclude intervals across their boundaries and workshop
pages. The route and number of interactions vary. Of 349 play intervals
longer than 2.5 periods, 335 followed [a hand caption change](#within-reach).
There were 587 measured pairs after changes, with p95 33.336 ms against
8.334 for other play. All three 37.503 ms peaks were in Blackroot.
Higher interaction density can lower the window average. Check equivalent
sections before attributing the difference to time or heat.

### The cost of reading commands

The recorded commands and expected outcomes form a large constant
array inside measurement builds. The first and last four pairs of
repeated inspections and catches had median resident memory of 184.56
and 185.67 MiB. Peak reported Metal allocation held at 160.70 MiB
in both groups. For the continuous West Yard section the 325 independent
VM samples from ticks 98,771 to 109,483 show the following changes.

| KiB | Resident | External | Internal | Compressed | Footprint | Metal |
|---|---:|---:|---:|---:|---:|---:|
| Last minus first | +1,840 | +1,792 | +48 | 0 | −3,264 | 0 |

The [command span](ARCHITECTURE.md#timed-campaign-measurements)
grew by exactly 1,792 KiB. All 324 external deltas matched, including
the 112 increases of 16 KiB. The timing and size implicate paging in
the recording. This does not identify individual resident pages or
rule out unrelated growth. The 48 KiB internal step needs a repeat.
Use [the original build sizes](BUILD.md#real-time-campaign-measurement)
to reproduce the calculation.

Across the entire journey the series is different. Of 3,422 samples,
external memory rose 42,320 KiB while the command span rose 18,784 KiB.
Peak RSS 187.67 MiB at tick 111,892, peak physical footprint 236.84 MiB
at tick 62, peak Metal 161.11 MiB at tick 90,365. On the largest RSS
step, ticks 87,262–87,293 into Bellbough, internal memory rose 4.13 MiB,
external held steady and Metal rose 2.00 MiB. Compare this crossing
separately from the repeated workshop and the [Choir](#the-return-to-the-choir).

## Within reach

[Run the comparison](BUILD.md#real-time-campaign-measurement) · [Touch checks](VALIDATION.md#within-reach)

On January 2 the same physical cover repeated [Dot's route](#dots-four-hollows-on-the-cover).
Both recordings used High, 678 × 466 pt, 594 × 432 safe, 2034 × 1398
and requested 120 Hz in play. Signed measurement `298646a11b572419`
began at 02:33 UTC. USB power, 95% to full, brightness 35–50%, Low
Power off. All 252 readings were nominal across 1,250.42 seconds.
No condition file copies after tick 59,602. The original route ran
unplugged at a different brightness.

142,408 callbacks, 142,399 drawable times, one zero, eight
unreported. 113.90 displayed/s including menus. Gameplay submission
delay median 16.78 ms, p95 16.88, p99 16.96. Gameplay p95 GPU 6.144 ms.
Peak resident 171.9 MiB, peak reported Metal 154.4 MiB. Of 2,374 VM
samples the first and last had 70.16 and 101.58 MiB external, 90.50 and
67.75 internal. The mapped command table and file residency complicate
RSS comparisons. One audio start, zero queue errors, longest active
refill interval 21.335 ms. Speaker quality needs listening.

Both command tables matched the host byte for byte and the game
completed all 75,022 steps. At 67,996 gameplay ticks sampled by both
runs, area, XP, coins, health, weapon, Dot's book, thanks, latch and
stun agreed. Each run had 423 changes between Action and Use on
consecutive play submissions. The table counts displayed intervals
within visits, grouped by whether the earlier submission changed that
caption. Some changes fall on visit boundaries or lack a measured pair.
Long means over 2.5 requested periods (20.833 ms at 120 Hz).

| Signed measurement | Intervals | Displayed/s | After change, long / pairs | Other long | P95 after change / other, ms |
|---|---:|---:|---:|---:|---:|
| `6f43412bc5dc5852` | 135,187 | 119.29 | 301 / 414 | 5 | 25.003 / 8.335 |
| `298646a11b572419` | 135,285 | 119.36 | 271 / 418 | 5 | 25.002 / 8.334 |
| `35bf29c5da1df2cf` | 135,799 | 119.82 | 28 / 423 | 5 | 20.835 / 8.335 |

Both 37.503 ms peaks came in Blackroot. In the second run, frame 6,824
offered a site at tick 3,451. Frame 6,825 had a 22.998 ms target
interval, 0.398 ms draw, 0.015 ms drawable wait, 5.442 ms GPU and
37.938 ms submission delay. Across the 418 pairs after a caption change,
[estimated P95 host entry spacing](ARCHITECTURE.md#reading-the-frame-clock)
was 32.382 ms against 8.638 elsewhere. The display target interval was
previously labeled callback interval in reports. Neither is finger latency.

`refreshControls` scheduled a full rebuild after submission whenever
the caption changed. The hand's location, symbol and action all stayed
the same. On the [third trip](VALIDATION.md#three-trips-on-the-cover),
`e5f85ec2` updated just the hand. The two Blackroot peaks each fell to
12.501 ms. Intervals over 1.5 periods fell from 739 to 252, those over
2.5 from 276 to 33. P95 host entry spacing after caption changes fell
from 32.382 to 24.988 ms and submission spacing from 24.888 to 18.608 ms.

| Long / measured pairs | Caption only | Area and caption | Area only |
|---|---:|---:|---:|
| January 1 | 279 / 371 | 22 / 43 | 3 / 3 |
| January 2 before | 253 / 375 | 18 / 43 | 3 / 3 |
| January 2 after | 0 / 380 | 28 / 43 | 3 / 3 |

On 411 changes matched across all three trips by tick, area and reach,
median spacing was 20.835, 20.835 and 8.334 ms respectively. The third
trip changed power state at tick 27,552. Of 141 matched intervals before
that tick, 56, 51 and 6 ran long. Of the other 270, 245, 218 and 22 ran
long. All three recordings share the same command table. On 68,070
gameplay ticks sampled by both January 2 runs, all nine fields above
matched. These are scripted steps. Actual touch latency remains open.

The third trip peaked at 12.502 ms on a caption change within a single
area. Of 33 remaining long pairs, 31 began on the first submission
in a different area, including three returns to the March without a
caption change. The other two began in Bellbough at ticks 32,132 and
44,357. No frame ending a long interval took a whole period to draw,
one took longer on the GPU. Investigate the area transition separately
from work inside a visit.

The cover held the same settings on the repeat at 03:26:06 UTC.
All 252 readings nominal, Low Power off, brightness 35–50%. Power
reported full for 92 readings then unplugged for 160, battery at
100% throughout. No battery-life inference. Last live copy at tick
56,006. 142,923 callbacks, 142,904 positive timestamps, 11 zero, eight
unreported. 114.30 displayed/s including menus. Of 135,978 timed
120 Hz play submissions, delay median 16.77 ms, p95 16.89, p99 16.94.
P95 GPU held at 6.144 ms, drawable wait went from 7.702 to 7.683 ms.
Both runs peaked at 103,599 triangles and 998,026 upload bytes in
120 Hz play. Repeat peaks in MiB were 171.34 resident, 226.03 footprint
and 154.39 reported Metal.

### Two gaps in Bellbough

On the January 2 repeat after the hand change, two intervals over
2.5 periods started within the same area and with the same caption.
The table uses linked submission IDs and the two adjacent display
targets. Times in ms.

| First frame | Tick | Shown interval | Estimated host spacing | Estimated submission spacing | Delay before → after | Later GPU |
|---:|---:|---:|---:|---:|---:|---:|
| 60,153 | 32,132 | 33.335 | 33.338 | 33.272 | 16.703 → 16.766 | 5.927 |
| 84,100 | 44,357 | 20.835 | 8.353 | 8.313 | 16.619 → 29.141 | 5.366 |

The first gap spans a 33.336 ms display target interval. The second
had a normal target interval and an increase in time from submission
to display. Frame 84,103 then waited 20.222 ms for its drawable. The
wait came after the delayed pair. Check scheduling before host entry
for the former, and the queue through presentation for the latter.
Neither earlier recording exceeded 8.335 ms in either five-tick
window centered on those ticks. A cause has yet to be established.

## A refill at tick 107

The [repeat](#within-reach) failed the continuous audio check. The
active refill interval reached 37.208 ms against a 34.829 ms buffer
budget. Frame 148 in the field, tick 107, reported an audio update of
9.245 ms in a 9.468 ms step. The update includes the wait for the
serial queue. The enqueue counter went from 32,512 to 33,024 samples
between frames 147 and 148. The reported mix peak then was 0.266 ms,
and 0.876 ms for the full trip. The I/O interval was 10 ms. No route
change, interruption, restart or queue error was recorded.

One start, one long refill, 27,564,288 samples enqueued. Longest
unchanged count across frame observations was 33.336 ms, with a change
at 50.004 ms from that first reading. This measures different boundaries
from callback starts. Separate serial wait, game update, mix and enqueue
before assigning cause. Check speaker output independently. The trace
cannot establish an audible dropout or link the warning to the earlier
[1.867-second pause](#a-pause-in-the-queue).

Reread both original files. The table measures the first change in
cumulative enqueued stereo pairs seen after each warning became visible
to the game. It uses display targets. Keep the observation separate
from the duration of the late refill itself.

| Recording | Warning frame | Pairs | Next change | More pairs | Target time ms | Queue starts |
|---|---:|---:|---:|---:|---:|---:|
| Weapon lesson | 8,818 | 1,678,080 | 8,929 | 768 | 1,866.816 | 1 → 2 |
| Dot's repeat | 148 | 33,024 | 150 | 512 | 16.668 | 1 → 1 |

Only the lesson crossed the watchdog threshold. Neither recording
has [separate serial timings](BUILD.md#reading-a-refill-interval).
Keep both for comparison with a new physical sample.

## Under the hammer

[Two visits](gallery/README.md#under-the-hammer) on the Mac Metal host.
Both runs use 678 × 466 points with an 84-point left and 34-point bottom
inset, High, 960 × 660, validation and readback. The table includes
all 720 frames at 60 Hz. The middle column of measurements isolates
the interface and camera. The [motion film](gallery/under-the-hammer.mp4)
pairs that pass with the last.

| Host readings | Original | New view | New view and motion |
|---|---:|---:|---:|
| Draws | 5 | 5 | 5 |
| Triangles, median / peak | 7,285 / 7,587 | 7,287.5 / 7,587 | 7,285 / 7,587 |
| Reported Metal KiB | 97,360 | 97,360 | 97,360 |
| GPU median / P95 ms | 2.132 / 2.734 | 2.148 / 2.810 | 2.143 / 2.599 |

The moving shot uses the existing broadhead. Only a release needs the
second skeleton calculation. A single comparison cannot resolve small
differences in GPU time. [Checks and limits](VALIDATION.md#under-the-hammer).

## From the string

The [range film](gallery/README.md#from-the-string) compares two Mac
host draws of the same four trials. All 480 pairs at 60 Hz agree in
frame, pose time, choice, tick, pull and time of flight. Figures
include the world behind the range and Metal validation. Capture streams
use readback. Timings here cannot establish physical latency or energy.

| Host at 960 × 660 | Before | After |
|---|---:|---:|
| Draws each frame | 70 | 70 |
| Triangles median / max | 69,793 / 69,812 | 69,952 / 69,986 |
| Reported Metal KiB | 98,816 | 98,816 |
| GPU median / P95 ms | 2.304 / 3.043 | 2.302 / 3.106 |

The extra detail cost 159 triangles at the median. The small timing
difference needs repeat measurements on the device. Fast cadence
applies during draw and flight. At rest, full draw or after arrival
the trial uses the normal menu ceiling.

## Glaze and fire

Matched two-second lamp sequences on Mac Metal at 960 × 660, High,
with validation and offline readback. Each 60 Hz pair held all 120
poses, selections, flash times, borrower bits, draw counts, triangle
counts, shadow counts and reported allocation. The peaks were 31
draws, 23,459 triangles, 46,408 shadow triangles and 100,288 KiB
in all four runs.

| Clock | GPU ms median / p95 at `574d148d` | GPU ms median / p95 with the new glaze |
|---|---|---|
| 23:00, isolated copy | 1.471 / 2.077 | 1.485 / 2.018 |
| 11:06, earned visit | 1.477 / 2.079 | 1.496 / 1.790 |

A single short sample per condition cannot establish a speed change.
The cottage loses a separate loop over the lamps. Directional light
on enamel costs extra work in the world pass. Measure on both Duo
displays before drawing conclusions about refresh or thermals.

## The coast and the pass

[Cold arrival film](gallery/README.md#the-coast-and-the-pass) · [Reproduce](BUILD.md#the-coast-and-the-pass)

On the Mac, the shared terrain slot used to leave the Salt Reach on
its 64² tail for up to 49 draws in this test. Additional residency
alone raised allocation. Storing terrain in its original 16-bit format
more than recovered the difference. All measurements below are Metal
allocations in KiB, including other scene resources.

| High, 800 × 550, same warmups | Earlier `ca4fb353` | Both resident, RGBA8 | Both resident, B5G6R5 |
|---|---:|---:|---:|
| Kettle | 109,152 | 110,480 | 101,568 |
| Following Watch | 111,360 | 112,688 | 103,776 |
| Return to Kettle | 110,720 | 112,048 | 103,136 |

Each column follows Kettle → Watch → Kettle in a single host process.
The two outer textures now load 661 KiB more paint at startup. The
full native change saved 7,584 KiB of Metal allocation on each leg.
The simulator pays for both resident expanded textures. Measure that
path independently. Across four separate cold-entry reference launches
per format the first command used 108,208 KiB packed versus 117,120 KiB
expanded. The second used 92,976 versus 101,888. No phone measurements.

A second comparison alternated formats over Kettle, Watch, Detour and
Footprints. Use the marks in `tools/ios/terrain.py`, 128 repetitions
and stability checks without residency logging or frame export. Discard
30 measured samples after the ten warmups. That leaves 98 observations
in each of 14 matched play views per run. One non-play view contributes
only to the picture check. Metal validation on, synchronous host draws,
times below in ms, median / P95.

| Run | Submission | Through drain | GPU | Peak KiB in retained samples |
|---|---:|---:|---:|---:|
| Packed 1 | 0.641 / 2.237 | 1.362 / 3.363 | 0.375 / 0.518 | 108,656 |
| Expanded 1 | 0.641 / 1.981 | 1.350 / 3.186 | 0.377 / 0.515 | 119,616 |
| Expanded 2 | 0.641 / 1.985 | 1.364 / 3.200 | 0.377 / 0.509 | 119,616 |
| Packed 2 | 0.639 / 2.012 | 1.363 / 3.211 | 0.375 / 0.513 | 108,656 |

The largest increase was the CPU tail on the first packed pass.
GPU medians were close. The evidence supports lower memory use and
stable paint, with no conclusion about sustained frame rate or power.

## A House with Legs

[Matched movie](gallery/README.md#a-house-with-legs) from Apple Silicon
host Metal readbacks. High, 960 × 660, diagnostics and validation on.
One run per sample, original `bafc898d` then two sizes of retained
figures, articulated legs and lamp. At 60 Hz the reported GPU times
in ms were

| View | Frames per build | Median before → after | P95 before → after | Peak triangles before → after |
|---|---:|---:|---:|---:|
| Bank and sketch | 470 | 1.599 → 1.603 | 2.223 → 2.269 | 55,480 → 55,480 |
| Three exchanges | 450 | 1.295 → 1.419 | 1.984 → 2.100 | 12,792 → 23,806 |
| Lamp at 11:06 | 120 | 1.255 → 1.481 | 2.011 → 1.968 | 12,573 → 23,459 |
| Lamp at 23:00 | 120 | 1.245 → 1.469 | 1.944 → 2.131 | 12,573 → 23,459 |

On the boat, trade draws rose from 29 to 30 and peak shadow triangles
from 24,898 to 46,902. Reported Metal allocation peaked at 107,872
then 108,128 KiB. With the lamp the new peak was 31 draws and
107,872 KiB. The 30 and 120 Hz runs had median trade costs of 1.420
and 1.421 ms after the change, up from 1.296 ms in both series.
The bank keeps the original rig at distance. Check that transition
and the extra shadow geometry on the Duo. The phone hasn't run this build. The samples include
a synchronous capture path and don't establish playable frame rate.

## The washing line

Repeated the [eight board views](BUILD.md#the-washing-line) on
`9b1add4d` and the new panels in the same 181-journey order.
Ticks, page, area, focus, dimensions, shadow geometry and draw
counts match. At 800 × 550 the two answer panels use 480 and
568 fewer triangles. The largest increase is 28 on the Warden
screen. The same eight new PNGs matched byte for byte on a
three-route repeat. That shorter run used three fewer resident
draws and six fewer shadow draws in the village. Compare counts
only between runs with matching history.

The short run supplied 64 warmed samples with Metal validation.
Median encode was 0.740 ms, elapsed through drain 1.599 ms and
GPU 0.519 ms. Peak GPU was 0.824 ms and reported Metal allocation
peaked at 119,744 KiB. No prior timing sample or physical estimate.

## The back of the crown

The same 96 Mac Metal readbacks on the [cover layout](BUILD.md#the-back-of-the-crown)
used High at 1356 × 932. Both issued three draws and 7,372 shadow
triangles at 113,968 KiB reported Metal allocation. Main-pass triangles
went from 4,160 to 4,164 before the clue and 4,118 afterward with
the changed caption. GPU median and P95 were 2.282 / 3.092 ms
before and 2.300 / 3.118 ms afterward. Single observations with
Metal validation, offscreen readback and no display. A 189-point
stroke from rest now reaches the reverse face within one pass.
The physical distance a thumb can travel comfortably still needs a
device check.

## The first submission

Arm64 Mac, macOS 27.4, High, Metal API validation, separate shadow
passes. The table records Metal's allocated KiB at submission. The
first column of measurements includes uploads and warmup. The second
includes the 640 × 480 title. Hashes identify local host binaries.

| Arrangement | Host check SHA-256 prefix | Initial KiB | Title KiB | Initial render passes |
|---|---|---:|---:|---:|
| Full99, earlier 480 × 360 survey target | `3e45186f8edec69f` | 118592 | 102064 | 4 |
| Tiny99, viewport-sized 32 × 24 | `1899fc249bc1b3eb` | 117024 | 100496 | 4 |
| Late99, defer the display target too | `ac1b860c7ff88958` | 115728 | 100496 | 4 |
| Lane99, side by side | `331d885618a59537` | 115824 | 100592 | 1 |
| Stack99 and Earlier99, vertical rows | `34b6c0d5b3e18a6b` | 115792 | 100560 | 1 |

Keep the vertical arrangement. It uses 64 KiB more than the smallest
four-pass version on this Mac and saves three encoder starts. Against
Full99 that saves **2,800 KiB** on the first command and **1,504 KiB**
on the second. Every arrangement submitted 12 blits, 12,949,472 stream
bytes, 88 draws, 82,599 triangles and survey mask `f`. The first
command's GPU median over four reference launches varied from
4.68 to 5.26 ms on the final binary alone. No speed claim follows.
[Launch and recovery evidence](VALIDATION.md#the-first-submission)
covers readbacks. Measure startup separately on each physical display.

## Four ways back

Mac Metal host, High, 960 × 660. Compared `Lintel98` at `f6ae1e41`
with `Cast98` using the same 60 Hz excerpts from Dot’s Book. Rows count
frames inside the hollow. Each column shows the old and new median.
The last column is the largest upload to the geometry shelf in one
frame on the new build.

| Approach | Frames | Triangles | Shadow triangles | GPU ms | Shelf bytes |
|---|---:|---:|---:|---:|---:|
| Crooked Field | 362 | 32,015 → 34,000 | 63,200 → 67,170 | 1.308 → 1.321 | 91,920 |
| Dripping Pool | 464 | 26,996 → 29,407 | 53,201 → 58,023 | 1.206 → 1.210 | 116,256 |
| Draughty Corrie | 887 | 26,835 → 29,156 | 52,818 → 57,460 | 1.309 → 1.319 | 94,656 |
| Humming Hollow | 523 | 27,506 → 30,403 | 54,258 → 60,052 | 1.264 → 1.283 | 147,504 |

All four sequences matched in play and pose. In the Humming Hollow
the camera changed for 218 samples, so that comparison includes
different framing. Host medians from one pair cannot establish a speed
difference at this scale. Repeat on the Duo. The fixed gate and lantern
are uploaded once per appearance in these sequences, 91,920 to
164,256 bytes in total. Fades still use transient vertices.

In the separate saved approach the slow turn peaked at 0.112 m
per frame and the quicker half-turn at 0.235 m. The earlier worst
steps were 0.300, 0.688, 0.451 and 0.428 m respectively in table
order. [The rejected cache](VALIDATION.md#four-ways-back) removed
casters behind the camera.

## The Spout

Mac Metal host, High at 960 × 660, 60 Hz sampling. Compare
[the ordinary view](gallery/README.md#the-spout) on Dot's earned route.
All eight runs reproduced the 37 state, rig and camera fields on the
same 742 ticks (62,826–63,567). Each side reproduced its own 1,120
frame checksums across the full recording. The reply camera differs
later. Normal-view median triangles rose from 22,930 to 24,774.
The single first warning view in the independent touch fight went
from 21,303 to 23,548, still ten calls.

| Run in order | Pump | GPU median ms | P95 | Peak |
|---|---|---:|---:|---:|
| Feet97 | Original | 1.195 | 1.556 | 4.708 |
| Drips97 | Revised | 1.201 | 2.677 | 5.283 |
| Drips97B | Revised | 1.250 | 3.286 | 5.505 |
| Original97 | Original | 1.184 | 3.890 | 4.821 |
| Live97C | Revised | 1.214 | 4.053 | 4.751 |
| Old97D | Original | 1.220 | 4.063 | 4.718 |
| Live97E | Revised | 1.243 | 4.062 | 4.765 |
| Old97F | Original | 1.201 | 3.953 | 6.244 |

The first large tail appeared near the drain and trip home. On repeat,
slow frames also appeared on approach. A clean `d838e5b7` archive
reproduced every old image and the longer tail. The final four runs
alternated builds. Replay reported 117,648 KiB peak Metal in each.
The variation across runs makes a small GPU change hard to isolate.
The cause is open. Repeat with real display timing before judging
mobile cost. In particular, watch a triple volley and a busy
foreground during recovery.

A separate following camera at the same resolution, Gasket97 against
Copper97 on 885 matching ticks starting at 62,994, took median triangles
from 4,824 to 7,396. GPU median changed from 0.980 to 1.021 ms and
P95 from 1.286 to 3.781 ms. This pair predates and follows the same
host timing shift. [Checks](VALIDATION.md#the-spout).

## Space after a fight

At the lunch with the Sunsteel sword and no Mend, count each point of
the safe rectangle once if `dfControlHit` accepts its center. Compare
the two layouts over the same state with Gear closed. These are touch
footprints including the stick. The count excludes scene taps, labels
and the named prompt. It does not measure opacity or the player's hands.

| Safe points | Stick | Combat layout | Settled hollow |
|---|---|---:|---:|
| 594 × 432, 84 left | Left | 15.82% | 13.47% |
| 594 × 432, 84 left | Right | 15.39% | 13.04% |
| 594 × 432, 84 right | Left | 16.18% | 13.83% |
| 594 × 432, 84 right | Right | 17.01% | 14.66% |
| 951 × 635 | Either | 9.95% | 8.45% |
| 712 × 354 | Either | 13.37% | 11.56% |
| 1133 × 700 | Either | 7.58% | 6.43% |
| 568 × 310 stress | Either | 19.13% | 16.54% |
| 640 × 480 | Either | 16.93% | 14.56% |

On the first cover layout 40,583 of 256,608 points became 34,560. The
[cover views](gallery/README.md#space-after-a-fight) still show the stick
over the pool. Try both hands on the phone and check the Gear hint.
[Tests and limitations](VALIDATION.md#space-after-a-fight).

## Four hidden finds

[Plain95 and Turn95](VALIDATION.md#four-hidden-finds) paired on the
Mac at High, 960 × 660, Metal validation enabled. Values below span
walk-up, the reply and the walk away. They include normal culling.
Both columns use the new camera. Each value runs from old to new.

| Find | Frames | Median scene triangles | Median shadow triangles | GPU median ms | GPU P95 ms |
|---|---:|---:|---:|---:|---:|
| Lunch | 300 | 24328 → 24508 | 47860 → 48118 | 1.270 → 1.262 | 1.705 → 1.545 |
| Wishes | 308 | 19450 → 20303 | 37954 → 39680 | 1.178 → 1.181 | 1.517 → 1.519 |
| Picnic | 352 | 22287 → 22569 | 43654 → 44212 | 1.259 → 1.270 | 1.606 → 1.620 |
| Stool | 374 | 21547.5 → 22155 | 42201 → 43466 | 1.231 → 1.240 | 1.577 → 1.531 |

An earlier picnic run, Show95, had 4.429 ms P95 and a 5.188 ms peak.
The slower samples included several runs of frames after the moving
lid left the view. Two separate recaptures, Drift95 and Flow95, had
identical raw output on all 352 frames and 1.635 and 1.661 ms P95.
Cause unknown. Turn95 shares the hinge with picking and changes three
of the earlier frames. Peak reported Metal allocation in the four
paired clips was 117840 → 117648 KiB. These timings do not measure
phone frame delivery. Repeat the route on both displays.

Static cache bytes for areas 88 through 91 in Rows94 → Pins95 at
High were 498732 → 497328, 290304 → 320412, 380654 → 392784 and
365012 → 422766. All four fit the existing 720896-byte budget.

## Old Harrow

Same 1840 consecutive ticks of `dotsbook` at 960 × 660 High in Mac
Metal capture, validation on. [Watch the two changes separately](gallery/README.md#one-last-corner).

| Recording | Median scene triangles | Median shadow triangles | Median GPU ms | P95 GPU ms |
|---|---:|---:|---:|---:|
| Track94, `01bade7a` | 23927 | 46982 | 1.347 | 2.210 |
| Back94, new machine | 25552 | 50234 | 1.360 | 2.379 |
| Return94, including new camera | 25695.5 | 50443 | 1.355 | 1.697 |

The first two rows match the camera exactly. The third also changes
visible scenery. A single run cannot establish a speedup. The active
machine draws 2327 triangles in the ordinary pose. Each rick has a
fixed 1664-vertex reservation, 78 KiB total CPU capacity across all
three. These vertices now stream with the actors to allow cutaways.
The static room went from 548030 to 498732 bytes. High entry reported
115152 → 115088 KiB Metal, nine draws in both. At the rush marker the
new view required 11 draws instead of ten. Repeat under mobile memory
pressure and with actual touch before accepting the cost.

## The Crooked Field

Mac Metal, 960 × 660 High, validation enabled. CutGlass92 at `d8810b3a`
to Harvest93. Same [three views](gallery/README.md#the-crooked-field),
eight warm draws per view. The CPU and GPU columns give medians in ms.

| Tick | Triangles | Calls | CPU | GPU |
|---|---|---|---|---|
| 67400 | 23473 → 29839 | 9 → 9 | 0.167 → 0.212 | 0.324 → 0.345 |
| 67690 | 23335 → 27290 | 9 → 10 | 0.168 → 0.256 | 0.452 → 0.651 |
| 69160 | 23584 → 23940 | 9 → 10 | 0.172 → 0.236 | 0.621 → 0.678 |

Reported Metal allocation rose from 114832 to 115152 KiB.
Room 88 rose from 242458 to 548030 of 720896 bytes. The first pass
used 679870 bytes and had long, sharp straw ends. The smaller version
also seats the hills against the hedge. Entry took about 0.64 ms to
build and 0.12 ms to upload in this sample. Across all 366 frames of
the approach from tick 67396, the median GPU time rose from 1.159 to
1.302 ms. These figures include the host capture path. Repeat with
ordinary presentation and UIKit on both displays before drawing
conclusions about the phone.

## Dot's four hollows on the cover

January 1, 20:18:44 UTC. Physical Duo, iOS 27.4, 678 × 466 pt,
594 × 432 safe, 84 left, 34 bottom, 2034 × 1398 drawable, High,
120 Hz requested in play. Measurement Release `6f43412bc5dc5852` with
the Corrie cutaway. The [route and return](VALIDATION.md#two-runs-on-the-cover)
used a separate fresh game. Output enabled. All 252 readings nominal
over 1,250.43 s. Brightness 55%, Low Power off, unplugged, battery
reported 85% to 80%. This short, quantized reading should not be
extrapolated to battery life. Small condition file copies stopped at
tick 40,134, before the hollows.

142,314 callbacks, 142,298 drawable timestamps, eight zero and eight
unreported. 113.83 displayed/s including menus. Among 135,187 intervals
within gameplay visits at requested 120 Hz the rate was 119.29 displayed/s.
For 135,366 matched gameplay submissions the median delay was 16.78 ms,
p95 16.88 and p99 16.97. Other pages at requested 60 Hz had 33.52 ms
p95. The run has no finger events.

| Play at 120 Hz | Intervals | Displayed/s | p95 GPU ms | p95 drawable wait ms |
|---|---:|---:|---:|---:|
| Owlhold | 8,672 | 118.98 | 6.665 | 7.761 |
| Briar Edge | 19,923 | 119.61 | 5.015 | 7.788 |
| Thornwild | 10,513 | 118.54 | 4.603 | 7.731 |
| Humming Hollow | 3,143 | 119.01 | 5.247 | 7.845 |
| Dripping Pool | 2,684 | 119.35 | 5.017 | 7.863 |
| Crooked Field | 4,076 | 119.52 | 5.116 | 7.875 |
| Draughty Corrie | 3,664 | 119.39 | 5.524 | 7.778 |
| Within Corrie, 72,292–72,581 | 577 | 119.58 | 5.304 | 0.307 |

Play intervals above 12.5 ms totaled 786. Of 306 above 20.83 ms,
301 ended with a callback interval above 12.5 ms. All 306 ending
frames reported GPU and draw times below one period. The longest
within-visit gap was 37.503 ms in Blackroot at ticks 17,881–17,882
(frames 32,264–32,265). There the later callback interval was 23.794 ms,
draw 0.466, GPU 5.514, drawable wait 0.011 and submission to display
37.737 ms. Frame pacing deserves further investigation. The two
journeys have different gameplay and audio conditions.

| Ticks | Displayed/s in play | Over 12.5 ms | p95 GPU ms | Peak RSS MiB | Peak Metal MiB |
|---|---:|---:|---:|---:|---:|
| 1–18,000 | 119.64 | 77 | 6.352 | 170.6 | 159.4 |
| 18,001–36,000 | 119.16 | 214 | 6.085 | 165.8 | 160.1 |
| 36,001–54,000 | 119.30 | 208 | 5.966 | 155.0 | 160.7 |
| 54,001–72,000 | 119.12 | 248 | 6.026 | 160.1 | 161.8 |
| 72,001–75,022 | 119.19 | 39 | 6.011 | 160.7 | 161.4 |

All 2,372 VM readings present. Peak footprint 249.88 MiB at tick 123,
ending 221.22 with 16.22 compressed. RSS peaked at 170.62 MiB at the
first reading and ended at 160.66. The largest adjacent sample rise was
2.06 MiB. Peak Metal 161.8 MiB. Separate peaks of four lights, 313
effect sprites and 285 falling and splashing particles.

One audio start, 27,565,568 queued sample pairs, 27,565,257 nonzero
and 27,181,745 stereo. No errors or over-budget refills. Maximum mix
0.977 ms, maximum game-thread update 1.139 ms, maximum active refill
gap 21.651 ms within 34.829 ms of buffer, reported I/O 10 ms. The
speaker, route changes and subjective balance remain unreviewed.
Repeat the [interrupted weapon lesson](#a-pause-in-the-queue) separately.

## Low Crypt with a complete VM trace

January 1 UTC at 20:01:37. Signed measurement Release
`90e008991afc8136`, based on `16f0d38b` with the first Gully and
Corrie pass. This build predates the Corrie camera change. The route
visits neither hollow. The physical Duo reported iOS 27.4, 678 × 466 pt,
594 × 432 safe, left inset 84, drawable 2034 × 1398. High, 120 Hz
requested in play. Unplugged, brightness 55%, Low Power off. All 200
samples nominal, battery reporting 85% throughout. The reported level
has limited precision. The run cannot establish energy consumption.
Small copies of the device conditions ended by tick 32,341.

The independent game checked all 59,386 ticks in 989.81 s, 111,968
callbacks, all fourteen crypt flags, Undertow defeated, 97 coins, 326 XP
and 36 health on return. Of 111,959 drawable times, 104,703 were 120 Hz
play samples with p95 submission to display 16.88 ms. Other pages at
60 Hz had 33.51 ms p95. One zero time and eight unreported. Muted output,
one audio start, 21,871,616 samples, 21.666 ms maximum active refill gap
within 34.829 ms of queue, 3.093 ms maximum mix and no queue error.

| Play at 120 Hz | Intervals | Displayed/s | p95 GPU ms | p95 drawable wait ms |
|---|---:|---:|---:|---:|
| Low Crypt | 6,675 | 119.44 | 6.655 | 7.655 |
| Undertow | 635 | 119.99 | 6.635 | 0.259 |
| [Earlier Choir](#the-return-to-the-choir), 59,066–59,178 | 204 | 110.26 | 6.665 | 15.167 |
| Same Choir window here | 222 | 118.92 | 6.482 | 7.677 |

Two intervals above 12.5 ms in the late window, previously 19.
The longest callback interval there was 25.889 ms. The earlier 87.854 ms
at tick 59,015 did not recur. The maximum in 58,500–59,386 was 33.336 ms.
The largest callback gap across all pages was 95.034 ms near launch.
These are commanded journeys. No touch latency conclusion follows.

All 1,867 VM samples were available. Each counter below is in MiB.

| Tick | RSS | Physical footprint | Internal | External | Compressed | Metal |
|---|---:|---:|---:|---:|---:|---:|
| 64, peak footprint | 163.69 | 249.06 | 81.50 | 82.14 | 0 | 156.27 |
| 46,305, peak RSS | 174.14 | 223.50 | 77.36 | 95.17 | 0.17 | 164.55 |
| 46,485 | 163.97 | 223.99 | 69.27 | 94.61 | 7.81 | 164.55 |
| 46,515 | 127.25 | 223.95 | 32.53 | 94.59 | 44.52 | 164.55 |
| 59,034 and 59,064 | 131.17 | 225.13 | 37.48 | 93.53 | 42.91 | 165.28 |
| 59,094 through 59,156 | 131.19 | 225.13 | 37.48 | 93.55 | 42.91 | 165.28 |
| Final sample | 131.22 | 225.13 | 37.48 | 93.58 | 42.91 | 165.28 |

The 36.72 MiB resident drop coincided with 36.71 MiB more compression
and only 0.04 MiB less physical footprint. The largest adjacent RSS
increase here was 2.62 MiB at 55,231–55,270. The earlier 13.9 MiB jump
did not reproduce. The prior trace has the opposite inset and lacks VM
breakdowns. Neither visit identifies an allocation site. Repeat entries
on one build and correlate with residency and command lifetime.

## Longest gameplay gaps

Reprocessing the complete Low Crypt trace above with original drawable
IDs yields 104,581 within-visit intervals at requested 120 Hz and
119.63 displayed/s. Of these, 318 exceeded 12.5 ms and 90 exceeded
20.83 ms, including five near 33.33 ms. At the end of the 90 longest
gaps, 72 callback intervals exceeded 12.5 ms. All 90 reported GPU time,
at most 7.42 ms. No final submission exceeded 8.33 ms of draw time.
For the longest, Bellbough at commands 44,560–44,561, the 33.337 ms
gap ends on frame 83,039. Its callback interval was 22.820 ms, draw
0.473, GPU 6.295, drawable wait 0.012 and submission to display 33.638.
These are timings on one side of the gap. Inspect earlier work and
the surrounding display callbacks before attributing a missed frame
to rendering, scheduling or panel cadence.

The earlier [Choir return](#the-return-to-the-choir) had 104,469
equivalent intervals, 119.50 displayed/s and 95 gaps over 2.5 periods.
The single longest gap in that whole journey was in the Choir, 83.340 ms
between frames 111,180–111,181 at commands 59,010–59,015. The associated
callback interval was 87.854 ms. The slow interval therefore starts
before the previously isolated 59,046–59,178 resident growth window.
Keep both windows. During the later window alone the largest actual gap
was 16.668 ms then and 20.834 ms on the retry. The retry's better p95
still leaves the occasional longer interval.

## Snow and ice on Mac Metal

[Comparison and exact conditions](gallery/README.md#seven-turns-on-the-ice).
Eight warm High samples at 960 × 660 per scene. Medians in milliseconds,
with Metal validation. The timings include a whole scene. A single pair
cannot establish a speed change.

| View | Triangles before → after | Draws | CPU submission | GPU |
|---|---:|---:|---:|---:|
| Gully 3,833 | 38,684 → 38,766 | 10 → 9 | 0.204 → 0.207 | 0.578 → 0.331 |
| Gold line 4,182 | 36,998 → 38,534 | 10 → 9 | 0.200 → 0.197 | 0.633 → 0.336 |
| Corrie 71,507 | 22,930 → 29,544 | 10 → 9 | 0.178 → 0.184 | 0.605 → 0.473 |
| Slam 72,352 | 22,516 → 25,844 | 10 → 9 | 0.170 → 0.193 | 0.393 → 0.697 |
| Rest 73,064 | 22,521 → 25,015 | 10 → 9 | 0.166 → 0.192 | 0.336 → 0.339 |

Room storage went from 480,534 to 509,156 bytes in the Gully and
203,960 to 380,654 in the Corrie, both below 720,896. The 160 first views
gave median submission 0.199 ms, wall 1.198 ms, GPU 0.594 ms, GPU p95
1.048 ms and peak Metal 114.5 MiB. Check the higher slam cost in motion.

## First playable views

[All 160 entries](CANVAS.md) on the Mac, Metal validation on,
960 × 660 High, eight warm renders per visit. Timings cover the
frozen first gameplay frames. Streaming on the way in, touch delivery,
phone refresh and sustained thermals need separate runs.

| Renderer | Submission median ms | Wall median ms | GPU median / p95 ms | Metal peak MiB |
|---|---:|---:|---:|---:|
| `6ff0936c` | 0.187 | 1.163 | 0.591 / 1.185 | 114.5 |
| [Short outdoor camera](VALIDATION.md#the-reef-and-the-road) | 0.187 | 1.176 | 0.592 / 1.072 | 114.5 |

High Tide at `odyssey` 436966 went from 39,011 to 39,060 visible
triangles, nine draws in both, GPU medians 0.583 and 0.587 ms.
Old Post Road at 479087 went from 19,208 to 19,332 triangles, eleven
draws in both, 0.276 and 0.243 ms. The eye changes the visible set.
These samples cannot establish a speed gain.

## Footprint on the way to the Choir

On January 1 UTC at 18:18 the same physical cover ran the recorded
Low Crypt route with the VM recorder in signed measurement Release
`2eda392b067fac62` (executable SHA-256 prefix). High, 678 × 466 pt,
594 × 432 safe, drawable 2034 × 1398. The app resigned active at
**42,118 of 59,386 ticks**. Preserve the interruption as such.
No frames from this run cover the [late return](#the-return-to-the-choir).
The status check after launch preceded tick 900. No live transfer
took place during the rest of play.

| Play ticks, 120 Hz | Intervals | Displayed/s | Over 12.5 ms | P95 submit to display, ms | P95 GPU, ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1–18,000 | 28,957 | 119.66 | 80 | 16.878 | 6.332 |
| 18,001–36,000 | 30,772 | 119.26 | 194 | 16.867 | 6.373 |
| 36,001–42,118 | 12,067 | 119.23 | 72 | 16.878 | 6.347 |

* 78,064 rows, matched IDs and 78,044 positive display times. Play
  p99 intervals were 8.334 ms in all three windows. A drawable wait
  reached 20.395 ms at tick 41,619. In the Choir at ticks 41,751–42,076,
  648 play frames gave p95 waits of 7.864 ms and GPU times of 6.736 ms.
* 142 thermal readings over 702.04 s, all nominal. Charging at both ends,
  90% at each, brightness 55%, Low Power off. Audio on, one start,
  15,472,128 samples enqueued, 22.399 ms peak refill interval, no overrun
  of queue duration, no queue errors. No listening assessment.

All 1,302 VM samples at 60-frame intervals were available. Figures in MiB
are separate counters. In particular, do not add Metal to the footprint.

| Tick | RSS | Physical footprint | Internal | External | Compressed | Reported Metal |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1, peak RSS | 170.31 | 182.14 | 101.73 | 68.50 | 0.00 | 126.83 |
| 62, peak footprint | 163.02 | 249.00 | 81.41 | 81.53 | 0.00 | 156.27 |
| Last sample | 151.12 | 222.49 | 58.02 | 92.98 | 18.58 | 164.44 |

RSS fell even as footprint rose from the opening frame. Compression
and external residency changed too. The largest adjacent RSS increase
was 2.00 MiB at ticks 7,687–7,726. This partial trace cannot identify
the cause of the earlier 13.9 MiB step. Compare ticks 59,046–59,178
in a complete run before drawing conclusions about retention.

## The escort with sound

Physical Duo cover, January 1 UTC. The earlier attempt stopped at tick
9,841 on deactivation. A separate run at 18:10 UTC with the same signed
instrumented Release `b6fb9c9d8af819d3` finished 24,560 ticks in
409.38 s. High, 678 × 466 pt, safe 594 × 432, 2034 × 1398 drawable.
The [prior run](#kevin-and-the-ash-wolves-on-the-cover) had muted output.
This run used the recorded board journey with an isolated traveler,
45 coins, 69 XP and 100 health at the end.

| Play window requested at 120 Hz | Intervals | Displayed/s | P99, ms | P95 GPU, ms | P95 drawable wait, ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| Owlhold | 6,898 | 119.30 | 8.334 | 6.661 | 7.684 |
| Den | 6,431 | 119.73 | 8.334 | 6.464 | 7.523 |
| Kevin | 1,094 | 119.77 | 8.334 | 6.435 | 7.741 |
| Ash wolves | 1,016 | 119.87 | 8.334 | 6.194 | 7.756 |

* Of 47,212 callbacks, 47,196 had presentation timestamps. Eight were
  zero and eight unreported. Overall 115.37 displayed/s including menus.
  At 120 Hz in play, P95 submission to display was 16.87 ms. The 60 Hz
  menus measured 33.52 ms. 4,471 of 47,152 measured submissions crossed
  the callback deadline. These commands provide no physical touch times.
* Peak RSS 170.0 MiB, reported Metal 159.3 MiB. All 84 thermal samples
  nominal. Charging, 85% to 90%, brightness 55%, Low Power off.
* Audio enabled. One start, 9,021,184 queued samples, zero errors,
  longest active refill 21.528 ms, longest render 2.944 ms, no interval
  above queue duration. No listening assessment. This route does not
  reproduce the [weapon lesson](#a-pause-in-the-queue).

## Hands on the cover

January 1 UTC, signed measurement executable `05b6f62c7a7424c4`
(SHA-256 prefix), hand art from `b70a73ed`. This is the recorded
[hands route](VALIDATION.md#an-earned-lesson), 678 × 466 pt, safe
594 × 432, drawable 2034 × 1398. The first-person pass drew in all
3,227 practice frames and peaked at 4,944 triangles. The two
companions were together for 4,655 field ticks and 9,256 frames,
up to 134,402 triangles.

| Section | Presentation intervals | Displayed/s | p99 interval, ms | p95 GPU, ms |
|---|---:|---:|---:|---:|
| Vault | 1,680 | 118.40 | 12.501 | 6.660 |
| Keeper | 741 | 119.67 | 8.334 | 6.657 |
| Reed and Cinder | 9,240 | 119.31 | 8.334 | 6.526 |
| Guard and cut | 1,187 | 119.74 | 8.334 | 5.653 |
| Short and full draw | 886 | 119.59 | 8.334 | 5.587 |
| Staff | 555 | 119.56 | 8.334 | 6.362 |
| Walk back with blade | 594 | 119.39 | 8.334 | 6.228 |

46,480 callbacks and 46,471 timestamps, 110.82 displayed/s including
menus. Play requested 120 Hz. P95 submission to display in play was
16.87 ms. Play peaked at 183.1 MiB resident and 163.0 MiB Metal.
All 86 thermal samples over 419.51 s were nominal. Unplugged, reported
90% charge at both ends, brightness 60–100%, low power off.

### A pause in the queue

Audio was enabled. Three starts, zero queue errors, 9,209,736 nonzero
pairs, 9,003,523 stereo. The longest mixer call took 3.009 ms. Run one
refill 6,550 came 62.082 ms after the previous return, over the
34.829 ms queue budget. Frame 8,818 at tick 4,565 had a 25.276 ms
simulation step. The next callback interval was 79.591 ms.

The enqueue count then stayed at 1,678,080 through frame 8,928.
The first new buffers at 8,929 came **1.867 s** later by summed
callback intervals. The second start took 416 ms to return a buffer.
A third start at frame 8,932 coincided with a reported device I/O
interval change from 20 to 10 ms. The first refill then took 16 ms.
Each new start resets the active gap clock, so a refill tally alone
misses the longer interruption. Record activation, interruption, route,
watchdog and queue state alongside the counter before attributing a
cause. The [new recorder](VALIDATION.md#following-the-queue-through-a-restart)
does so and retains the count across activations. The trace cannot
establish what the speaker played.

## A second descent

January 1 UTC. The signed measurement build `60040434f1243d3b`
(executable SHA-256 prefix) uses the hand and scenery code in
`b70a73ed`. The physical cover ran 678 × 466 pt, safe 594 × 432,
drawable 2034 × 1398. All 59,386 ticks passed with 14 flags, 97
coins, 326 XP, 36 health and the return to the Drowned Choir. The
[older run](#physical-cover-through-the-crypt) used a different build.
These rows count presentations within a single visit at requested
120 Hz. The last row is part of the preceding one.

| Section | Intervals | Displayed/s | Intervals over 12.5 ms | p99 interval, ms |
|---|---:|---:|---:|---:|
| Field | 18,763 | 119.67 | 44 | 8.33 |
| Drowned Choir | 6,628 | 118.00 | 110 | 16.67 |
| Low Crypt | 6,667 | 119.36 | 33 | 8.334 |
| Undertow | 635 | 119.99 | 0 | 8.334 |

| Play ticks, all areas | Displayed/s | p95 submission to display, ms | p95 GPU, ms | Peak RSS / Metal, MiB |
|---|---:|---:|---:|---:|
| 1–18,000 | 119.55 | 16.892 | 6.360 | 170.3 / 159.4 |
| 18,001–36,000 | 119.71 | 16.869 | 6.349 | 172.8 / 164.8 |
| 36,001–54,000 | 119.49 | 16.876 | 6.219 | 176.7 / 164.6 |
| 54,001–59,386 | 118.70 | 16.889 | 6.623 | 194.1 / 165.3 |

* 111,855 callbacks, 111,845 timestamps, two zero and eight unreported.
  Overall 113.02 displayed/s including menus. Submission to display
  p95 was 16.88 ms at 120 Hz in play and 33.53 ms on other pages
  at 60 Hz. 5,256 of 111,795 measured submissions crossed the callback
  target. The commands came from a recording.
* All 200 readings over 989.80 s were nominal. The phone reported
  unplugged, 95% to 90% charge, 55% brightness, low power off. A
  single coarse change cannot predict battery life.
* Audio enabled. One start, 21,822,041 nonzero pairs, 21,597,209
  stereo pairs. Peak active refill interval 26.689 ms. Zero over
  budget and zero queue errors. Listening remains open.

### The return to the Choir

The first 60-frame memory sample showing a 13.9 MiB increase was at
tick 59,046. RSS peaked at 194.1 MiB on tick 59,151 and ended at
192.8 MiB. Reported Metal stayed near 165.3 MiB. At ticks 59,066–59,178
the p95 drawable wait reached 15.17 ms with GPU at 6.67 ms, simulation
at .20 ms and zero recorded stream wait. Resolution, cap 3 and the
120 Hz request stayed constant. A callback interval earlier on the
return reached 87.85 ms. At those same late ticks the prior recording
remained near 171.1 MiB with an 8.33 ms p95 callback interval.

The two builds have different scenery, command tables and display
conditions. The second instrumented executable's constant section
alone includes about 7.25 MiB beyond the ordinary one. Resident memory
includes pages brought in during play. The numbers cannot identify
the cause of the jump or demonstrate a leak. Repeat with memory
breakdowns and leave the last part of the route free of live copies.

## Bell to bridge on the cover

January 1 UTC, signed instrumented Release `d1b56c5d7249f1a5`
(executable SHA-256 prefix), [South Gate](VALIDATION.md#south-gate-on-the-duo).
Physical cover 678 × 466 pt, safe 594 × 432, drawable 2034 × 1398.
CADisplayLink, two 1024 shadow ranges, quality cap 3. These are adjacent
presentations within each part of the recorded road at requested 120 Hz.

| Part | Intervals | Seconds | Displayed/s | P95 / P99 interval, ms | P95 GPU / drawable wait, ms |
|---|---:|---:|---:|---:|---:|
| Five speeds | 713 | 5.967 | 119.49 | 8.334 / 8.335 | 5.981 / 7.158 |
| Moving guard | 347 | 2.892 | 119.99 | 8.334 / 8.335 | 6.118 / 7.490 |
| Turn | 183 | 1.525 | 119.99 | 8.334 / 8.335 | 6.131 / 7.317 |
| Jump | 99 | 0.825 | 119.99 | 8.334 / 8.335 | 6.157 / 7.474 |
| Bridge | 233 | 1.942 | 119.99 | 8.334 / 8.335 | 6.087 / 7.658 |

* 6,400 callbacks, 6,390 timestamps, two zero and eight unreported.
  Across all pages 117.69 displayed/s, p99 interval 16.67 ms. The
  field at 120 Hz averaged 118.89 displayed/s across 6,307 intervals,
  including 53 above 1.5× target. Of 6,340 measured submissions, 786
  crossed the callback target. Play at 120 Hz took 16.74 / 16.86 /
  24.15 ms from submission to display at median / p95 / p99. Other
  pages at 60 Hz took 33.49 ms p95. No physical touch times.
* Peak RSS 169.8 MiB, Metal 159.0 MiB. Twelve thermal samples over
  54.53 seconds, all nominal, charging, 40% brightness, low power off.
  Recheck with sustained runs on both screens.
* Audio enabled. One start, 1,199,616 queued pairs, 1,199,600 nonzero,
  1,189,540 stereo. Maximum render 0.478 ms and active refill gap
  22.040 ms. No queue error or refill over budget. Listen on speakers,
  headphones and Bluetooth before drawing conclusions about balance.

## Kevin and the ash wolves on the cover

January 1 UTC, signed measurement Release `28c506df029f46af` (executable
SHA-256 prefix). The [wardens' board](VALIDATION.md#the-wardens-board)
ran on the physical cover at 678 × 466 pt, safe 594 × 432 pt, drawable
2034 × 1398, CADisplayLink. These intervals have adjacent presentation
timestamps in the same group at 120 Hz. Wolf groups identify submitted
models. A player may be looking the other way.

| Group | Intervals | Seconds | Displayed/s | P95 / P99 interval, ms | P95 GPU / drawable wait, ms |
|---|---:|---:|---:|---:|---:|
| Owlhold | 6,873 | 57.880 | 118.75 | 8.334 / 12.501 | 6.676 / 7.811 |
| Mother and four pups | 6,425 | 53.717 | 119.61 | 8.334 / 8.334 | 6.289 / 7.737 |
| Kevin's escort | 1,092 | 9.134 | 119.55 | 8.334 / 8.334 | 6.179 / 7.490 |
| Ash pack | 1,014 | 8.484 | 119.52 | 8.334 / 8.334 | 6.021 / 7.883 |

* 47,048 callbacks and 47,039 usable drawable timestamps. One zero
  and eight unreported. Across all pages, 114.96 displayed/s. In
  45,284 play samples requesting 120 Hz, submission to display took
  16.68 / 16.82 / 18.59 ms at median / p95 / p99. Other pages at
  60 Hz took 33.46 ms p95. The route has no physical touch times.
* Of 46,988 measured layer acquisitions, 14,327 crossed the callback
  target during submission. Check scheduling and buffering on repeated
  home village exits. Area 0 had 128 intervals above 1.5× target in
  3,719 samples. Owlhold had 75 in 6,873. See the older
  [actual inputs](#the-warden-build) separately.
* Peak RSS 172.8 MiB, reported Metal 161.2 MiB. Peaks of 98,588 scene
  triangles, 34,138 actor triangles, 30,010 wolf triangles and 194,498
  shadow triangles. One audio start, no errors or active gaps above
  queue duration. Longest refill interval 22.402 ms. Output muted.
* All 83 samples over 409.46 seconds were nominal with low power off.
  Brightness ranged from 30 to 35%. The OS reported unplugged and 85%
  at each end. Longer unplugged runs are required to assess battery use.

## Separate shadow passes on the Mac

The [cold launch check](VALIDATION.md#cold-launches-and-shadow-maps)
also compared first-person Owlhold on the Mac. High, 1080 × 742,
60 Hz samples with Metal validation. Across 1,065 matched frames
the peaks remained 131,032 shadow triangles and 118,464 KiB of
reported Metal allocations. The separate passes took 1.791 / 2.967 ms
median / p95 GPU time. The single layered pass took 1.798 / 2.970 ms.
The extra pass submits the casters twice. These timings are too close
to claim a speed gain. The objective is reliable cold launches. The
device default remains layered on supported GPUs.

## The Warden build

Physical Duo, ordinary signed Release `68ef021c9ae27957` (executable
SHA-256 prefix), January 1 UTC. First 103.51 seconds of the title
scene with audio and local timing enabled. Cover 678 × 466 pt, safe
594 × 432 pt, drawable 2034 × 1398, internal 2288 × 1573. Of 6,206
callbacks, 6,197 drawable timestamps came back at 59.97/s. Interval
p95 and p99 were 16.67 ms. Submission to display p95 was 33.37 ms.
After 60 warmup frames, p95 drawable wait was 15.62 ms, other CPU
work 1.62 ms and GPU 6.38 ms. Investigate queue depth on the menu.
Peak RSS was 181.8 MiB and Metal 168.5 MiB. This sample measures
neither gameplay nor tap to visible response.

The subsequent live read on that same launch had 22,300 callbacks over
250.24 s, including 124.08 s of play. For the field at a requested
120 Hz, 14,728 displayed intervals over 123.93 s gave 118.84/s.
Median submission to display was 16.53 ms and p95 was 16.78 ms.
Interval p95 and p99 were 8.33 and 8.34 ms. 106 intervals exceeded
12.5 ms. In field play p95 GPU was 6.68 ms, drawable acquisition
7.29 ms and remaining CPU work 1.60 ms. Peak reported Metal was
172.2 MiB across all pages. Median field RSS went from 157.0 to
157.5 MiB. Across 2,187 UIKit contact samples, median time to the
next step was 8.416 ms and p95 8.810 ms. These are actual touch
samples. They cannot establish tap to display latency or comfort.

High Mac Metal with validation, 1080 × 742, 60 Hz samples. The same
246 greeting and 241 lesson frames matched in tick, page, camera and
player position. GPU times in ms, full scene triangles including the
player. The rounded trial subdivided the authored surfaces again.

| Scene | Earlier median / p95 | Rounded trial | Selected | Earlier / trial / selected peak faces |
|---|---:|---:|---:|---:|
| Greeting | 2.922 / 3.727 | 3.439 / 4.172 | 3.147 / 3.952 | 24,743 / 71,472 / 35,442 |
| Lesson | 2.604 / 3.347 | 3.281 / 3.977 | 2.818 / 3.633 | 24,740 / 71,469 / 35,439 |

Peak reported Metal rose from 121,344 to 122,368 KiB. At 2034 × 1398
on the Mac the selected face retained the eye rims and whisker curves.
P95 fell from 9.279 to 8.930 ms for 146 greeting frames and from 8.947
to 8.145 ms for 174 lesson frames against the rounded trial. These
short captures do not establish sustained cost on the phone.

## Weapon motion samples

The [release comparisons](gallery/README.md#string-flight-and-impact)
use the same 864 × 594 Mac Metal host with validation on. At 120 Hz
sampling the 326 quick-shot frames had 1.961 → 2.070 ms GPU p95
and peaked at 57,049 triangles in both recordings. The 236 charged
frames had 1.725 → 1.671 ms GPU p95 and peaked at 17,030 → 17,027
triangles. Route peak reported Metal allocations were unchanged at
110,432 and 112,784 KiB respectively. Single runs include unrelated
scene work. They establish no phone timing or energy improvement.

## The Low Crypt

Mac Metal with validation on, High, 2034 × 1398, scale 3 and insets
252, 0, 0, 102 in pixels. Both builds ran the earned `lowcrypt` route.
The reference is `aabd20e0`. The candidate includes the new camera.
The [gallery](gallery/README.md#the-low-crypt) also retains the
old lens for separate visual comparison. Each value uses 60 warmed
offscreen repetitions per marker. Times are GPU milliseconds.

| Marker | Median before | Median after | p95 after | Triangles before → after |
|---|---:|---:|---:|---:|
| safeLamp | 1.811 | 2.400 | 2.723 | 36,882 → 41,914 |
| sentinelSwing | 1.814 | 2.390 | 2.725 | 36,772 → 70,783 |
| anchorSwing | 1.927 | 2.245 | 2.536 | 33,764 → 67,346 |
| tideClasp | 2.427 | 2.911 | 3.252 | 32,512 → 31,433 |
| wispSpark | 1.604 | 2.004 | 2.245 | 34,112 → 39,708 |

The room cache uses 707,844 of 720,896 bytes. Buried wall sections
and hidden end caps are excluded. Keep checking room 35 as it grows.
Peak reported Metal allocation on this route increased from 142.9 to
143.9 MiB. The host has seen intermittent command-buffer failures even
during isolated runs. See [the log](VALIDATION.md#the-drowned-watch).
These timings cover successful Mac runs.

### Physical cover through the crypt

January 1 UTC, signed High Release with the measurement code in
`3d8853d8`, executable SHA-256 prefix `4a71f43cf337dad6`. The cover
reported 678 × 466 points, 594 × 432 safe, 2034 × 1398 pixels.
The muted [Low Crypt journey](VALIDATION.md#the-low-crypt-journey)
passed all 59,386 ticks. The table counts contiguous presented intervals
in each section at a requested 120 Hz. The last row is part of the third.

| Section | Intervals | Seconds | Displayed/s | p99 ms | GPU p95 ms | Drawable wait p95 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Field | 18,746 | 156.783 | 119.57 | 8.335 | 6.367 | 7.432 |
| The Drowned Choir | 6,703 | 56.154 | 119.37 | 8.334 | 6.656 | 7.683 |
| Low Crypt | 6,674 | 55.909 | 119.37 | 8.334 | 6.657 | 7.740 |
| Undertow | 635 | 5.292 | 119.99 | 8.334 | 6.656 | 0.270 |

38 crypt intervals exceeded 1.5 refresh periods. Across all play there
were 251 such intervals. Of 111,543 callbacks over 989.75 seconds,
111,534 yielded display timestamps, one was zero and eight unreported.
Including menus the phone displayed 112.71 frames/s. Submission to
display took 33.33 ms at p95 overall, 33.53 ms for 6,674 other pages
at 60 Hz and 16.89 ms for 104,648 play frames at 120 Hz. Recorded
commands give no measurement of finger latency.

Resident memory peaked at 172.1 MiB, Metal at 164.4 MiB. The median
resident sample rose from 149.2 to 171.1 MiB between the early and late
play windows as the route changed areas. Repeat the route to check for
a plateau. All 200 thermal samples were nominal over 989.81 seconds,
with gaps up to five seconds. The phone reported 30% brightness, Low
Power Mode off, battery state unplugged and 80% charge at both ends.
These readings do not establish battery life. Check sustained loads
past 30 minutes and repeat on the open display.

### Cost of the march

High, 864 × 594, 60 Hz Metal captures of the same 2,288 frames,
ticks 55,634–57,921 of `lowcrypt`. The earlier and updated runs used
the same camera on every frame. Median GPU cost was 2.168 → 2.169 ms
and p95 was 2.794 → 2.840 ms. Both peaked at 69,225 triangles,
137,486 shadow triangles and 120,032 KiB reported Metal allocation.
The enemy rigs changed their poses without adding faces. The CPU
now also advances the feet outside the camera. These Mac GPU timings
do not measure that work or qualify performance on a phone.

### Keeping the watch in view

Use `MTL_DEBUG_LAYER=1 tools/ios/check-motion.sh --watch`. The comparison
below repeats the 2,288 views above, from `327e549c` to the reduced
armor and pivot revision. This includes every room draw in the window.
Peak moving geometry includes the traveler. Allocation peaks cover
the whole host run. The p95 differences are small enough to need
repeat runs before drawing a conclusion.

| Setting | Median GPU ms | p95 ms | Peak moving triangles | Peak total triangles | Peak Metal KiB |
|---|---|---|---|---|---|
| Low before | 0.234 | 0.682 | 8,625 | 48,132 | 105,040 |
| Low after | 0.291 | 0.675 | 12,156 | 48,132 | 105,296 |
| High before | 2.169 | 2.840 | 45,773 | 69,225 | 120,032 |
| High after | 2.199 | 2.832 | 46,208 | 69,658 | 120,032 |

The reduced suit draws 1,413 triangles with the shield and 1,737 with
the anchor. On High, a nearby sentinel uses 6,262 or 25,048 triangles
depending on projected size. Changing the profile preserved every
submitted joint in this approach. Verify frame delivery on both
displays before carrying forward the old phone numbers.

### Mac report cost

With the same physical companion trace from the Second Dawn reference
below, `/usr/bin/time -l` reported a peak footprint of 338,903,664 bytes
for the earlier frame reader and 70,484,424 bytes with compact numeric
storage. The journey check went from 334,791,304 to 70,386,120 bytes.
The complete output of both tools matched byte for byte on the companion
and shorter keeper recordings. These numbers measure Mac postprocessing.
They are separate from game RSS and Metal allocation.

## Second Dawn reference on the cover

On January 1 UTC at 01:57 the paired Duo repeated the
[earned companion journey](VALIDATION.md#second-dawn-cover-reference)
using the same signed Release binaries from `aabd20e0`. The cover
reported 678 × 466 points, 594 × 432 safe, 2034 × 1398 pixels at High.
During 390.56 seconds the game submitted 43,073 frames. The layer
reported 43,064 positive times, one zero and eight still pending.
Including menus, 110.29 frames/s reached the screen.

| Section | Display intervals | Shown frames/s | p95 interval | p99 interval |
|---|---:|---:|---:|---:|
| Field | 27,507 | 119.27 | 8.33 ms | 8.33 ms |
| Reed and Cinder | 5,885 | 118.95 | 8.33 ms | 8.33 ms |
| Cradle Hall | 1,678 | 118.23 | 8.33 ms | 12.50 ms |
| Brass keeper | 740 | 119.67 | 8.33 ms | 8.33 ms |

### Separating play from the rest of the journey

The overall p95 submission-to-display delay was 33.28 ms. The delayed
drawable callback belongs to an earlier submission. `tools/ios/profile.py`
now groups the matched timestamps by that submission's page and requested
rate. The smaller groups include changes of pace.

| Page and request | Positive delays | Median | p95 | p99 |
|---|---:|---:|---:|---:|
| Play at 120 Hz | 39,565 | 16.64 ms | 16.82 ms | 17.15 ms |
| Play at 60 Hz | 65 | 24.97 ms | 29.21 ms | 33.29 ms |
| Other pages at 60 Hz | 3,370 | 33.33 ms | 33.48 ms | 33.57 ms |
| Other pages at 120 Hz | 64 | 23.18 ms | 31.23 ms | 40.10 ms |

The two largest groups each took about two requested refresh intervals
at p95. Applying the same analysis to the 01:26 capture below gives
16.89 and 33.54 ms for those groups. Explore the queue and drawable wait
separately before changing the display policy. This clock starts at
`trackDrawable`, well after a physical gesture would have arrived. Neither
journey includes human touch timing.

Resident memory peaked at 171.9 MiB, Metal allocations at 163.8 MiB.
Two companions were active over 2,974 field ticks and 5,897 submissions,
with up to 129,087 triangles. Muted output reached 2.849 ms peak mix
and a 22.290 ms maximum active refill gap within a 34.829 ms queue.
Listening quality, battery, thermal state, folds and the open screen
remain independent checks.

## Walking with Reed and Cinder

The January 1 UTC 01:26 run passed the 23,434-tick
[companion route](VALIDATION.md#six-animals-and-the-long-walk).
The physical Duo reported 678 × 466 points, 594 × 432 safe and a
2034 × 1398 drawable. High used the whole drawable. Play requested 120 Hz.
The route covers the homestead, vault and a sprint and guard in the field.
The figures use projected detail. The regular signed app was restored
in place at 01:32 UTC and the original four banks matched byte for byte.

| Active section | Display intervals | Shown frames/s | p95 interval | p99 interval | p95 GPU |
|---|---:|---:|---:|---:|---:|
| Field | 27,532 | 119.42 | 8.33 ms | 8.33 ms | 6.22 ms |
| Both companions in the field | 5,895 | 119.17 | 8.33 ms | 8.33 ms | 6.51 ms |
| Cradle Hall | 1,681 | 118.51 | 8.33 ms | 12.50 ms | 6.66 ms |
| Brass keeper | 740 | 119.51 | 8.33 ms | 8.33 ms | 6.65 ms |

Both companions were active for 2,974 field ticks, 5,907 rendered frames
and 49.47 seconds of contiguous display intervals across visits. The
scene peaked at 129,111 triangles. The fight peaked at 41,950. Counting
menus too, the app submitted 43,125 frames in 390.56 seconds. Of those,
43,116 had positive drawable timestamps, one was zero and eight were
pending at shutdown. Overall display rate was 110.44 frames/s.
The p95 submission-to-display delay was 33.36 ms. These figures describe
recorded simulation commands. They do not measure finger latency.

Resident memory peaked at 172.2 MiB, Metal allocations at 163.8 MiB.
The muted audio output used 10 ms device I/O, with a 34.829 ms queue,
21.993 ms longest gap and 1.028 ms peak mix. No audio error or refill
beyond the queue was observed. On the Metal host the same party-aim view
went from 95,848 scene triangles with all new contours subdivided to
67,542 using projected detail, with 54 calls in both tests. Retreat went
from 72,167 to 43,069 in 48 calls. Use the phone's timestamps for pacing.

## January 1 UTC on the Duo

The signed measurement at 00:28 UTC used the new keeper, collision
camera, field interactions and mixer preferences. The device reported
678 × 466 points, 594 × 432 safe and 2034 × 1398 drawable. High rendered
the world at that resolution, with a 120 Hz request during play. The
5,340-tick campaign completed with 100 health. Of 10,011 callbacks over
88.99 s, 10,002 had positive display timestamps. One was zero and eight
had yet to report at shutdown. The overall displayed rate including menus
was 112.51 frames/s. This run measures recorded game input. Use UIKit tests
and manual steering for touch behavior.

| Active section | Display intervals | Shown frames/s | p95 interval | p95 GPU |
|---|---:|---:|---:|---:|
| Field | 3,830 | 117.79 | 8.33 ms | 6.539 ms |
| Cradle Hall | 1,749 | 118.53 | 8.33 ms | 6.662 ms |
| Brass keeper | 820 | 119.70 | 8.33 ms | 6.635 ms |

The fight now peaks at 42,009 triangles, up from 34,533 in the previous
cover sample. Peak resident memory was 173.0 MiB and Metal reached
161.3 MiB. Both cover samples measured 119.70 displayed frames/s during
the encounter. At 00:03 UTC a separate run with a 2443 × 1719 world
target measured 119.55 displayed frames/s in that fight. That run predates
the point-size and drawable columns, so it cannot identify a display state
from the world dimensions alone.

The earlier runs passed a silent flag that only the simulator honored.
The measurement configuration now mutes the output queue on device too,
while continuing to synthesize the game audio. Ordinary releases play sound.
With a reported 21.333 ms hardware period the 00:03 run logged one 39.395 ms
refill gap over the 34.829 ms source queue. The new session requested
10 ms and the 00:28 run reported 10 ms. Its longest active gap was
21.593 ms and the longest mix took 0.888 ms. The mixer produced 1,932,704
distinct stereo pairs with zero queue errors or gaps over capacity.
Recheck each output route, interruptions and audible results by ear.

## Definitive Edition on the physical cover

At 23:43 UTC on December 31, the Duo completed the 5,340-tick
campaign sample in signed Release `99c46215` before the scene taps
and keeper model changes. The phone used High at 2034 × 1398, a
120 Hz request in play and two 1024² shadow maps. Match drawable
timestamps by submitted frame number and exclude intervals crossing
page, room or refresh changes. The keeper sample is part of the vault.

| Active play | Shown intervals | Duration | Displayed frames/s | p95 interval | p99 interval | GPU p95 |
|---|---:|---:|---:|---:|---:|---:|
| Field | 3,838 | 32.55 s | 117.90 | 8.33 ms | 12.50 ms | 6.53 ms |
| The Hush Below | 1,249 | 10.58 s | 118.10 | 8.33 ms | 12.50 ms | 6.71 ms |
| Singing Rill | 1,094 | 9.20 s | 118.96 | 8.33 ms | 12.50 ms | 6.63 ms |
| Lantern Archive | 1,050 | 8.95 s | 117.31 | 8.33 ms | 20.83 ms | 6.68 ms |
| Cradle Hall | 1,749 | 14.764 s | 118.47 | 8.33 ms | 12.50 ms | 6.69 ms |
| Brass keeper | 820 | 6.851 s | 119.70 | 8.33 ms | 8.33 ms | 6.65 ms |
| Hillside cottage | 481 | 4.12 s | 116.83 | 8.33 ms | 20.83 ms | 6.49 ms |

Including the title, menus and transitions, Metal reported 10,002
positive timestamps in 10,011 callbacks over 88.99 seconds. One
timestamp was zero. Eight had yet to arrive at shutdown. The overall
rate was 112.50 frames/s and submission to display p95 was 25.11 ms.
Measure input latency separately. A recorded command bypasses UIKit.

In the hall, p95 draw time was 8.066 ms with a p95 drawable wait of
7.467 ms. Subtracting waits on each frame before computing the
percentile left 0.933 ms p95 for CPU work. During the fight the
draw p95 was 0.984 ms and drawable wait p95 was 0.367 ms. Peak fight
geometry was 34,533 triangles. Peak resident memory was 172.8 MiB and
Metal peaked at 161.3 MiB. The game returned to the field at 100 health.
The audio queue started once, produced 1,924,020 distinct
left/right pairs and recorded zero errors. Longest active refill interval
was 24.564 ms. This is a short cover run. Test sustained heat, speaker
output and the open display separately.

## Physical Duo cover on December 31

Signed Release with the two-thumb action layout. The 2034 × 1398
drawable and world used the same dimensions. The first 45.55 seconds
of the launch included a 60 Hz title and two areas of 120 Hz play.
This table uses actual Metal drawable timestamps, matched to the original
frame. Intervals that cross between areas or pages are excluded.

| Area | Time in sample | Displayed frames/s | p95 interval | p99 interval | GPU p95 |
|---|---:|---:|---:|---:|---:|
| Hillside cottage | 20.95 s | 118.63 | 8.33 ms | 12.50 ms | 5.58 ms |
| Field | 8.52 s | 118.82 | 8.33 ms | 8.33 ms | 5.90 ms |

A later read of the same session recorded 10,777 field intervals
over 92.82 seconds, or 116.11 displayed frames/s. One 1.408 s gap
coincided with a new audio queue run. Including that gap in the overall
measurement and splitting the active segments at the restart gives
10,776 active intervals over 91.41 s, or 117.89 frames/s. Active field
p95 was 8.33 ms, p99 16.67 ms and GPU p95 5.80 ms. This sample preceded
the wider interior lighting work.

Both areas used two 1024² shadow maps. The app peaked at 172.5 MiB
RSS and reported 153.8 MiB of Metal allocations in the first read and 156.2 MiB later. These measures can
overlap. In the first read the mixer queued 1,002,240 samples with zero reported queue
errors or intervals over the queue duration. The trace cannot establish
speaker balance or sustained thermal behavior. Reproduce with
`tools/ios/profile.py` on a profiled physical launch.

### Later Duo build with the new lighting and controls

At 20:39 UTC the signed Release with floor reflections, moving hair
and Draw to Dodge ran at the full 2034 × 1398 on the physical cover.
This 75.22 second sample includes menus. The gameplay rows use actual
display times, omitting transitions. The field and Bellwater are
exteriors. Neither provides a physical timing for a dungeon.

| Area | Time | Displayed frames/s | p95 interval | p99 interval | GPU p95 |
|---|---:|---:|---:|---:|---:|
| Field | 32.25 s | 118.15 | 8.33 ms | 12.50 ms | 5.88 ms |
| Bellwater | 17.31 s | 117.91 | 8.33 ms | 16.67 ms | 5.71 ms |

The process peaked at 180.3 MiB RSS. Metal reported 159.8 MiB peak.
Audio had one start, zero errors and no active refill interval over
the queue length. The longest audio render took 3.088 ms. The p95
callback work interval in Bellwater was 8.29 ms, including waiting for
graphics resources. Simulation alone measured 0.155 ms at p95.

The 20:59 UTC update separated graphics waits. The 455 title frames
following startup scheduled 59.99/s at the same resolution. The p95
layer request took 0.265 ms and p95 stream wait rounded to zero.
This short menu sample cannot attribute the Bellwater intervals.

## Display scheduling comparison

Three Release runs used the same outdoor weapon journey at 2436 × 1125
on the compact simulator. Field rates below are **scheduled callbacks**.
Touch p95 covers all UIKit touch samples across one launch. The test
presses controls, aims a bow, rolls, changes weapons and sprints.
All three passed the same gameplay and audio checks.

| Source | Field callbacks/s | Field interval p95 | Field GPU p95 | Touch samples | Touch to next step p95 |
|---|---:|---:|---:|---:|---:|
| Current layer request | 59.75 | 16.67 ms | 0.61 ms | 169 | 16.111 ms |
| Metal display link, latency 1 | 42.28 | 33.33 ms | 0.61 ms | 144 | 22.334 ms |
| Metal display link, latency 2 | 41.43 | 33.33 ms | 0.62 ms | 146 | 25.675 ms |

The current path waited at most 0.083 ms for the layer at p95
in the field. In the other two runs the display link supplied every
drawable. Its callback spacing often doubled even with similar GPU work.
Keep late acquisition in ordinary launches. This experiment measures
one simulator and cannot tell how the two paths differ on a physical panel.

The system target is useful for diagnosis only. In the first run,
4,118 of 5,892 post-startup callbacks began the host work after that
timestamp. Just one additional submission crossed it. The app still
scheduled nearly 60 frames/s. Actual display intervals require hardware.

## Release simulator, initial comparison

Duo simulator, iOS 27.3, 2034 × 1398 drawable, 1729 × 1188 world,
60 Hz requested. The two runs used the same Scout UI route on this Mac.
The first 60 callbacks were excluded. Upload counts measure bytes passed
through the geometry and update paths. They omit the driver's internal work.

| Scene | Earlier mean upload per frame | With resident geometry | Resident draws per frame | CPU p95 before / after |
|---|---:|---:|---:|---:|
| Scout title | 1,351.6 KB | 264.0 KB | 79 | 2.11 / 1.23 ms |
| Hillside cottage | 558.2 KB | 314.9 KB | 1 | 1.49 / 1.35 ms |

Seven deterministic offscreen frames matched byte for byte across the change.
UI test screenshots can disrupt presentation. Short runs and simulated GPU
times do not establish phone performance. CPU covers simulation, drawing,
and scheduling presentation. GPU time comes from the last completed command
buffer for that stream slot. Submitted frames per second use the display-link
interval and successful scheduling. They cannot detect every compositor drop.

## Reproduce

```sh
SIMCTL_CHILD_DF_PROFILE=1 CONFIGURATION=Release tools/ios/run.sh
# From a second shell with SIM_UDID set
root=$(xcrun simctl get_app_container "$SIM_UDID" com.lukifer23.thehollowcrown data)
cp "$root/tmp/Dawnforge-frames.csv" build/duo.csv
python3 tools/ios/profile.py build/duo.csv
```

The opt-in CSV contains counters only. It flushes every 60 frames and on pause,
stops after 36,000 callbacks and is replaced on a new profiled launch.
Read the wait columns separately. `stream_wait_ms` times a blocking
wait to reuse an in-flight command buffer's storage. `drawable_wait_ms`
measures the call to acquire the presentation surface. Both count toward
`draw_ms`. The report subtracts them **per frame** before computing the
remaining CPU interval's p95. Percentiles themselves are not additive.

`budget_ms` is the time remaining to the callback target just before
the host runs. A late submission can still appear on the screen. Use
the drawable's presentation timestamp on hardware for display timing.
`touch_to_step_ms` counts from the first UIKit touch delivery to the
next simulation step, with −1 for no sample. It excludes time before
event delivery, game actions with their own timing, GPU work and scanout.

Measure cold startup separately from warm play. Use the original device for
thermal, energy, audio latency, display rate and final frame-time acceptance.
Record dense crowds, Windmere, combat, snow, long sightlines, streaming,
camera rotation, saves, folded display changes and a sustained walk.

## Native resolution and real-time shadows

Release on the same Duo simulator, High quality. The Scout journey recorded
1,800 callbacks in 30.21 seconds, 665,472 new audio samples and peak sampled
resident memory of 355.4 MiB. The world and UI both ran at 2034 × 1398.
The first 60 callbacks are excluded below.

| Scene | Samples | CPU p95 | Callback p95 | Submissions/s | Upload/frame | Passes |
|---|---:|---:|---:|---:|---:|---:|
| Title | 141 | 1.49 ms | 16.67 ms | 58.75 | 269.9 KB | 3 |
| Hillside cottage | 240 | 1.29 ms | 16.67 ms | 58.77 | 314.8 KB | 2 |
| Bell board | 493 | 1.34 ms | 16.67 ms | 60.00 | 351.5 KB | 2 |

The title runs a 1024² shadow pass in addition to the world and composite
passes. Indoor views skip the sun pass. The composite and HUD share the
drawable, removing the extra presentation copy. These are short test routes
with screenshot pauses. Compare like-for-like pages before attributing changes
to the renderer. Sustained hardware performance remains unmeasured.

## Warm campaign renderer

In the 800 × 550 Metal validation sweep the same renderer passed 176
journeys and 129,330 screen samples. Peak Metal allocation was 79.6 MiB.
This measures GPU resources on the host at the stated dimensions. It
excludes the rest of the process. Use the [benchmark commands](BUILD.md)
for matched, full-resolution comparisons.

## Terrain, water and fishing

The Mac rendered six matched checkpoints per quality preset with the
Metal debug layer off. Each view warmed for ten frames, then recorded
90 command-buffer timings. The drawable was 2034 × 1398. The table gives
median GPU time in milliseconds for four representative views.

| Preset | World pixels | Forge road | West road | Parry | Minnow bend |
|---|---|---:|---:|---:|---:|
| 0 | 1220 × 839 | 0.162 | 0.134 | 0.132 | 0.346 |
| 1 | 1627 × 1118 | 0.387 | 0.382 | 0.377 | 0.685 |
| 2 | 2034 × 1398 | 0.786 | 0.782 | 0.805 | 1.149 |
| 3 | 2288 × 1573 | 1.061 | 1.056 | 1.117 | 1.520 |

At High the p95 was 0.824 ms on the forge road and 1.397 ms over the
river. A separate matched test with the ground material alone moved the
forge road median from 0.669 to 0.746 ms. The terrain mip chain added
about 5.4 MiB to Metal on the Mac without a new recurring upload. The
fishing view now submits 12,812 triangles, up from 11,619. Filtered
reflections are a significant part of the additional cost in this
water-dominated view. The full 800 × 550 validation run peaked at
85 MiB of Metal allocations. These results do not establish phone timing.

Profiles now associate each GPU time with its submission number. With
profiling enabled, the physical build also collects asynchronous drawable
timestamps in a bounded ring. The CSV reads eight frames behind and
reports unavailable and zero timestamps separately. The simulator SDK
omits this facility. Its submitted rate uses the display-link intervals.

## Sustained simulator session

On the Duo simulator the terrain and water revision `d5d72543` ran
`DF_SESSION_SECONDS=480` on the fresh journey. The test alternated
camera headings, jumped every fourth cycle in Brindlewick and then
continued through the chart, journal and save. At High, 2034 × 1398,
the 530.50-second log contained 31,800 callbacks and 11,684,352 queued
samples. During 487.83 seconds on the play page the app submitted 29,264
frames (59.99/s), with four callback gaps above 1.5 times the target.
CPU p95 was 2.06 ms and matched GPU p95 was 0.56 ms. Peak sampled RSS
was 364.5 MiB, with medians of 364.4 early and 350.1 late. This was a
simulator session with no drawable presentation timestamps.

## Architecture and foliage

Repeating the six-view benchmark after the village work yielded the
following median GPU times in milliseconds on the Mac. Each cell uses
90 samples at the same scale and camera as the previous table.

| Preset | Forge road | West road | Parry | Minnow bend |
|---|---:|---:|---:|---:|
| 0 | 0.191 | 0.137 | 0.151 | 0.473 |
| 1 | 0.465 | 0.469 | 0.492 | 0.631 |
| 2 | 0.904 | 0.930 | 0.964 | 1.177 |
| 3 | 1.215 | 1.227 | 1.283 | 1.542 |

High added 0.118 ms at the forge and 0.148 ms on the road. High p95
was 0.926 ms and 1.168 ms respectively. The village grew from 134,168
to 180,525 triangles before visibility selection. Welded vertices grew
from 4,955 to 6,656 KiB. The forge view submits 51,089 triangles.
The second swatch adds about 5.3 MiB including its mip chain.

### Nearby tree geometry

The Hearthvale pass on High and Ultra uses two shared meshes. One
adds 36 triangles per fir tip, the other 56 per leafy tip. The trunk
and the parent crown still own the distance and camera tests. The
sprays shrink during the last 4.55 metres of a 13.5 or 17 metre reach.
Two instanced draws at most submit the color pass. The same instances
cast into both existing shadow maps. The lower presets skip these draws.
The village and 36-page cache reserve about 1.2 MiB of CPU memory
for packed tip positions and colors.

The High cottage porch grew from 64,718 to 75,050 triangles, 51 to
53 calls. In 18 matched Mac views at 2034 × 1398, 38 warmed samples
before and 48 after, the largest increase in median GPU time was
0.030 ms on the west road. The rain and parry checks each added
0.025 ms. Simulator tests ran concurrently. These comparisons
measure the host. Check sustained frame delivery separately on the phone.

## Lamps, smoke, fire and impact light

Median GPU milliseconds for 90 warmed samples on the same Mac and views.
Every preset draws the effect sprites, while the lowest omits local lighting.

| Preset | Forge road | West road | Parry | Minnow bend |
|---|---:|---:|---:|---:|
| 0 | 0.199 | 0.150 | 0.161 | 0.271 |
| 1 | 0.542 | 0.473 | 0.593 | 0.649 |
| 2 | 1.009 | 0.932 | 1.129 | 1.207 |
| 3 | 1.346 | 1.237 | 1.516 | 1.574 |

At High the cost rose by 0.105 ms at the forge with 38 sprites and
two lights. The parry with 28 sprites and two lights rose by 0.165 ms.
The p95 values were 1.056 and 1.236 ms. The road has no active sources
at the sampled spot. Its median moved by 0.002 ms. The capture runner
reports Mac timings, without a phone display, battery or thermal load.

## Traveler and character finish

Median GPU milliseconds for 90 warmed samples on the Mac with the new
expression atlas, close character meshes and equipment lighting.

| Preset | Forge road | West road | Parry | Minnow bend |
|---|---:|---:|---:|---:|
| 0 | 0.202 | 0.151 | 0.165 | 0.276 |
| 1 | 0.556 | 0.491 | 0.612 | 0.647 |
| 2 | 1.028 | 0.956 | 1.141 | 1.219 |
| 3 | 1.367 | 1.268 | 1.537 | 1.594 |

High submitted 52,028 triangles at the forge and 36,310 at the parry.
Those views gained 965 and 1,142 triangles, respectively. The High p95
times were 1.124 and 1.176 ms. The larger face texture added about
11 MiB of Metal allocation. Look for an improvement in conversation and
in the traveler's eyes, boots, clasp, blade and hair during play.

## Two shadow ranges

Same six views and ticks before and after, 120 warm samples per view.
Release-like offscreen Metal on the Mac at 2034 × 1398, High, API validation
off. GPU medians and the new p95 are in milliseconds.

| View | Prior median | Two ranges | New p95 |
|---|---:|---:|---:|
| Parry | 1.146 | 1.219 | 1.255 |
| Market river | 1.220 | 1.293 | 1.711 |
| West road | 0.956 | 1.029 | 1.054 |
| Bellkeeper | 0.954 | 1.022 | 1.048 |
| Forge | 1.025 | 1.103 | 1.137 |
| Village river | 1.218 | 1.296 | 1.654 |

Before rounding, median cost rose by 0.067 to 0.079 ms. The [west road comparison](gallery/README.md#shadow-detail)
shows the change at the archer's shoulder. Two 1024-square 16-bit maps
occupy 4 MiB, the same raw storage as the old 1024-square 32-bit map.
Ultra uses two 1536-square maps for 9 MiB. The number of rasterized
shadow triangles increases. In the host village check, layered rendering
submitted both maps in 70 draws, compared with 140 on the separate path.
The counters include both instances in `shadow_triangles`. The new
`shadow_levels` column records how many maps were actually rendered.

## Ground cover

The same routes, ticks, quality settings and 120 samples as the shadow
comparison, measured on the Mac with API validation off. High times are in
milliseconds. Counts include the offscreen margin for wind and shadows.

| View | Plants High / Ultra | Prior median | New median | New p95 |
|---|---:|---:|---:|---:|
| Parry | 139 / 236 | 1.219 | 1.225 | 1.254 |
| Market river | 68 / 149 | 1.293 | 1.299 | 1.327 |
| West road | 100 / 188 | 1.029 | 1.030 | 1.061 |
| Bellkeeper | 40 / 55 | 1.022 | 1.020 | 1.048 |
| Forge | 66 / 161 | 1.103 | 1.105 | 1.133 |
| Village river | 68 / 149 | 1.296 | 1.301 | 1.330 |

The differences in unrounded medians are small enough to include run
variation. Ultra median GPU time ranged from 1.345 to 1.689 ms. Both
smaller profiles had zero plant instances in all six views. The profiler
records `plants` and `plant_draws` separately from the full triangle totals.

Changing the order of the folded flower triangles lets the existing terrain
packer reuse the preceding edge. Windmere fell from 3553 to 3379 KiB
within its 3584 KiB vertex budget. The village used 550,005 of 600,000
static corners in the host test. The per-page peak remained 7945 triangles.

## Weather and camera

The weather comparison uses 14 named scenes from `weatherbook`,
`livingday` and `snow`, 120 samples per scene on each of the four
presets. The Mac rendered a 2034 × 1398 drawable with validation off.
The table gives GPU time in milliseconds on High. The reference uses
the same camera script before the new sky and precipitation.

| View | Weather instances | Prior median | New median | New p95 |
|---|---:|---:|---:|---:|
| Patrol | 0 | 0.935 | 1.024 | 1.045 |
| Rain at noon | 257 | 0.964 | 1.084 | 1.107 |
| River in rain | 285 | 1.009 | 1.094 | 1.130 |
| Fishing | 83 | 1.359 | 1.410 | 1.637 |
| Evening street | 0 | 0.909 | 0.997 | 1.018 |
| Snowman | 102 | 0.882 | 0.970 | 0.992 |

The largest scene median was 1.410 ms on High and 1.807 ms on Ultra.
The two lower tiers submitted no extra weather instances. The High
and Ultra skies use about 6 MiB of mipmapped textures. The
`precipitation` counter is part of the total `particles` count.

A separate High comparison isolated the impact height cache. It left
all 39,809,448 pixels across the 14 views unchanged. Median CPU submission
fell from 0.216 to 0.185 ms at noon, 0.195 to 0.152 ms by the river and
0.132 to 0.096 ms during fishing. These are warm static camera samples.
The [motion check](BUILD.md#comparing-motion-at-60-and-120-hz) tests
moving scenes independently of submission time.

## Map art and facial ink

At the nearest 128 m zoom the chart has 768 source texels vertically,
up from 176. It fills in actual paths, bridge planks, rooftops and groves.
The first map and expression pass took the two payloads from
12,782,592 to 13,319,552 bytes in the bundle including the mip chains.
The later eyelid pass adds 1,958,400 bytes. The total is now
15,277,952 bytes with the same four mip levels in the face sheet.

| Image | Previous storage in the bundle | First ASTC pass |
|---|---:|---:|
| Map | 3,345,408 | 10,186,112 |
| Eye and mouth atlas | 9,437,184 | 3,133,440 |

With the new chart held constant, compressing the face sheet reduced
peak tracked Metal allocation from 153,760 to 144,368 KiB on the six
matched character routes at 2034 × 1398. Across 24 matched captures,
81,509 of 68,244,768 pixels differed. The largest channel difference was
57 at the edge of an expression. In the Pip close-up, 13 pixels differed
by 20 or more. The changes are lossy. Inspect the eye glints, lashes and
the lip line during dialogue on the phone.

At the same wide 928 × 480 High profile, peak tracked Metal allocation for
all 176 routes was 110,672 KiB with the two compressed textures. The previous
wide run used 112,192 KiB. The new charts leave about 1.5 MiB more headroom
in this workload despite the increase in source resolution. Other changes
between the runs included larger People and Places rows.

## Fabric, quiver and in-pixel terrain filtering

Ten matched views cover the forge, village, rain, road, combat and
fishing. The earlier pass used 100 samples per view. The new pass used
130, both after ten warm frames. Values below come from the Mac. The
slowest median and 95th percentile are maxima across the ten views.
Differences of a few hundredths of a millisecond vary between runs.

| Preset and pass | Slowest median GPU ms | Highest GPU p95 ms | Peak tracked KiB |
|---|---:|---:|---:|
| High before | 1.420 | 2.185 | 142,048 |
| High after | 1.391 | 1.974 | 142,688 |
| Ultra before | 1.826 | 2.874 | 153,888 |
| Ultra after | 1.816 | 2.402 | 154,528 |

On the west road at 2034 × 1398, the cloth and leather add 784
triangles, one draw and 48,432 uploaded bytes. Median GPU time there
changed from 1.160 to 1.181 ms. Ultra renders 2288 × 1573 internally.
It adds 2,200 triangles and 133,392 uploaded bytes in that scene. Its
median GPU time changed from 1.478 to 1.512 ms. Both presets add
640 KiB of tracked Metal allocation at peak. The bounded CPU scratch
arrays hold another 480 KiB. Measure sustained device power and motion
before considering Ultra as a default.

## Accessory preview

After warmup, 90 High draws of each view on the Mac at 2034 × 1398
gave a median GPU time of 0.398 ms for `adventure/wardrobe` and 0.402 ms
for `muddyshow/thinkingItOver`. The 95th percentiles were 0.414 and
0.412 ms. At Ultra, 2288 × 1573, the respective medians were 0.476
and 0.488 ms and the 95th percentiles were 0.497 and 0.494 ms. Both
hardware paths produced identical High PNG files. The two-light setup
reuses the outdoor allocation. These times measure offscreen work on
the Mac. They do not establish a frame budget for the physical Duo.

## Audio work per buffer

The previous three 384-frame buffers held up to 52.24 ms of mono audio.
Three 256-frame stereo buffers now hold 34.83 ms of source audio. Actual
latency also depends on the output route and system buffering. On the
development Mac, 15,000 stereo calls took 0.08236 CPU seconds, averaging
5.49 microseconds per call. Mixer state occupied 35,648 bytes.

With `DF_PROFILE=1`, the CSV counts successfully queued frames, frames
with nonzero samples and frames with channel separation. It records
queue starts, errors, worst mix time and refill gaps longer than the
entire source queue. A long interval merits investigation. Callback
batching and the route's own buffering can affect these measurements.

Use `audio_peak_run`, `audio_peak_call` and `audio_peak_phase` to locate the
largest playback interval. The first two count from one. The phase follows
the Priming, Starting, Running, Pausing, Paused order from zero. The
`audio_paused_*` fields capture buffers still arriving after pause begins.
`audio_first_us` includes the queue start call and the wait for a first
return. `audio_device_io_us` is the session's reported I/O buffer duration.
Neither value measures the time from tapping the screen to hearing a sound.

## Window light and richer rooms

Fourteen matched views of the cottage and Copper Kettle, 90 warmed
pictures at each setting on the development Mac. Each value in the
last two columns is the largest of the 14 per-view measurements.

| Preset and world | Kettle triangles | Kettle median GPU ms | Max median GPU ms | Max p95 GPU ms |
|---|---:|---:|---:|---:|
| High 2034 × 1398 before | 9,044 | 0.990 | 1.038 | 2.088 |
| High with mill windows | 18,922 | 1.214 | 1.257 | 1.750 |
| Ultra 2288 × 1573 before | 10,472 | 1.417 | 1.477 | 2.096 |
| Ultra with mill windows | 20,402 | 1.705 | 1.779 | 2.325 |

The Kettle retained eight scene draw calls. The extra window shadows
use the two existing sun maps. The resident geometry for nine pinned
rooms grew from 2,407 to 2,890 KiB. The new shader has a separate Metal
pipeline so open country and water never evaluate the window code.
The p95 measurements include normal Mac scheduling variance. Repeat
this comparison on the phone to establish the cost on its GPU.

## Nearby people and creatures

Offscreen Metal, same 25 saved views per quality, 80 warm frames per
view before the rig pass and 90 after. Timings here are Mac GPU times.
The table isolates `trail/goldroad`. Uploads cover frame geometry.
The cost of populating the mesh cache falls on first use.

| World | Triangles | Draws | Bytes per frame | CPU median ms | GPU median ms | GPU p95 ms |
|---|---:|---:|---:|---:|---:|---:|
| High 2034 × 1398 before | 39,374 | 65 | 371,940 | 0.111 | 1.198 | 1.311 |
| High after | 48,710 | 66 | 295,532 | 0.105 | 1.219 | 1.331 |
| Ultra 2288 × 1573 before | 43,514 | 65 | 461,380 | 0.150 | 1.542 | 1.753 |
| Ultra after | 52,850 | 66 | 384,972 | 0.144 | 1.576 | 1.806 |

Across the 25 views the largest GPU p95 rose from 1.578 to 1.664 ms
on High and 2.110 to 2.151 ms on Ultra. Peak Metal storage grew by
2,736 KiB at either quality. A Release trace with `DF_PROFILE=1` now
reports `rigs`, `actor_triangles`, `mesh_kib` and `rig_bytes` for
this batch. Use these counters to investigate first encounters or
crowded views on the phone. They exclude separately drawn equipment.

## Cover depth and suspended frames

On the Mac, a 2034 × 1398 final depth texture accounted for 11,392 KiB.
The cottage exit test measured 142,208 KiB of Metal allocations with
private depth and 130,816 KiB with depth on the tile. Releasing transient
frame resources left 84,176 KiB in both cases. This comparison includes
the host's offscreen color texture. The phone uses a drawable.

| Offscreen field run with Metal validation | Peak footprint | Peak resident |
|---|---:|---:|
| Original test and private depth | 632.2 MiB | 408.7 MiB |
| Per-frame autorelease, recovery checks and private depth | 393.9 MiB | 170.5 MiB |
| Same test with tile depth | 366.9 MiB | 170.5 MiB |

These are single-run Mac process readings from `/usr/bin/time -l`. The
large difference in resident memory comes from draining Objective-C
temporaries in the command-line test. UIKit already cycles autorelease
pools. Use the Metal allocation difference to compare the two depth modes.

## Interior lighting across the campaign

On December 31 the Mac Metal host rendered 122 first playable interior
views at 2034 × 1398 on High with validation enabled. Both runs used
the same camera correction, routes, ticks, cover insets and 32 warmed
frames per view. Each column represents 3,904 frames of a fixed state.

| Measurement | Before room lighting | With room lighting and upholstery |
|---|---:|---:|
| Views with both 1024² maps | 2 | 122 |
| Views with at least one local light | 73 | 122 |
| Median CPU submission | 0.128 ms | 0.158 ms |
| Median GPU | 0.818 ms | 1.417 ms |
| GPU p95 | 1.139 ms | 2.171 ms |
| Peak tracked Metal allocation | 126.5 MiB | 128.2 MiB |

The new relief sheet takes 1,398,128 bytes including its mip chain.
The new capture registered window projections in 74 rooms and fixed
sources in 108. High used four lights in 97 entries, three in 12,
two in nine and one in four. The central field's median change in
mean luminance was −5.9 levels out of 255. The tail includes other
host activity. Use these figures to compare rendering cost. Sustained
frame delivery on the phone still needs a trace from a dungeon session.

### Warm Rock nest close-up

Mac Metal replay of `warmrock/whatWouldItLike` on December 31, cover
layout, ten warmup draws. Resolution refers to the world target. The
buttons stay at 2034 × 1398. The table reports per-picture GPU time.

| Quality | World pixels | Samples | Triangles | GPU median | GPU p95 |
|---|---|---:|---:|---:|---:|
| Low | 1220 × 839 | 90 | 20,545 | 0.156 ms | 0.164 ms |
| Balanced | 1627 × 1118 | 90 | 20,785 | 0.790 ms | 1.016 ms |
| High | 2034 × 1398 | 144 | 32,365 | 0.963 ms | 1.036 ms |
| Ultra | 2288 × 1573 | 144 | 36,433 | 1.290 ms | 1.406 ms |

The five woven baskets share the room buffer. In the High comparison,
the room grew from 453,736 to 613,750 bytes within the 720,896-byte
limit. With the earlier nest and per-frame lining the same view took
0.962 ms median and 1.012 ms p95. Submission for the new mesh took
0.193 ms median. Keep `DF_REPORT_ROOMS=1` on a replay to see build,
upload and byte counts when the cache loads a room.

## Island sky rendering

A single far-plane triangle replaces 120 triangles from 60 horizontal
strips on the ten island backgrounds. The star and puzzle layers still
draw independently. On High the matched flight frame submitted 119
fewer triangles and about 7 KiB less vertex data. The lower two tiers
use the same gradient without either panorama texture.

December 31 Metal host, 2034 × 1398 output. Across 33 checkpoints of
`hereicome`, the median whole-frame GPU times for Low, Balanced, High
and Ultra were 0.181, 0.463, 0.936 and 1.204 ms. Each view had eight
measured frames, ten for High. The figures cover the complete scenes
in that sample. They do not measure phone presentation or battery use.
See [sky checks](VALIDATION-1.x.md#island-skies).

### Floor shading in enclosed rooms

At 2034 × 1398 on the Mac Metal host, 24 warm High frames for each of
122 first visits gave 2,928 matched frames. Median CPU submission went
from 0.157 to 0.152 ms, GPU median from 1.407 to 1.425 ms and GPU p95 from
1.707 to 1.774 ms. Peak Metal allocation went from 128.2 to 128.8 MiB.
These figures measure repeated draws and exclude room construction.
Measure frame delivery on the physical cover separately.

The visibility data used 16,384 to 65,536 bytes per room, median 49,920.
The mesh takes priority within 720,896 bytes. Hushwater used 672,704
bytes for geometry and 43,264 for the adapted field. Run the
[room sweep](VALIDATION-1.x.md#interior-coverage) with `DF_REPORT_ROOMS=1`
for per-room bytes and construction time.

## Cottage doorway framing

In the cover host test, the game camera stops 1.648 m from Scout at the
cottage doorway. The rendering pass lifts the eye where there is clearance
and keeps it below the cedar trim. At that position the projected span
from the ground to 2.07 m changed from 66.1% to 54.9% of screen height.
The feet moved from 107.1% to 91.2% measured from the top. The 55-tick
walk back into the orchard had a maximum camera step of 0.0733 m, a
maximum tilt change of 0.0121 radians and a maximum lens scale change of
0.0158 per tick. The render eye matched the game camera again at 4.45 m.
See [both weapons at the door](gallery/README.md#leaving-hillside).

## Glazed rooms

The next High run on the Mac used the same 122 arrivals and 24
measured draws per arrival as the floor shading run. The two maps
remained 1024². Window projections increased from 74 to 80 rooms
and fixed light sources from 108 to 117. The Mac host reported
0.146 ms median CPU submission, 1.499 ms median GPU, 1.769 ms GPU
p95 and 128.8 MiB peak Metal allocation. This includes the closer
camera work since the floor shading measurement. Treat the comparison
as a cost for that group of changes. Check physical frame delivery
with a long visit below deck and in the choir.

The separate Ultra run used 1536² maps and eight measurements per
room. All 122 entries passed. The host reported median GPU time of
1.924 ms, GPU p95 of 2.396 ms and 140.4 MiB peak Metal allocation.
Its additional 24 time-of-day pictures also passed.

## Near hairstyles

The Metal figure cache keeps the existing 16 bytes per corner and
1,680 bytes per pose. The knot transfers the color of 32 detached
triangles to the hair before upload. After subdivision this removes
128 triangles per near knot mesh
from both the visible and shadow geometry. The four tip transforms
use existing palette space, with no additional draw call or texture.
The fitting room records head-relative tip displacement for each
style. In the still previews the three loose styles moved about
10–14 mm and the other four stayed fixed.

## Reflections and raised floors

At 2034 × 1398 on the Mac Metal host the original 122 entry views at
High used 1.498 ms median GPU time. With reflections and ramp-aware
contact shading they took 1.804 ms across the same 2,928 warm frames.
The 95th percentile went from 1.863 to 2.208 ms. Median CPU submission
was 0.149 and 0.148 ms respectively, with peak Metal storage unchanged
at 130.8 MiB. Shorter rays on wood and slate saved a median 0.025 ms
per room across 26 rooms but lost visible detail. High keeps seven
steps plus two refinements. Ultra can take ten steps.

After assigning the loom ribbons to the woven material, the stability
run with 4,880 warm frames, including GPU readbacks, reported a
1.813 ms median and 2.725 ms p95. Ultra, measured separately across
976 warm frames, used 2.321 ms median, 2.869 ms p95 and peaked at
142.4 MiB. These are host timings. A sustained physical cover sample
is still needed for the new lighting.

## Dust in projected light

At 2034 × 1398 the Mac replay captured 122 arrivals with the Metal debug
layer. The High run used 2,196 warm frames. CPU submission median was
0.161 ms, GPU median 1.806 ms, GPU p95 2.086 ms and peak Metal storage
130.8 MiB. The corresponding earlier run used 130.8 MiB. Its GPU median
was 1.845 ms. Other workloads differed between runs, so the difference
does not establish a speed change. Ultra used 4,392 frames and reached
a 2.328 ms GPU median and 2.876 ms p95 with 142.4 MiB peak.

The six dedicated daylight views submitted 3–119 window particles at
High and 8–193 at Ultra. The shader then applied frame, scene and
shadow occlusion. Only a subset of the submitted points can be visible.
The [comparison](VALIDATION-1.x.md#december-31--dust-in-the-window-light)
also checks the rendered pixels.

### Offscreen obstructions between lights and surfaces

During room construction the renderer clips stationary faces against
eight height bands 40 cm apart above the walkable floor. Each texel
packs one bit per band. The height bands follow the ramps and allow
a gap under a bench. High and Ultra trace three or five positions
between a bright lamp and its receiver, including the reflected lamp.
One Metal gather at each position retrieves the adjacent columns. The
shader interpolates the visibility in three dimensions and combines it
with the existing camera-depth test. A single lamp whose largest
possible change is below 1/255 skips the additional trace.

The first attempt doubled the floor allocation and reduced the floor
resolution in three rooms. Packing the bands preserved all 122 original
sizes. Each lamp volume costs 2,304 to 9,216 bytes, median 6,400. The
nine pinned rooms grew by 24 KiB. The largest cached mesh with both
fields was 720,662 bytes in the Low Crypt. The cap remains 720,896
bytes and all four on-demand slots share the same 2 MiB. Construction
of 115 on-demand rooms including revisits took a median 0.86 ms and
p95 1.75 ms on the Mac, up from 0.52 ms and 1.26 ms.

At 2034 × 1398 on High, the initial 3,904 warmed draws across 122 first
visits took 1.844 ms median GPU time and 2.811 ms p95. The final pass
used 4,392 warmed draws and took 1.985 ms median and 2.965 ms p95.
Peak Metal allocation increased from 131.8 to 132.0 MiB. Ultra used
2.617 ms median, 4.111 ms p95 and 143.6 MiB. The Mac also ran simulator
journeys. Long physical sessions in these rooms remain to be measured.

### Haptic requests in the frame trace

`touch_cues` records the UIKit requests since the previous frame as
a bit mask. The bits are 1 for stick sprint, 2 for a Guard skill,
4 for a weapon, 8 for lowering the bow, 16 for draw strength, 32 for
the Bell maul and 64 for switching haptics back on. Menu preferences
start enabled. A selection tick suppresses other selection ticks for
75 ms. The stronger draw and maul cues follow the simulation's rising
edge while that control is down. Simulator traces verify requests.
The phone and its system settings determine the physical response.

## Windows and wall geometry in the late game

The Abbey, works and palace add shaped sills, raised trim and leaded
glass in the existing room mesh. The plumb vault and the court also
extend their walls and piers to the lower floor. The new inner sheet
sits 3 mm behind the window shadow plane to keep the pane from blocking
itself. The metal strips follow the glass with a filter matched to the
projected width of a pixel. The original puzzle geometry remains live.
In these twelve rooms only, the opaque haze distance follows the
longer room dimension. A 32 m cutoff hid the far banners before.

The room catalog now retains up to 48 light sources per interior and
considers up to 32 openings. The palace has 28 windows and 16 new
pendants across four walls. The Metal light budget stays at four on
High, six on Ultra. The cache for the Inverted Court grew from 290,648
to 515,344 bytes. The plumb vault grew from 92,974 to 189,222 bytes.
The Low Crypt remains the largest at 720,662 bytes.

The twelve High entry views together drew 252,707 triangles, up from
224,680. The first 432 warmed High draws with the new windows took
2.405 ms median GPU time, p95 4.001 ms. The earlier matched set took
2.024 ms median, p95 3.101 ms. All 122 High arrivals together took
2.188 ms median and 3.721 ms p95 over 4,392 draws. Ultra took 2.904 ms
median and 5.048 ms p95 over the same count. Peak Metal allocations
were 131.9 and 143.5 MiB. The Mac also ran other validation during
these samples. Use an on-device trace to assess the frame budget.

## Definitive Edition before the Brass keeper detail pass

The 2.0 Release measurement on the Duo simulator ran 5,340 game
ticks in 89.09 s at 2,034 × 1,398. There were 5,271 callbacks, 879
playable vault samples and 411 facing the keeper. Peak fight geometry
was 34,531 scene triangles. Peak resident memory was 274.8 MiB.
The audio queue reported 1,960,192 samples and zero errors.

| Frame population | Interval p95 | Simulation p95 | Draw p95 | GPU p95 | Drawable wait p95 |
|---|---|---|---|---|---|
| Vault | 16.667 ms | 0.195 ms | 1.286 ms | 0.517 ms | 0.070 ms |
| Brass keeper | 16.667 ms | 0.220 ms | 1.360 ms | 0.516 ms | 0.073 ms |

The simulator's 60 Hz callbacks do not measure the physical display.
Use the same recorded campaign for the next pair.

## The den and both hunts

Mac Metal, January 1 UTC. High at 1080 × 742 with validation and the
separate shadow passes. Each row compares the same 60 Hz ticks in
`basePack44` and `pack44k`. The camera, traveler, area and page match
on all 1,995 pairs. The baseline uses the earlier models from
`493bce6c` with the same separate shadow path. These are single runs.

| Scene | Pairs | Median GPU ms before → after | P95 GPU ms before → after | Peak triangles before → after | Peak Metal KiB before → after |
|---|---|---|---|---|---|
| Greeting through the lamp | 1,065 | 1.851 → 1.873 | 2.491 → 2.596 | 66,114 → 67,439 | 118,464 → 118,976 |
| Kevin | 318 | 2.026 → 2.056 | 2.905 → 2.838 | 61,856 → 62,398 | 119,296 → 119,296 |
| Field hunt | 352 | 1.764 → 1.803 | 2.503 → 2.586 | 58,836 → 63,104 | 113,824 → 114,336 |
| Eastern hunt | 260 | 1.847 → 1.844 | 2.581 → 2.628 | 47,874 → 52,750 | 119,296 → 119,296 |

The largest observed p95 increase was 0.105 ms. Individual frames
use 2,354 or 6,002 authored faces per wolf. The den loses one duplicate
pup during the escort, and friendly first-person greetings clear the
aiming dot. See [the film](gallery/README.md#dumpling-and-the-ash-wolves)
and [motion checks](VALIDATION.md#four-paws). Measure the actual Duo
separately.

## Bell road tracking cameras

January 1 UTC, High at 1080 × 742, Mac Metal with validation.
The first captures predate the market fix. Compare the three fixed
tracking views of [the same road](VALIDATION.md#weight-on-the-road).
All 832 rows per view matched tick, area, location, camera, yaw and
pitch. The ordinary chase view changed at the post on 52 rows and
is excluded from this comparison.

| View | GPU median before / after, ms | GPU p95 before / after, ms | Peak Metal KiB before / after |
|---|---:|---:|---:|
| Right | 1.841 / 1.865 | 2.537 / 2.882 | 114608 / 114608 |
| Front | 2.096 / 2.101 | 2.707 / 2.771 | 114608 / 114608 |
| Rear | 1.812 / 1.810 | 2.480 / 2.502 | 115632 / 115632 |

One pass per camera. The right view p95 rose by 0.345 ms.
GPU samples include other scene work and cannot isolate the CPU cost
of the gait. Repeat on the Duo before drawing conclusions about energy
or frame pacing.

## Shield on the bridge

January 1 UTC. Fixed front camera, 1080 × 742 High, Mac Metal with
validation. All 156 [comparison frames](gallery/README.md#shield-on-the-bridge)
matched position, tick and camera. GPU median and p95 were 1.143 and
2.350 ms before, 1.135 and 2.423 ms after, peak 79,487 triangles and
114,608 KiB reported Metal allocations on each run. Short single passes.
The largest improvement was the [ankle path](VALIDATION.md#shield-on-the-bridge).

## Changing displays

Duo simulator, iOS 27.3, High. [Tests and executable identifiers](VALIDATION.md#changing-displays).
Cover was 678 × 466 points, safe 594 × 432 with 84 points on
either side depending on orientation and 34 at the bottom. The
drawable and scene were 2034 × 1398. Open was 951 × 669 points, safe
951 × 635, drawable 2853 × 2007, scene 2443 × 1719 under the existing
pixel limit. The simulator reports a 60 Hz maximum. It exposes neither
presentation times nor useful Metal allocation totals here. These are
short process samples from the simulator. Take separate physical timings.

| Journey | Observed size changes | Elapsed | Peak RSS | Audio observations |
|---|---:|---:|---:|---|
| Bell road, cover only | 0 | 54.52 s | 271.5 MiB | One start, no errors or long gaps |
| Bell road, open only | 0 | 54.69 s | 394.6 MiB | One start, no errors or long gaps |
| Vault with new Stop | 5 | 89.14 s | 402.6 MiB | One start, longest active gap 21.607 ms |
| Bell road, encoder diagnostics | 3 | 54.58 s | 396.5 MiB | One start, one 112.481 ms refill gap |
| Bell road, diagnostics off, repeat | 3 | 54.88 s | 391.3 MiB | One start, longest active gap 21.679 ms |

The diagnostic retry used separate shadow passes and private depth.
Frame 684, tick 690, first reported the long gap. The cover first
appeared at frame 704, tick 724. The order alone cannot identify the
cause. The repeat also omitted live screenshot requests. Check actual
listening during physical changes. The failed open run at tick 72 remains a
failure. Long runs are required to measure retained memory.

## At the map desk

Metal host on the Mac, 2027-01-01 UTC. High at 864 × 594, 60 Hz
sampling, 30 warm-up ticks, Metal API validation and encoder diagnostics.
Normal HUD. Read back BGRA into a sink, without a video encoder. For
each camera run old, revised, revised, old twice. Each run verified
3,942 ticks and 17 markers. Check the camera, traveler, pose clock,
actor count, vegetation and precipitation against the same ticks.
The [movie](gallery/README.md#at-the-map-desk) omits the HUD in
separate captures.

| View | Version | Frames across four runs | GPU median / P95 ms | Peak triangles | Peak Metal KiB |
|---|---|---:|---:|---:|---:|
| Front, looking down the road | `b91a4943` | 960 | 0.443 / 0.486 | 63,765 | 110,928 |
| Front | Revised | 960 | 0.440 / 0.476 | 63,765 | 110,928 |
| Left, turning and waving | `b91a4943` | 872 | 0.497 / 0.870 | 70,827 | 110,944 |
| Left | Revised | 872 | 0.499 / 0.537 | 70,810 | 110,944 |

Reference probes on the earlier renderer supplied the fixed camera
and joint trace. Executable SHA-256 prefixes were `d579944168f252bc`
and `f3e92297fb3a8cee` with the same `f8bef71bf7c7b35d` Metal library.
The first recordings with different lossless encoders varied widely.
Front median was 0.804 vs 1.387 ms, left 1.425 vs 1.554 ms. Keep those
apart from the repeated measurements. The latter show close medians
and variable tails. They establish neither a speedup nor the phone's
frame pacing, CPU cost or resident memory. Recheck on device.

## The mantle and Knot

January 1 UTC. Mac Metal High, 864 × 594, warmup 30, play HUD omitted
on both versions. The [same 644 pictures](VALIDATION.md#the-mantle-and-knot)
ran in order old, new, new, old for each camera, with validation
enabled, frame data discarded after readback, no video encoder.
Each row pools two runs. GPU times use the host completion trace.
Memory shows the highest resident size reported by `time -l` and
the highest reported Metal allocation during the entire replay.

| Camera | Version | Median / P95 GPU ms | Peak triangles | Resident / Metal MiB |
|---|---|---|---|---|
| Gameplay | `6c11164e` with probes | 0.458 / 0.529 | 73,841 | 166.17 / 108.83 |
| Gameplay | Revised | 0.464 / 0.524 | 75,493 | 166.11 / 108.83 |
| Over shoulder | Earlier | 0.441 / 0.704 | 69,080 | 166.11 / 108.83 |
| Over shoulder | Revised | 0.450 / 0.497 | 70,732 | 166.09 / 108.83 |

Executable and shader library SHA-256 prefixes were `f92ece54bba641ce`
and `f8bef71bf7c7b35d`, then `b755036d3064fb01` and `b4ea8973744fb1b1`.
Both medians increased slightly. The P95 change varies by camera.
Recheck on both physical displays before drawing conclusions about
frame pacing, latency, temperature or battery use.

## Guarded bite and clockwork rush

January 1 UTC. Mac Metal with API validation, 864 × 594, High, one
sample per tick after 30 ticks of warm-up. Same positions and camera
fields as the [films](gallery/README.md#the-ford-and-the-winding-key).
The profile uses the fixed side camera, without HUD. The 60 Hz inputs
were captured at different times. Each arrow compares the earlier
carving with the new one. The last column is the process peak reported
on the **whole replay** in KiB. It includes the change to the terrain
queue on the title. The original maul capture was longer. Only the
listed common interval counts in the first three columns of measurements.

| Route, lens and ticks | Peak triangles | Peak shadow triangles | GPU median / p95 ms | Peak Metal KiB |
| --- | ---: | ---: | --- | ---: |
| Guard, play 3382–3683 | 58,720 → 61,476 | 116,726 → 122,238 | 1.468 / 3.453 → 1.446 / 3.733 | 111,888 → 112,384 |
| Guard, profile 3382–3683 | 64,710 → 67,066 | 128,870 → 133,582 | 1.467 / 2.669 → 1.448 / 3.444 | 111,376 → 111,360 |
| Maul, play 3102–3269 | 58,601 → 61,394 | 116,180 → 121,766 | 1.421 / 3.436 → 1.396 / 3.418 | 111,936 → 111,440 |
| Lane, play 2236–2388 | 24,020 → 28,208 | 47,028 → 55,404 | 0.989 / 2.720 → 1.051 / 2.825 | 109,760 → 108,656 |
| Lane, profile 2236–2388 | 23,710 → 27,898 | 46,826 → 55,202 | 0.963 / 2.225 → 1.005 / 3.134 | 109,760 → 108,656 |

The spring, revolving key, ankle and shoulder pieces are most expensive
in the close lane. Its p95 increased by 0.909 ms in this sample. Repeat
on both physical displays before accepting that cost. The low pair
uses 3,268 sentry and 3,959 pup triangles, the close pair 5,920 and
7,962. Each has the same joint count and uses the same shadow pose.
[Stress and rate checks](VALIDATION.md#guarded-bite-and-clockwork-rush).

## Sailback baseline

The build with [the new reward card](VALIDATION.md#the-first-whistle)
caps the `SKY_LIFT` page at 60 Hz in the app. Test the rendering path
independently at 120 Hz with `tools/ios/motion.sh`. Mac Metal High,
864 × 594, 30 warm-up ticks, same `sail` pilot with validation on.
Count consecutive identical frames from raw readback before encoding.

| Marker | Ticks before / after | Frames at 120 Hz | Repeated pictures | Peak triangles |
|---|---|---|---|---|
| gather | 69 / 351 | 840 | 420 | 40,424 |
| liftOff | 119 / 534 | 1,306 | 653 | 32,834 |
| rideAlong | 355 / 295 | 1,300 | 650 | 38,942 |

The eye position also repeated once per game step on all three clips.
The corresponding 60 Hz recordings had no repeats. Peak reported Metal
allocation was 113,008 KiB per run. The clips measure pose sampling
and frame contents. Phone display cadence and cost require a device.

## Crossing the valley

Matched Mac runs at the [baseline](#sailback-baseline) settings,
including GPU readback. The [film](gallery/README.md#above-the-stair)
shows the return turn. Each 120 Hz capture now has zero adjacent
repeats. Both runs peaked at 113,008 KiB of reported Metal allocations.

| Leg | Median GPU ms before / after | P95 GPU ms before / after | New peak eye step at 120 Hz | Terrain page uploads each |
|---|---|---|---|---|
| Rescue | 1.109 / 1.107 | 3.063 / 3.062 | 0.157 m | 0 |
| Climb | 0.966 / 0.967 | 2.790 / 2.780 | 0.179 m | 16 |
| Return | 0.982 / 0.984 | 2.843 / 2.817 | 0.253 m | 9 |

Peak triangle counts were unchanged. Center crossed 18.055 m and
119.27° in one frame in the original recording. Interpolation alone
left a 10.451 m jump. The largest yaw step anywhere on the new return
is 1.64°. The phone may now request a higher refresh during this leg,
subject to power and thermal limits. Check energy and frame pacing on
both physical displays. The simulator delivered 396 flight callbacks
at a requested 60 Hz in the touch check.

## The folded wing

Mac Metal on High at 864 × 594, with validation and readback. Matched
time, camera, pose, precipitation and actor count on every pair.
The whistle compares 112 frames at 60 Hz. The three legs compare
840, 1,306 and 1,300 frames at 120 Hz. Each row is a single pair of
runs. See the [motion film](gallery/README.md#the-folded-wing).

| Shot | Median GPU ms, earlier → current | P95 GPU ms | Peak scene triangles | Peak shadow triangles |
|---|---|---|---|---|
| Whistle | 1.205 → 1.355 | 3.011 → 3.651 | 23,846 → 36,625 | 46,922 → 72,480 |
| Rescue | 1.107 → 1.248 | 3.056 → 3.366 | 40,424 → 52,480 | 80,726 → 104,838 |
| Climb | 0.967 → 1.177 | 2.780 → 3.225 | 32,834 → 45,246 | 65,290 → 90,114 |
| Return | 0.984 → 1.069 | 2.813 → 3.286 | 38,942 → 51,286 | 77,566 → 102,254 |

The close animal contributes 9,886 body and 3,196 wing triangles.
Peak reported Metal allocations increased from 113,008 to 113,776 KiB.
The silhouette, toes and curved sails cost about 0.09 to 0.21 ms extra
at the median on this Mac. Check the two shadow passes, refresh during
the whistle, sustained power draw and display delay on the Duo.

## Rowan on the road

High at 864 × 594 on Mac Metal, validation enabled, 30 warm-up ticks.
The baseline uses the 96a2765a ride with the new trace attached before
changing gait or scenery. These are isolated captures at 120 samples/s.
Each GPU column is the median and 95th percentile in milliseconds.
Peak reported Metal allocation for the jump was 118,000 KiB on both
runs. The figures include the scene and HUD. These short captures
cannot establish a phone frame rate, power draw or thermal limit.

| Sequence | Common samples | Peak triangles before → after | GPU before | GPU after |
|---|---:|---:|---:|---:|
| Jump | 256 | 86,439 → 86,419 | 1.630 / 3.265 | 1.640 / 3.314 |
| Meadow race | 452 | 54,998 → 54,988 | 1.368 / 3.494 | 1.366 / 3.652 |
| Best lap | 212 | 54,609 → 54,609 | 1.382 / 3.450 | 1.373 / 3.423 |
| Bellwater approach | 230 | 50,774 → 50,997 | 1.425 / 3.315 | 1.452 / 3.534 |
| Homeward, old and new camera | 360 | 96,983 → 96,510 | 1.748 / 3.190 | 1.717 / 3.845 |

All jump cameras match. The race and best lap now interpolate two
formerly repeated samples apiece. The bridge eye follows the added
deck on 16 samples. The new play camera stays behind the rider on
50 previously shortened samples of Homeward. Its longer view can
expose more objects. The increased tail cost needs another measurement
on the phone. Recheck the rider, both followers and the detailed
sunhart on both screens.

## Windmere sunharts

Two independent Mac Metal runs at 864 × 594, High, command-buffer
diagnostics and Metal validation. All 2,532 paired 120 Hz samples
share the camera and time with `74790138`. Times are median / P95 GPU
milliseconds from `frames.csv`. Different load on the Mac can affect
the tail of the distribution. The lower P95s need a repeat on hardware
before drawing conclusions.

| Sequence | Peak triangles before → after | GPU before | GPU after |
|---|---:|---:|---:|
| Jump | 86,419 → 89,812 | 1.640 / 3.314 | 1.700 / 2.239 |
| Meadow race | 54,988 → 65,666 | 1.366 / 3.652 | 1.432 / 1.903 |
| Best lap | 54,609 → 57,998 | 1.373 / 3.423 | 1.415 / 2.001 |
| Bellwater | 50,997 → 54,403 | 1.452 / 3.534 | 1.482 / 2.137 |
| Homeward | 96,510 → 99,904 | 1.722 / 3.817 | 1.762 / 2.310 |
| West bank | 45,240 → 48,653 | 1.360 / 2.918 | 1.405 / 1.971 |
| Tor's room | 94,694 → 98,092 | 1.513 / 3.878 | 1.637 / 2.343 |

The race shares the road with wild sunharts. Check that group in
particular on the phone. The peak reported Metal allocation across
the 21 runs rose from 118,000 to 118,960 KiB. Resident memory, energy
and presented frame times still need a new Duo run.

## The post rider

Mac Metal paired against `0a908574`, 864 × 594, High, 120 Hz input
to the capture harness, validation and diagnostics enabled. All 2,532
camera samples match. GPU time in ms, median / P95.

| Passage | Peak triangles before → after | GPU before | GPU after |
|---|---:|---:|---:|
| Jump | 89,812 → 90,080 | 1.700 / 2.239 | 1.703 / 2.273 |
| Meadow race | 65,666 → 66,146 | 1.432 / 1.903 | 1.434 / 2.211 |
| Best lap | 57,998 → 58,263 | 1.415 / 2.001 | 1.429 / 1.995 |
| Bellwater | 54,403 → 54,679 | 1.482 / 2.137 | 1.494 / 2.000 |
| Homeward | 99,904 → 100,166 | 1.762 / 2.310 | 1.765 / 2.291 |
| West bank | 48,653 → 48,895 | 1.405 / 1.971 | 1.422 / 2.089 |
| Tor's room | 98,092 → 98,362 | 1.637 / 2.343 | 1.648 / 2.256 |

Peak reported Metal allocation stayed at 118,960 KiB. The meadow race
has the largest P95 change, +0.308 ms, while the median changed by
+0.002 ms. Repeat under sustained load on each display. These times
exclude physical input and presentation.

## Flight HUD coverage

High Metal, zero insets on a 1152 × 792 surface. Frame pacing and
physical comfort need separate assessment. The [flight check](BUILD.md#dragon-controls-and-flight-coverage)
uses the union of nonoverlapping Metal targets and separately counts
pixels touched by visible ink, including translucent backgrounds,
readings and guidance. Each side compares to the same clean scene.
The baseline uses `8435f277`. The second column of results uses the flight
layout in [these matched views](gallery/README.md#two-thumbs-in-the-sky).

| Pilot marker | Target area before → after | Pixels changed before → after |
| --- | --- | --- |
| wings | 21.88% → 17.96% | 35.22% → 28.48% |
| profile | 21.88% → 17.96% | 33.93% → 27.19% |
| hoop | 21.88% → 17.96% | 33.93% → 27.19% |
| onTopOfAllTheCloud | 16.18% → 14.97% | 31.72% → 27.06% |
| nobodyToldTheGeese | 20.03% → 18.51% | 38.75% → 32.78% |
| threadTheNeedle | 20.03% → 18.51% | 41.48% → 35.51% |
| fiveSqualls | 16.18% → 14.97% | 33.79% → 29.14% |
| overTheFerry | 8.83% → 8.19% | 30.53% → 28.02% |
| underTheWing | 10.53% → 9.83% | 32.37% → 29.33% |

For both race views the central 462 × 318 pixels had 5,788 changed
pixels before and 538 after. The centre stayed clean in the other
seven samples. This excludes the UIKit stick and any fingers. A
translucent button and an opaque one count equally.

The separate 678 × 466 host layout with 594 × 432 safe points
gave 19.00% for Rime, 15.84% on Hop Hill and 8.66% on night delivery.
At 951 × 669 with a 34-point bottom inset the respective targets
covered 17.45%, 14.54% and 7.95% of the safe area. These are layout
checks using those dimensions. No new physical timing follows from
them.

## Rime in flight

Mac offscreen Metal with validation, 864 × 594, High, no HUD,
60 Hz samples with 30 ticks of warmup. On the same `kite` route,
`rimeOld61` from `6fbcc9f6` and `rimeD61` after the rig and rider
work matched all 928 camera and travel samples. This isolates the
[model change](gallery/README.md#rime-in-flight) before changing
arrival framing or the boost handover. Triangle counts are scene
medians, timings are whole-frame GPU milliseconds and p95 uses the
nearest rank.

| Sequence | Median triangles before / after | GPU median before / after | GPU p95 before / after |
|---|---:|---:|---:|
| Orbit | 39,633 / 43,982 | 0.594 / 0.636 | 0.855 / 0.959 |
| Bank | 39,258 / 43,610 | 0.545 / 0.603 | 0.744 / 1.162 |
| Boost | 38,999 / 43,350 | 0.647 / 0.685 | 1.020 / 0.980 |
| Arrival | 38,803 / 43,156 | 0.661 / 0.712 | 1.284 / 1.024 |

Peak reported Metal allocation in each route grew from 109 to
110 MiB. The banking p95 was higher by 0.418 ms on this pair. Repeat
at native size on the Duo before inferring a sustained cost or a
refresh target. Capture and readback here include no display timing,
touch measurements or energy data.

## White Spine

January 1 UTC, Mac offscreen Metal with validation. Compare `a8f9a61e`
(`skyOld62`) with `skyD62`, same earned `kite` route, time, weather,
camera and equipment. High, no HUD, 1152 × 792, 18 views × 42 timed
submissions after warmup. Each view also checked 12 settled frames
for repeated output. See [the matching views](gallery/README.md#white-spine).

| Version | CPU encode median | GPU median | GPU p95 | Peak Metal on route |
|---|---:|---:|---:|---:|
| Original | 0.110 ms | 0.239 ms | 0.439 ms | 117,248 KiB |
| First relief pass | 0.109 ms | 0.278 ms | 0.981 ms | 120,384 KiB |
| Direct fill, same pixels | 0.109 ms | 0.280 ms | 0.601 ms | 115,776 KiB |
| Deeper banks | 0.110 ms | 0.334 ms | 0.561 ms | 115,776 KiB |
| Split at the horizon | 0.111 ms | 0.285 ms | 0.549 ms | 115,776 KiB |

The complete route includes the swap between the country sky and the
Kite Sea. The staging peak dropped by 4,608 KiB with direct base-level
writes. The 18 PNGs were byte-identical across that change. Median
Metal allocation during the timed island views was 115,696 KiB. The
new resources add 4.25 MiB to the uncompressed bundle, replacing one
768 KiB panorama with 5 MiB for both sizes of the new maps.

In the separate 864 × 594 High motion test, `rimeG61` and `kiteSky62/2`
matched in camera, position and pose age across all 928 shared samples
at 60 Hz. Scene triangles fell by 11,031. The median GPU cost rose by
0.101 ms in the orbit, 0.161 ms in banking, 0.086 ms at speed and
0.052 ms at the gate. The cost includes the new sky shader. These
offline capture rates give no device refresh or battery result. Check
both real screens and the first frame after takeoff and return.

## Blue feathers

Same route and settings as [White Spine](#white-spine), compared with
`e3326880`. The first pass had two thin dark lines that competed at a
distance. The final rim merges into one edge over the long approach.
Across 756 timed frames per version, median CPU encode time went from
0.111 to 0.116 ms. GPU median went from 0.285 to 0.280 ms and p95
from 0.549 to 0.557 ms. Both peaked at 115,776 KiB Metal. Single
Mac passes with diagnostics, too close to infer a speed change.

In motion, the median geometry cost rose by 1,056 triangles at takeoff,
764 in banking and 122 during the boosts. It was unchanged at the gate
after all twelve pickups. GPU p95 during the boosts rose from 1.156
to 1.413 ms while the median went from 0.774 to 0.777 ms. Recheck the
tail on each display before making a performance claim.

## The courier's return

January 1 UTC. Same [flight HUD method](#flight-hud-coverage), High at
1152 × 792 on Mac, same ground, wings, hoops, sky and tick on both
sides. The first layout here is from `359a7875`. Each side used the
same HUD-free reference. [See the matched pictures](gallery/README.md#the-couriers-return).

| Kite Sea | Button area | Changed pixels |
| --- | --- | --- |
| Wings 5624 | 17.96% → 16.21% | 28.48% → 25.46% |
| Profile 5668 | 17.96% → 16.21% | 27.19% → 24.17% |
| Hoop 5876 | 17.96% → 16.21% | 27.19% → 18.68% |

The middle 462 × 318 stayed clear in all three. The six samples
from Crosswinds and Night Post were unchanged. The steering reminder
clears at speed, leaving more of the stream visible. The edge warning
still takes priority. This measures ink and hit areas, excluding
fingers and UIKit's moving stick.

In the 594 × 432 safe area on the 678 × 466 host surface the 12
buttons became 11. Total target area went from 19.00% to 17.15%
on both grips. The clearances from the stick were 45.5 and 124.3 pt.
The 951 × 669 layout with the bottom inset went from 17.45% to 15.74%.
Check readability and reach on both real displays.

## A wing over the mills

January 1 UTC. High on Mac Metal, comparing `f2edbec9` to island
culling and two sunlight ranges. The [movie](gallery/README.md#a-wing-over-the-mills)
uses the same approaches as the timing run. All 974 samples at 60 Hz
had matching screens, ticks, pose, position, orbit and camera. Exclude
120 letter and story frames for the table. The triangles column counts
the scene submission, excluding the extra depth passes. GPU times
include the new shadow work.

| PLAY at 864 × 594 | Frames | Median triangles | Median GPU ms | P95 GPU ms |
|---|---:|---:|---:|---:|
| Mills | 177 | 32,427 → 24,695 | .702 → .808 | 1.374 → 1.266 |
| Nest | 179 | 32,701 → 27,453 | .706 → .819 | 1.132 → 1.321 |
| Orchard | 172 | 32,656 → 26,232 | .694 → .830 | 1.102 → 1.276 |
| Hearth | 110 | 32,769 → 25,649 | .672 → .810 | 1.416 → 1.127 |
| Gate | 216 | 32,125 → 23,871 | .756 → .846 | 1.394 → 1.331 |
| All | 854 | 32,655 → 25,471 | .697 → .821 | 1.340 → 1.266 |

The worst GPU sample moved from 1.860 to 2.039 ms. Both motion runs
peaked at 111,168 KiB of reported Metal allocations. The two maps
were already resident from the White Spine. These short Mac samples
with readback cannot establish improved pacing or the physical cost.

The separate 18 stills at 1152 × 792, 42 repeats each, allowed an
intermediate comparison. Median GPU time was .279 ms before, .273 ms
with culling alone, .318 ms with both changes. Median CPU was .113,
.115 and .162 ms. All 18 images matched exactly with culling alone.
The Mac [72-view test](VALIDATION.md#a-wing-over-the-mills) removed
21.97% of submitted scene triangles overall, up to 8,254 in one view.
Measure both displays, including the first ascent and a cold resume
in flight, before choosing device defaults.

## Blankets and bread

January 1 UTC, High on Mac. The [new mills and bells](gallery/README.md#blankets-and-bread)
added 176 KiB to reported Metal allocations in the motion run. Across
the [same 854 PLAY samples](#a-wing-over-the-mills) the median
scene rose from 25,471 to 26,605 triangles, the mills from 24,695
to 28,012. With the encoder running the five approaches went from
.821 to .821 ms median GPU, 1.266 to 2.353 ms P95, and 2.039 to
3.330 ms worst. The 18 stills gave .318 to .319 ms median GPU and
.404 to .539 ms P95. The peak for the stills went from 115,776
to 115,952 KiB.

To investigate the tail, rebuild `619942b2` separately, verify matching
resource and shader bytes and [alternate the two hosts](BUILD.md#timing-the-five-approaches).
High 864 × 594, Metal validation, same readback, no video encoding.
Each row covers 3,416 PLAY samples per side. Compare only within a row.

| Unencoded series | Median GPU ms | P95 GPU ms | Worst GPU ms |
|---|---:|---:|---:|
| First comparison | .2388 → .2430 | .2621 → .2687 | .9822 → 2.4094 |
| Repeat with checked-in tool | .2407 → .2432 | .2684 → .2646 | 2.7415 → .8665 |

In the first comparison the third new run spiked on the approach
to the mills. In the second the fourth old run spiked. Neither the
tail increase nor the reversal reliably followed the change. Record
both. Retain the physical test of the whole approach including the
two shadow ranges and the first frame after a cold launch.

## Gran's lamps

Mac High, `507b98f2` to the [new orchard and nest](gallery/README.md#grans-lamps).
All 18 stills at 1152 × 792, 42 samples each, median submission .155
to .159 ms, median GPU .319 to .326 ms, GPU P95 .539 to .496 ms.
Peak Metal allocations increased 64 KiB from 115,952 to 116,016 KiB.

At 864 × 594 the five matched recordings had 854 PLAY frames each.
The nest approach added 1,389 triangles and the orchard 1,023 at
the median. The median GPU time went from .821 to .832 ms, P95
2.353 to 2.427 ms and worst 3.330 to 3.385 ms. Keep the 120 menu
frames out of these timings. During letters, the new clean capture
can omit the paper where the old clean capture still included it.

[Alternating the two hosts](BUILD.md#timing-the-five-approaches)
without video encoding gave these GPU times. Each row covers 3,416
matched PLAY samples on each side with load order reversed twice.

| Series | Median ms | P95 ms | Worst ms |
| --- | ---: | ---: | ---: |
| First | .2421 → .2442 | .2639 → .2669 | .8779 → 2.8621 |
| Repeat | .2441 → .2452 | .2675 → .2691 | 2.6185 → 3.3955 |

In the fourth new run the gate spiked at tick 10620 with the same
23,766 triangles submitted on both builds. In the repeat the older
build spiked at the gate and the newer build over the fire. Both
series show a small median cost and the new build had the larger
peak both times. The peaks occurred away from the two edited models.
The cause is open. These timings cover Mac GPU work under validation.
Measure actual display intervals, thermal state and input latency
independently on the Duo.

## The first fire

Mac Metal High against `6a5f7955`. The 18 clean views at 1152 × 792,
42 samples per view, went from .330 to .327 ms median GPU overall.
At the unlit hearth it was .299 to .307 ms and at the burning hearth
.311 to .348 ms. Median reported allocation rose from 115,936 to
116,032 KiB. Peak for the full route went from 116,016 to 116,112
KiB. The 18 clean images also matched byte for byte across the
addition of the manual camera gesture on the same hearth build.

In the encoded 864 × 594 films the five approaches matched all 854
PLAY samples, with median GPU .832 to .866 ms. The 173-frame clip
around ignition matched the camera and pose in both builds. For
[the unencoded comparison](BUILD.md#timing-the-five-approaches)
we alternated the two hosts over four passes on each side.

| PLAY | Samples each | Median triangles | Median GPU ms | P95 GPU ms |
| --- | ---: | ---: | ---: | ---: |
| Gilded Nest | 716 | 29,965 → 32,465 | .2476 → .2539 | .5664 → .2714 |
| First Hearth | 440 | 25,550 → 29,192 | .2436 → .2821 | .2551 → .2988 |
| South Gate | 864 | 23,772 → 23,458 | .2402 → .2350 | .2693 → .2597 |
| All five | 3,416 | 27,628 → 27,836 | .2447 → .2480 | .2702 → .2953 |

The hearth is visible beyond its own landing. Budget for distant
scenery as well as what fills the screen. The old build spiked at
3.4209 ms over the eggs and the new at 2.2702 ms approaching the
mills. Run-to-run variation remains. Check the extra cost, refresh
during the reply and time to first movement after a swipe on the Duo.

## Back to the Spine

Mac Metal High against `875e3f57`, 18 views at 1152 × 792 with 42
samples each. Median GPU went from .327 to .328 ms, .287 to .293 ms
at South Gate. The reported peak rose 96 KiB to 116,208 KiB. All
335 frames in the 864 × 594 return matched on tick, player, camera,
page and pose. Median GPU in that capture went from .876 to .893 ms.

Without the encoder, [four passes in each order pair](BUILD.md#timing-the-five-approaches)
gave the following. Counts include the gate and cable, lighting,
rider and every other object submitted for the same scene.

| PLAY | Samples each | Median triangles | Median GPU ms | P95 GPU ms |
| --- | ---: | ---: | ---: | ---: |
| South Gate | 864 | 23,458 → 26,590 | .2371 → .2470 | .2644 → .2755 |
| All five | 3,416 | 27,836 → 27,836 | .2495 → .2492 | .2947 → .2924 |

The last stop has a measurable cost. The difference over the whole
route was smaller than run-to-run variation. The old host peaked at
2.2285 ms over the fire, the new one at 1.5511 ms over the orchard.
There the P95 rose from .2808 to .5275 ms with identical median
triangles. Keep watching the outliers. These numbers cannot establish
the sustained cost or presentation intervals of a phone.

## All nine entrances

January 1 UTC, [reference cameras](BUILD.md#nine-front-doors) at
`8a1f57b1` and again with the new joinery. Mac Metal, High, 1152 × 792,
diagnostics and stability checks on. 42 warmed samples per picture.
Medians are pooled across 2,394 draws for the first row, 378 for
each set of nine and 42 for the two individual road views. These are
offscreen times, with the HUD omitted.

| View | Original → new median triangles | CPU median, ms | GPU median, ms | GPU p95, ms |
|---|---:|---:|---:|---:|
| 57 inspection views | 38,981 → 40,696 | .681 → .674 | .493 → .503 | .686 → .696 |
| Threshold | 38,420 → 40,220 | .675 → .633 | .466 → .478 | .581 → .552 |
| Street | 48,306 → 50,548 | .751 → .742 | .486 → .491 | .570 → .581 |
| Roof | 47,473 → 49,885 | .743 → .739 | .520 → .531 | .603 → .604 |
| Night | 36,953 → 37,815 | .645 → .642 | .664 → .677 | .774 → .747 |
| Leaving the bell | 75,308 → 76,174 | .788 → .776 | .573 → .580 | .618 → .795 |
| Beside the road | 63,009 → 63,009 | .483 → .487 | .580 → .580 | .639 → .643 |

The field cache grew from 549,756 to 570,165 of 600,000 corners.
Peak reported Metal usage over the inspection views rose from 113.23
to 113.47 MiB. Do not assume steady tail latency. The first design,
before the owl arch and fitted stairs, reached 1.744 ms p95 overall.
An intermediate elevated set reached 1.871 ms p95. The final run
still had a 2.486 ms maximum. Recheck during motion and compare the
physical route from [South Gate](#bell-to-bridge-on-the-cover).

## Six household returns

January 1 UTC. Mac Metal at High, 1152 × 792. Same settings as
[the street](#all-nine-entrances), with the camera from the last
frame before the pilot entered or left each room. Pooled 42 warm
samples for each of six views per direction (252 per row). The
reference uses `bf8dcb98` rendering with the new review cameras.
HUD omitted on both sides.

| View | Original → new median triangles | CPU median, ms | GPU median, ms | GPU p95, ms |
|---|---:|---:|---:|---:|
| Before entering | 62,796 → 62,796 | .832 → .822 | .591 → .603 | 1.177 → 1.188 |
| Before leaving | 23,508 → 24,044 | .165 → .162 | .694 → .733 | .800 → .821 |

All six outdoor PNGs matched byte for byte. The first lighting trial
gave the small panes the same reach as a window (at least 5.5 m).
It cost .818 ms median and .904 ms p95 coming out. The new pool
falls to zero at 2.91 m and leaves more shade in the room.
Peak reported Metal allocations in the entire run rose from
113.20 to 113.25 MiB. The worst return had 39,647 triangles.
These are offscreen measurements. Device cost is outstanding.

## Pots in three rooms

January 1 UTC. Mac Metal, High, 1152 × 792, diagnostics and stability
checks. 42 warmed samples per view. Compared the artwork at `92e32f36`
with the new [planters](gallery/README.md#something-green-by-the-door).
All 24 cameras matched. Only the six staged pictures and three returns
where the pots are visible changed.

| Set | Median triangles before → after | GPU median, ms | GPU p95, ms |
|---|---:|---:|---:|
| Three close views | 15,017 → 15,704 | .684 → .685 | .863 → 1.002 |
| Three high views | 24,275 → 24,805 | .755 → .747 | 1.067 → .817 |
| Leaving the Sugar Mouse | 39,647 → 40,334 | .768 → .766 | .803 → .802 |

Peak Metal allocation rose from 112.80 to 112.86 MiB. Street timings
varied despite identical output. The close p95 increase needs checking
in motion. No device speedup inferred. Most of the plants belong to
room meshes. The Snug adds one with its optional furnishings at runtime.

## The grip at eye level

Mac Metal High, 960 × 660, validation on. The captures used a 30-tick
warmup and encoded the frames offline. One 60 Hz clip per version,
with no extra hand draw. These timings include the whole scene.
See the [paired films](gallery/README.md#the-grip-at-eye-level).

| View | Peak triangles before → after | GPU ms median before → after | GPU ms p95 before → after |
|---|---|---|---|
| Hunt draw | 56,697 → 58,540 | 1.673 → 1.694 | 2.256 → 2.093 |
| Sunstring | 16,893 → 20,135 | 1.309 → 1.312 | 1.960 → 1.779 |
| Riposte | 57,805 → 59,693 | 1.766 → 1.386 | 2.847 → 2.185 |
| Sparring | 9,111 → 12,939 | .785 → .814 | 1.289 → 1.043 |
| Bolt | 11,842 → 15,634 | .833 → .832 | 1.120 → 1.196 |
| Parade | 9,221 → 12,898 | .754 → .758 | 1.446 → 1.048 |
| Number Nine | 9,187 → 12,866 | .811 → .836 | 1.096 → 1.226 |
| Great Toll | 8,903 → 12,595 | .699 → .705 | 1.352 → 1.110 |

Seven of eight reported the same peak Metal allocation. Number Nine
varied from 123,472 to 123,008 KiB. Single runs include scheduling
noise. Neither the faster riposte nor the slower pan establishes a
speed change. The new geometry uses the existing submission. Regular
first-person travel, guard, draw and casting still need phone timing.

## The mill path

Matched High Mac Metal recordings at 960 × 660 on the 60 Hz timeline.
The original was `ac0068df` with the review cameras for the last row.
Each pair includes the same menu cut. GPU figures are per submitted
frame in milliseconds. The two visual columns show the peak submitted
triangle counts before and after the imp change.

| View | Original | Imp | Median GPU before → after | P95 GPU before → after |
|---|---:|---:|---:|---:|
| Third person | 72,480 | 76,581 | 1.756 → 1.838 | 2.503 → 2.633 |
| First person | 68,529 | 78,981 | 1.565 → 1.661 | 2.175 → 2.429 |
| Tracking side | 72,062 | 87,922 | 1.675 → 1.925 | 2.288 → 2.645 |

Peak reported Metal allocation stayed at 109,904 KiB on these passes.
The wheel uses 3,544 faces on the first two profiles, up to 4,336
before subdivision on the upper two and 17,344 in the nearest curved
view. All three recordings add work. Repeat the [same route](VALIDATION.md#the-millstone-imp)
on the Duo before judging the cost in hand.

The follow-up [first-person guard](VALIDATION.md#the-sun-disk-at-eye-level)
kept the peak at 78,981 triangles and 109,904 KiB reported Metal
allocation. The two 60 Hz passes measured 1.675 and 1.650 ms median
Mac GPU time and 2.460 and 2.455 ms P95. The small differences in
this one pair do not establish a speed improvement.

## The lantern and the kites

January 1 UTC. [Paired captures](gallery/README.md#the-lantern-and-the-kites)
on Mac Metal with validation, two separate shadow passes, 960 × 660,
High, 60 Hz replay cadence. GPU median and p95 in ms over the full
251 frames for the moth or 239 for a kite, including scene changes.
Peak KiB is the renderer's reported Metal allocation over the route.
Left is `2afdfb1c`, right is the flight revision.

| Camera | Median | p95 | Peak scene triangles | Peak KiB |
|---|---:|---:|---:|---:|
| Glasswing front | 1.665 → 1.943 | 2.290 → 2.581 | 67,876 → 84,902 | 109,392 → 109,904 |
| Glasswing side | 1.738 → 2.116 | 2.521 → 2.896 | 70,459 → 87,485 | 109,392 → 110,368 |
| Glasswing rear | 1.977 → 2.241 | 2.654 → 2.868 | 90,725 → 107,751 | 109,392 → 109,904 |
| Peal front | 1.049 → 1.204 | 1.618 → 1.774 | 23,251 → 34,442 | 108,592 → 109,616 |
| Peal side | 1.024 → 1.168 | 1.699 → 1.682 | 23,584 → 43,270 | 108,592 → 109,616 |
| Peal rear | 0.986 → 1.148 | 1.594 → 1.611 | 11,927 → 31,546 | 108,592 → 109,616 |
| Chime front | 0.953 → 1.095 | 1.673 → 1.556 | 23,229 → 42,913 | 108,592 → 109,616 |
| Chime side | 0.919 → 1.076 | 1.365 → 1.665 | 20,804 → 31,062 | 108,592 → 109,616 |
| Chime rear | 0.959 → 1.143 | 1.224 → 1.575 | 11,935 → 23,126 | 108,592 → 109,616 |

The compact meshes keep 3,964 triangles on Glasswing and 2,639 on
each kite. With the detail layer these become 4,604 and 2,831. The
closest High camera can spend 18,416 and 11,324 with curved edges
and a fourfold triangle count. In the ordinary 864 × 594 High game
view the moth stayed at 4,604. In the visor, the kites changed between
2,639 and 2,831. The visor's first 158 frames peaked at 17,790 scene
triangles, previously 13,894. Verify GPU cost, shadow stability and
warning visibility on the actual displays before accepting those budgets.

## A gap in the fir

Mac Metal High, 960 × 660, diagnostics and Metal validation on. Six
alternating passes per revision and shot, 30 warmup ticks per capture,
direct output with no video encoder. Median and P95 in GPU milliseconds,
pooled by clip. These are short host samples with overlapping ranges.
Measure again with the control overlay, audio and both displays.

| Shot | Frames per revision | `d27921d3` | With opening |
| --- | ---: | ---: | ---: |
| Millstone | 1,656 | 0.582 / 0.660 | 0.589 / 0.683 |
| Glasswing | 1,506 | 0.553 / 0.609 | 0.563 / 0.619 |

The [lossless comparison](VALIDATION.md#a-gap-in-the-fir) held scene and
shadow triangle counts fixed. Up to four tree draws passed through the
cutaway, at most 1,064 triangles for the imp and 1,372 for Glasswing.
No span overflow. Narrowing the spray batch saved only a few microseconds
in trial runs and reordered some near-equal depths. The retained path
keeps the ordinary instance order.

## The river chest

The approach after [Millstone](gallery/README.md#the-river-chest), High
960 × 660, Mac offscreen Metal with validation, no video encoding.
Alternated order over six pairs of fresh `hunt` replays with 30 warmup
ticks. The baseline renderer at `e627b9aa` had executable SHA-256 prefix
`cb878e084b57af8e`. The river chest renderer was `fc09b9774380ac77`.
All 247 play samples per pass agreed on tick, pose, camera, people,
attacks and weather. Excluded the 22 frames of dialogue in each pass
because the framing changed.

| 1,482 matched play samples each | Median GPU, ms | P95 GPU, ms | Range of run medians, ms |
| --- | ---: | ---: | ---: |
| Original | 0.587 | 0.685 | 0.583–0.591 |
| Rolling shutter | 0.588 | 0.681 | 0.581–0.595 |

The play view added 262–482 triangles and 504–944 shadow triangles.
Two plants no longer grow through the case. The new close-up alone
measured 0.417 ms median and 0.443 ms p95 GPU over 132 frames.
The small play difference falls inside run variation. No new textures,
render targets or allocation measurements. Check cost, visibility behind
the imp and shadow stability on both displays before accepting.

## The Drowned Stage

Matched `odyssey` on Mac Metal, 800 × 550, recorded settings.
Baseline at `1b2a0548`, candidate replay executable SHA-256 prefix
`ae209fce28ed1937`. Twelve samples per named view after warmup,
single run per build. Each row compares the same water state, player,
lighting and camera. The singer and seat have different framing
and are excluded.

| Tick and marker | Triangles | Draws | Median GPU ms | Median wall ms | Metal KiB, both |
| --- | ---: | ---: | ---: | ---: | ---: |
| 596438 thePromptBox | 10,623 → 10,709 | 5 → 5 | 0.421 → 0.442 | 0.883 → 0.898 | 122,864 |
| 597066 twoReversals | 10,841 → 11,069 | 5 → 5 | 0.467 → 0.496 | 0.927 → 0.946 | 123,040 |
| 597146 atTheSource | 10,839 → 11,173 | 5 → 5 | 0.463 → 0.499 | 0.915 → 0.985 | 123,120 |

Most extra geometry is drawn on the connected third board with
ten touch targets. Draw count and reported allocation held steady.
GPU medians were higher on all three boards. Repeat before attributing
the cost to the new panels. Device timing and battery impact remain open.
