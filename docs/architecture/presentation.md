# Pictures, movement and sound

## What goes to the screen

The [Makefile](../../Makefile) compiles original host-generated assets and [assets.S](../../src/render/assets.S) embeds them. [Art](../../tools/art.py) produces type metrics, the painted skyline and lettering. [Field ink](../../tools/fieldink.py) packs individual leaves. Rebuild affected assets and use [embedded.py](../../tools/embedded.py) to check the executable. A generated asset without a source change is a reason to inspect the build.

[GPU submission](../../src/render/gpu.c) and [scenery](../../src/render/scenery.c) handle the scene, retained shapes and interface. Static submission, moving actors, persistent bytes, per-frame uploads and screen overdraw have different costs. [The frame studies](../archive/architecture/budget.md) explain how to compare full visibility with the optimized draw. Inspect close, distant, side-on and high approaches. A route’s p95 does not bound its worst frame.

[District travel](../archive/releases/1.44b.md#how-to-check-the-renderer) keeps one valley and two remote slots. [Land](../../src/render/land.c) shares samples at the edge of a square. Keep the survey order within a grove. [Scenery](../../src/render/scenery.c) can prepare the selected traveler after five frames if a slot is free. It will neither evict an occupied slot for that preview nor publish a partial upload. Refresh story state from the traveler. Test changed destinations with [covertrip](../../tests/covertrip.py) and reconstruct every packed triangle in [both builds](../../tests/district_uploads.h). The [1.52 comparison](../archive/releases/1.52.md#how-the-renderer-changed) measures the extra bytes traded for faster packing on remote props.

[Actors](../../src/render/actors.c), [poses](../../src/render/stance.c), [the rig](../../src/render/rig.c) and [weather](../../src/render/weather.c) work together. Compare hand and foot contact through the whole gesture. Look at the wing fold on landing and clearance on a bank. Never use an almost identical second surface to hide a flicker. Check day, night, rain, the handheld’s 480-wide setting and 640×480 captures.

[Scene candidates](../../src/game/sites.c) use a separate window from button prompts. Rebuild after a change of area or more than four metres of travel on either axis. Retain every mover and keep site order. Fall back to the complete area list on overflow. Check current position, 44 m distance and lens on the actual frame. [Matched runs](../PERFORMANCE.md#reed-and-the-crowded-road) include the discarded approach.

When a villager leaves the ordinary Hearthvale walking view, [keep the pose](../../src/render/people.c) current through the skeleton step. Skip the body only when its conservative bounds clear the unshifted lens. Contact, weather and markers are separate. Recheck [tool reach](../../tests/poses.c) after changing outfits or work. The later opaque pass checks blocks of 64 triangles at 6,000 triangles or more. The [full-view reference](../../tests/fullview.c) bypasses both tests. Pail’s market turn catches lost pose history. [Matched trials](../archive/releases/1.74.md#turning-into-the-market).

## The short way to the screen

At 640 wide the world is drawn straight onto the screen. Narrower settings draw into a buffer first and stretch it. [gpu.c](../../src/render/gpu.c) picks near and hazy versions of the same shader for each piece, because the handheld spends most of its time on corners. The snowy, sunny and hazy versions must agree wherever both could be used. After adding anything a shader needs, set it for the near version too. A missed one took the snow off the nearest trees.

Set `CROWN_LONG_WAY=haze` or `CROWN_LONG_WAY=stretch` on a desktop to draw the long way round. [The comparison](../../tests/fullwidth.py) does both. Near things go first, so faces that touch exactly can swap over by a pixel.

## What reaches the speakers

[Instruments](../../tools/instruments.py) and [score](../../tools/score.py) generate samples and note lists. [mixer.h](../../src/audio/mixer.h) defines 14 music voices and ten additional voices at 22,050 Hz. [The SDL bridge](../../src/platform/audio.c) protects shared state during callbacks. Keep file access out of the callback. [Sky and tune discovery](../../src/game/skies.c) have their own lifetime IDs.

A captured frame with two simulation ticks uses 735 mono samples. Use ROUTE=river ./build.sh capture to hear a recorded route. Mixer tests can find clipping, discontinuity and missing music. Check balance and cue recognition separately by ear and with the device muted.
