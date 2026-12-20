# The Hollow Crown

**The Long Road** is the second development campaign for an original offline 3D adventure for Tekko One, developed on Linux with the C11 Dawnforge engine.

For three hundred years nobody in Avarra saw the sun. At dawn the bell of Brindlewick rang. Its clapper lies buried in the churchyard.

![The Meridian from inside Brindlewick](docs/shots/skyline.png)

**Preview 0.57 · The Way Home**

Found a quiet spot you want to visit again? Leave a flag there. Each traveler can keep four favorite places. See the [waypoint guide](docs/TRAVELERS_GUIDE.md#my-flags).

In Hearthvale, press **Select → A → R2** to open the map cursor. **L1** zooms out to show the whole trip. Move the stick, press **A** to preview the walk, then **A** to save and follow. **Y → A** at the cursor points you home to Brindlewick’s bell at any time. Watch the needle turn as you approach a bridge. When you arrive, your old quest takes over.

| The village streets | From Brindlewick to the coast |
|---|---|
| ![Nine homes and the bridge on the surveyed village inset](docs/shots/villagePaper.png) | ![A 595 m walk to the red kite flag at Saltwake](docs/shots/walkPreview.png) |

## South of the wedding tree

Take the little road east of the sealed gate. Beyond the pass, the white pans of [Saltwake](docs/TRAVELERS_GUIDE.md#saltwake) reflect the daylight. Walk across the Stitch to the lamp makers' roofs, climb the western headland or follow the striped tower to the end of the spit.

![Above the evaporation pools on the first approach to Saltwake](docs/shots/firstBrine.png)

Hearthvale now stretches a kilometre from north to south without a loading gate. This build opens the coast for exploration. Its residents and the next chapter of the letter are still in development.

A copper wire hangs high above the Bellcut. Someone once trusted it with the post. To get it moving again, listen for three voices in a hollow full of pipes.

![Riding the post cradle above the old tracks toward the west windlass](docs/shots/copperAir.png)

Walk south from Brindlewick, past the wedding tree. Look for the windlass, the three blue panes or the singers’ hollow. Press **A** and then **Y** to [try the machinery](docs/TRAVELERS_GUIDE.md#when-the-wire-sang). You can go on your very first morning.

Press **R1** during a conversation to [ask around](docs/TRAVELERS_GUIDE.md#a-place-at-the-table). Eighteen people and creatures have stories to tell. Some answers open up a conversation with someone else.

**Story so far**

Coming back after a break? Press **Start**, then **Y**, to open your illustrated book. See what you have learned, turn to a question you left open and press **A** for the journal. The book remembers the waterway you chose and the picture Fox kept.

![The first page on a new journey](docs/shots/firstPage.png)

**Beyond the wedding tree**

Follow the road past the wedding tree. Beyond the last bend a copper wire stretches across the sky. You can walk the high road to the windlass, search the woods for the house at the other end, or follow two deep grooves in the salt all the way south. Listen at the gate.

![The moon over the sealed salt gate](docs/shots/moonGate.png)

[Story so far](docs/TRAVELERS_GUIDE.md#story-so-far) · [The Bellcut](docs/TRAVELERS_GUIDE.md#the-bellcut) · [The old clock](docs/TRAVELERS_GUIDE.md#the-old-clock-remembers) · [Meet the pink sheep](docs/TRAVELERS_GUIDE.md#a-hill-of-pink-sheep) · [Read Fox’s reply](docs/TRAVELERS_GUIDE.md#a-letter-to-yesterday) · [Release checks](docs/VALIDATION.md#0531--across-the-divide)

## Play the development preview

**On the two configured Tekkos (0.57 and 0.30)** press Down three times from Barrelwing, then A on The Hollow Crown. The original Doom games remain under X → Left → Native. [Menu and rollback](docs/TEKKO.md#home-menu) · [First unit](docs/VALIDATION.md#physical-057) · [Second unit](docs/VALIDATION.md#physical-030)

Linux requires Make, GCC, pkg-config, SDL2 development files, GLES2, Python with Pillow, and Liberation Sans and Serif Bold (set FONT_DIR if outside /usr/share/fonts/liberation).

```sh
./build.sh desktop
./build/crown
```

Select an empty slot and choose a cloak, hairstyle, hair color, skin tone and face. Turn with Y or Space, zoom with X and confirm with A or Enter. Look for Orrin’s gold diamond by the village bell.

| Action | Tekko | Keyboard and mouse |
|---|---|---|
| Move and look | Left and right sticks | WASD and mouse or J/L and I/K |
| Talk or confirm | A | E or Enter |
| Ask a question while talking | R1 | R |
| Dodge or go back | B | Q or Backspace |
| Jump or glide | Y | Space |
| Sprint | L2 | Left Shift |
| Attack and guard | X and L1 | Left click and F |
| Cast and shoot | R1 and R2 | R and right click |
| Switch weapons | Left and Right | Left and Right |
| Quick item | Down | Down |
| Face forward or call Rowan | Tap or hold Up | Tap or hold Up |
| Journal and pause | Select and Start separately | Tab and Escape |
| Story so far | Start, then Y | Escape, then Space |
| Waypoints in Hearthvale | Select, A, R2 | Tab, E, C |
| Move cursor and zoom | Left stick or D-pad, L1 and R1 | WASD or arrows, F and R |
| Return to the bell from the cursor | Y, A | Space, E |

Pressing Start and Select together can close the game on goodluckOS. Pause to choose Shoulder or First person, adjust assistance or check the controller.

You can change your appearance for free at the cottage loom. Pick Y in the weaving menu, then A to keep the look or B to cancel.

## Saving

Three independent slots save as you play. Save and exit from Pause returns to the title. Preview 0.57 writes format 29 and loads earlier profiles through format 28. Older builds may reject new entries even within format 29. Back up the whole save directory before downgrading.

## First journeys

You can follow the village bell from Orrin’s doorstep or leave town right away. Each character has a journal of 23 stories. A few only appear when you find the first clue. Press **Select** to see your story, **Y** for a hint or **R2** to see the list. A check means the quest is complete. Press **X** on a finished page to find another open quest.

* [The Road That Vanished](docs/TRAVELERS_GUIDE.md#the-road-that-vanished) starts with an old milestone and a bridge over grass.
* [The Forgotten Waterworks](docs/TRAVELERS_GUIDE.md#the-forgotten-waterworks) changes the water above ground. Which way should it flow?
* [The Twelfth Ring](docs/TRAVELERS_GUIDE.md#the-twelfth-ring) follows a wedding post through the southern hills.
* [A Letter to Yesterday](docs/TRAVELERS_GUIDE.md#a-letter-to-yesterday) takes you through the treetops of Blackroot. You can change the color of your wings after the letter arrives.

![An overlook above Brindlewick](docs/shots/overlook.png)

[Traveler’s guide](docs/TRAVELERS_GUIDE.md) · [Valley map](docs/shots/walkPreview.png) · [Field notes and recordings](docs/FIELD_NOTES.md) · [What’s next](docs/ROADMAP.md)

Hearthvale spans 504 m east to west and about 1,010 m north to south at its widest points. There are 39 places to record and 5.21 km of lanes. The other walking landscapes are about 118 m across. Rime flies within a 192 m wide circle in the Kite Sea. The roads use short transitions at the arches. The world, models, music, camera and combat are early work. Co-op, additional regions and human playtesting are still ahead. See [research](docs/RESEARCH.md) and [provenance](THIRD_PARTY.md). Keep SDKs, saves and device-specific files out of Git.

## Engineering

On the [original Tekko at 480×360](docs/VALIDATION.md#physical-057) the 0.57 coast walk took 18.14 ms median and 18.91 ms p95 per gameplay frame. The round trip using flags took 18.15 ms median and 36.16 ms p95. These are controller replays with card saves. The menu and transition figures are recorded separately.

```sh
./build.sh test               # Gameplay, sanitizers, saves, graphics, sound and controller checks
./build.sh check-routes       # Render all controller traces and verify saves
./build.sh check-visibility   # Compare against full scenery
make check-map                # Probe 65,536 routes with riding clearance
ROUTE=flags WIDTHS=480 SYNC_GPU=1 ./build.sh benchmark
./build.sh package            # ARM SDK required
```

[Build and capture commands](docs/BUILD.md) · [Validation and raw data](docs/VALIDATION.md) · [Architecture and saves](docs/ARCHITECTURE.md) · [Content authoring](docs/CONTENT.md) · [Story notes with spoilers](docs/NARRATIVE.md) · [Handheld setup](docs/TEKKO.md) · [Handoff](docs/HANDOFF.md)
