# Issues to reproduce

[Handoff](HANDOFF.md) · [Measurements](PERFORMANCE.md) · [Human questions](PLAYTESTING.md)

## Confirmed in earlier builds

| Severity and version | Reproduce and observe | Expected and affected code | Status and retest |
|---|---|---|---|
| High · 1.31–1.33 | Run sixkinds or peak on card. In [peak](archive/validation/32-131.md#physical-133), 106 of 347 save intervals on **each** unit take over 60 ms in finishSave. Input and presentation wait. | Durable saves with responsive presentation. Check post-save notice and map lookups as well as storage. | 1.34 investigation. Compare identical replay, device and storage. Keep both syncs and reliable failure messages. |
| Medium · 1.33 | Change regions in peak. A transition reached 146.52 ms on the third while save work was only 12.16 ms. | Smooth transitions. Separate map construction, stream/upload, display and save work. | Compare first and repeated crossings on the same unit. Keep measured outliers in the record. |
| Capacity risk · 1.33 | Run the [busy-view check](../tests/weight.py). Windmere uses 40,461 of 40,500 submitted triangles at p95 on readyornot. | Leave room for landmarks and flight. Check the separate packed vertex limit too. | Hold new geometry in that region until measured headroom returns. Verify ground, flight, visibility and flashes. |
| Medium · through 1.33 | Run python3 tests/folio.py after a desktop build. Twelve creature leaves have home or type captions wider than the 240-pixel allowance. The longest spans 374 pixels. | A caption stays within the left-hand page without squeezing type. See [field book](../src/render/fieldbook.c). | Shorten captions in 1.34, preserve directions and recheck all leaves. |

## Reports needing fresh visual checks

| Priority | Place and starting point | What to look for | Next check |
|---|---|---|---|
| Medium | Stand with a sword, switch to bow, draw and release in an open field. | Prior review noted a flat sword pose, sudden appearance and disappearance, and little visible draw. Hands should stay on the grip and a shot should show tension and recovery. | Inspect frame sequences, joints and both camera modes before 1.35. Keep combat timing unchanged unless explicitly tested. |
| Low | Start Stellum’s trick near the wooden posts in the small circus. | A post may intersect the camera. The trick and companion should stay visible. | Compare both approaches and the full sequence on return. Check the rest of the circus. |

If a save warning appears, [keep the system powered](TEKKO.md#keeping-your-place). Preserve both banks. New findings need the version, route, starting state, exact actions, expected and actual result, safe recovery, subsystem, evidence and the build that passed a retest. Store personal profiles and device logs privately.
