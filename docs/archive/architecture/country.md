[Current page](../../ARCHITECTURE.md) · [Contents](README.md) · [Previous](people.md) · [Next](navigation.md)

> Historical record through 1.33. Consult the [current guidance](../../ARCHITECTURE.md) before acting on it.

<!-- retained text begins -->
## Continuous Hearthvale

FIELD keeps the original coordinates. The 252 m radius around (0,24) joins the two southern basins and an eastern pass. The bounding extents are 757 m east to west (X −252 to +505) and approximately 1,010 m north to south (Z −733.93 to +276). Allow a collision margin for the traveler. The north survey covers 512 × 512 m. The two narrower southern surveys each cover 256 × 256 m, meeting at Z −488. A fourth 256 × 256 m survey abuts the valley at X +256 from Z −168 to +88. All coordinates are in metres. A 32 m cell spans exactly two old 16 m rendering units and sixteen of the original 2 m height intervals. A rider at 12.4 m/s takes 2.58 s to cover a cell. A 48 m cell cuts across the 128 m village and a 64 m cell quadruples the work of a cache miss. The signed index uses floor with a 24 m offset along Z. The [authoring pipeline](../../CONTENT.md) checks the schema and fits foundations to the relief.

* The CPU consults immutable 868-byte pages directly in the binary. Height, tree ownership and a verge mask cover 448 cells in 379.75 KiB. The central grove preserves its original collision index. Outside that grove only squares within the query radius and its tree margin are tested. Shared samples have a 1/256 m quantum. The near surface and simulation split quads along the same diagonal. The high bridge, dry span and village bridge supply the appropriate floor height.
* The outdoor cache keeps the central 128 m square. At startup the regional renderer prepares one coarse ground buffer per sheet and the nearest 24 of 40 scenery rows. Ground is always ready. For a distant cold start, a landmark may wait for its row. Within 86 m, heading, movement speed and view direction prioritize missing cells. Each frame redistributes priorities, pins the requested working set and prepares at most one patch. The least recently requested unpinned slot is replaced. A prepared patch takes over inside 79 m. Reversing cannot strand stale queued jobs. The context thread owns all 36 slots and the upload cap of 384,000 bytes per frame. Visibility combines contiguous far ranges and omits intervening trees nearby.
* The unshifted FIELD camera builds six conservative planes from the same angles, zoom and depth as the vertex shader. Actual vertex extents cover every eave and overhanging branch. Ground and props in a page can be rejected independently. River sections and landmarks have their own bounds and adjacent visible spans share a draw. The CPU builder in `fieldmesh.c` also feeds the sanitized whole-region edge test. Run `make check-visibility` to compare the optimized GLES output pixel for pixel with a build that submits all FIELD ranges, keeping the same LOD and camera obstruction rules.
* Each field patch has up to 32 smaller ranges inside the same buffer. The ground uses four 16 m quarters. Crops use 8 m plots, other grass uses 16 m, and rail runs have separate bounds. Foliage keeps its old seed per plant. An unlisted or small gap can draw with the rest. No foreground depth reads or additional uploads.
* Thirteen cross sections per direction can hide distant bounds. Both meshes follow the 8 m lattice. At each half of an 8 m interval, take the minimum of the three close samples and the midpoint on the coarse chord. Both shapes are piecewise linear there. Round down to signed units of 1/128 m. The two floors per interval use 58,624 bytes across four sheets. Project a box from the eye. Only skip it if every covered interval of one nearer line is higher than the highest ray, with extra clearance. Disable this test for a low camera. The CSV counts these ranges in `ridge_cuts`. Solid outer walls of the barley barn, split wheel, woodland house and Seven Eaves also join the village house test.
* The 1024-square RGB565 northern painting shares a feathered join with the higher-detail village. Three 512-square outer paintings have the same density at their edges. All come from a common canvas before independent mip reduction. A repeated 128-square monochrome brush tile gives close detail. See [the pass](signs.md#terrain-at-the-last-watch) for the shared slot. The CPU relief, compiled paint, coarse mesh, chart, occlusion and route bake still grow per sheet.
* Discovery IDs and geography are independent of draw order. Save format 17 keeps the previous coordinate and tag layouts. It validates pre-17 FIELD positions against the old radius first. Tag 227 is the 24-bit set of investigated places. Terrain, foliage, GPU slots, cache order and active map selections are never serialized. The map can route through nearby physical bridges. Walking and inspection work before choosing a quest.

### What a frame costs

On the A23 the graphics chip spends far longer on corners than on pixels. It runs the whole vertex program for every corner it is given, whether the triangle faces the eye or not and whether or not the fragment reads the result. An indexed draw also runs every corner between its lowest and highest index. Four rules follow.

* **One small program for each surface.** `PLACE` in `gpu.c` holds the shared projection and haze. Plain color mixes its haze per corner and writes a single value per pixel. Only the ground carries texture coordinates and only printed faces carry a pattern.
* **Nearest first.** Moving things go in before buildings and trees, then the painted ground, then the sky at the far plane with `GL_LEQUAL`. Shadows, weather and other blended pieces follow. The ground also uses `GL_LEQUAL`, so it still wins an exact tie as it did when it was drawn first.
* **Corners are shared.** `weld` in `scenery.c` keeps each repeated corner of the village once and records where the originals went. Cells, trees and landmarks still count original corners. `landBatch` turns a range back into indices. The indices stay in ordinary memory, because the driver has to read them to find their range.
* **The far ground is numbered by row.** `prepareSheet` seats the coarse corners first, row by row from the south, then the fine seams. Each sheet makes one draw for plain pages and one for pages with a seam, so country behind the lens is left out.

The game asks the driver to begin work before it swaps. KMSDRM otherwise waits for the previous picture to appear before it hands over the end of this one. `glFlush` returns at once. Never replace it with `glFinish` in play.

### Large rooms in parts

A room on the four-slot cache with more than 8,000 triangles is sorted into a four by four grid as it is built. Each part has its own bounds, and `submitRoom` draws only the parts the lens can see, joining neighbors into one draw. Triangles in a part keep their order, so painted lines still lie on top. Corners of a part sit together in the buffer, because an indexed draw runs everything between its lowest and highest index.

One room may use 704 KiB. The four together may use 2 MiB, which is the same total as before. `carve` lets the oldest rooms go until a new one fits, and every one it drops is counted in `room_evicted`. The picture suite adds up what is resident on each frame.

### Stone, wood and glass

[masonry.h](../../../src/render/masonry.h) is a kit for buildings. A `Face` is a point at the foot of a wall and the way the wall looks. Everything else is placed across it, up it and out from it, so the same call works on any side of any house.

* Outside: slabs, corner stones, arches, windows, shutters, doors, flower boxes, climbing plants, lanterns, hanging signs, banners, balconies and gables.
* Inside: `inside` gives the four walls of a room. `linedWall` adds panels and pillars, `barrelVault` a ceiling, and there are paintings and chandeliers.
* Keep new relief within 16 cm of the old wall below head height. Collision comes from the plan, not the picture.
* `ashlar` covers a wall in dressed blocks. `Bond` gives it stone, damp and dry colors, how high the damp goes and a candle color, or zero for no candles.
* Glass that should glow at night goes between `nv` and `aglow`.

[capital.c](../../../src/render/capital.c) draws the city. [city.c](../../../src/render/city.c) and [table.c](../../../src/render/table.c) draw the palace rooms.

### Distant ground and trees

Each sheet has a GLES2 vertex buffer with a coarse lattice (65 × 65 or 33 × 33), one center per square and three intermediate points per 8 m interval along every page boundary. Each of the 448 pages has a bounded plan in `horizon.c`. A flat fan becomes two triangles when a diagonal preserves its center within 12 cm. When intermediate heights diverge by over 15 cm from the edge line, **both** sides retain the fine edge. A close neighbor always gets the complete 2 m seam, even off camera. Rebuild a plan only when its neighbor mask changes. A 172,032 byte scratch array concatenates visible 16-bit indices for up to two `glDrawElements` per visible sheet, one for plain pages and one for pages with a seam. Client index bytes are reported separately from persistent patch uploads.

At startup the renderer draws the village approach and each remaining sheet to the 32 × 24 viewport in the offscreen depth target. A bit is set only after an actual indexed ground draw. Loading checks the full bit set before drawing the menu and restores the counters. No cache slot, save or simulation tick is spent. The CSV records a fresh `survey_mask` per frame for the far mesh (1 north, 2 Bellcut, 4 Saltwake, 8 pass). It does not include close-only terrain.

The camera changes tree detail at 37 m in the village and 51 m in the outer groves, measured to cell centers. Both sets of branches have the same tree owners. Full trees and their cutaways remain available in the near buffer. The middle set shares the same houses and verge. The field lens can drop a whole static range when all eight corners are behind one inset opaque wall and between the planes from the eye to its four edges. Never use a window hole, moving door or a fadeable object as cover. This test has no effect on AI, interactions or the simulation surface.

## Ridge movement

FIELD jumps, folded descents and Leafwing flight subtract the change in the ground surface on each horizontal step. A steep drop no longer clamps the glider to six metres above the new ground. Tall landmarks, village buildings, trees and bridge decks have clearance checks. Gliding does not store a second world position in the profile. The last valid foothold remains authoritative during an obstructed crossing. The old short-area and Kite Sea rules are separate.

Above 6.25 m a held sword dive first folds the wings and descends. Releasing X cancels the approach. The ordinary Kestrel hit window begins only within reach of clear ground. Ground foes lose interest when the traveler passes five metres overhead. High shots and shots leaving the central area use a world-space line. The sweep samples at most 12.5 cm apart, tests ground and obstacles, and supplies a surface-relative offset for the renderer.

## Forecast and light

`weatherAt` samples the same position, area, simulation clock and sunrise count that drive play. Five fronts cycle over five in-game days, one clear. A smooth east-to-west delay shifts the shower by district. A cast samples rain once and scales its existing deterministic delay and catch size. Save format 18 needs no new field. The mixer receives one continuously varying rain level, quieter birds and proximity gains for the river, falls and mill.

The 512×64 cloud mask costs 32 KiB in GL_ALPHA. Clouds drift across the original painted sky. The vertex shader scales light by channel and uses a separate fill on close actors at night. Opaque scenery can set zero vertex alpha for lit windows. Contacts and weather share the transparent pass. Drops use a 21×21 lattice about the eye. River rings use at most 63 cells, fireflies 121. The entire effect yields its allocation to actors if the worst case would overflow the shared vertex array. No cell stores weather state.

## Quest continuity

The journal derives completion from persistent facts. `loosePage` offers a clue when no discovered story is open and another remains hidden. Looking at a clue never awards a discovery. `keepsakes.c` derives the available pages from the existing band, fire and ink fields. Its spin and whether the back has been read are transient. The text is chosen again from the player's own road and mill history whenever they examine the carving. The cupboard, Counting House and case share the crown mesh with small and detailed variants.

`leadQuest` accepts a story lead without displacing a chosen parent during the Blackroot, White Spine and Bellwater prerequisites. `trackQuest` remains an explicit choice. Each launch lane in Blackroot has a bounded radius within which both the journal and compass select its unclaimed petal.

`resume` initializes a transient set of finished stories. A successful checkpoint compares the current set with that set and displays a named completion once. Neither the HUD nor reloading grants rewards. The pilot suite asks for all hints, story text, local sites and waypoints on save requests and journal commands, excluding active time trials on Rowan. Travel in the Kite Sea keeps its own island destination. These checks catch off-map targets but do not establish that every route is navigable. Controller replays cover the actual journey and reward.

## The towpath and save format 19

Evidence comes from the existing 24-bit `placesRead` mask plus Veil's recollection. An old discovery works on the first load. The journal only offers quest 15 after discovery. Eligibility, pointers, dialogue, the map and the glass all query the same facts. The compass chooses one lead per missing category. All alternatives work, including going straight to the Toll House first.

Tag 229 stores the three lamps (1, 2, 4), Veil's lead (8) and Vico's pass (16). Lit lamps require a name, glass, sign of water and recorded Toll House. The pass requires all lamps. A pre-19 record with quest 15 or tag 229 stays protected. No old coordinates move. The survey view is transient and freezes world time. Each match requests a save and the first pass awards experience once. Riding the cart advances the normal clock by 25 game minutes and uses the area arrival logic, including a safe dismount, reset camera and recalculation of residents.

The telescope follows terrain height from the same landmarks as the scene. The player controls yaw. Match within 0.085 radians in any order. Each authored delivery stop names a road point. A pure clock query evaluates Tippet's position with a 48-tick look ahead and behind for heading. Only the nearest presentation needs a mesh, contact shadow and mechanical sound. Trading uses the same transaction and price tables as Vico. Terrain caches do not own lamp states or rebuild when the road changes.

## The Forgotten Waterworks and format 20

The exploration record owns each surface reading. The waterworks become quest 16 on first descent. The entrance stays independent of the towpath quest. Visiting the two wings in either order can open the same north gate. The journal derives the local task from the room plus current facts, including usable exits for every other quest. The old bridge stair opens from inside.

* Areas 14–17 are the Pump Gallery (24 × 28 m), Rain Stair (20 × 28 m, 4 m rise), Paper Lock (22 × 28 m) and Branch House (24 × 28 m). Floor triangles break at the same heights as collision. Water and changes in flow use authored states. No floor disappears under a saved player. The rooms share the existing interior buffer, 91,488 triangles and 4,288 KiB across all indoor areas in this build. Each view draws its own range.
* Tag 230 stores world changes. Bits in increasing order are first descent, lifted driftwood, running intake, delivered post, freed otter, read register, opened shortcut, Gannet branch, Osier branch and today's harvest. Only the last clears at sunrise. The two branches exclude one another and require the register. The register, shortcut and room 17 require both seals. Branch confirmation, animations and the suggested move are transient.
* Tag 231 stores the boat state. The basin is the remainder modulo 12. Four successive base-three digits count turns since the initial levels of Birch, Rush, Alder and Willow. Validate the whole state against the reachable set in the compiled plan. A successful turn or crossing checkpoints the new state. Replaying never undelivers the post or closes an unlocked route. Purl's latch and school delivery grant XP once each.
* Old profiles default to an unvisited mill and a berthed boat. Preserve the old field coordinates, pass and lamp mask. Readers protect the new fields, tracked ID and area IDs in a purported earlier record. Keep the previous binary and save directory together on rollback.

## Walking directions

`destination` gives the actual current target. `guideTurn` resolves the walking route on demand for the HUD and map. `waypoint` retains the simple crossing fallback. The guide never controls a character. Flying, the Counting House ferries, active course gates and aiming from a launch point use the direct bearing. Enemies still use their own short local search.

The host tests cardinal and diagonal links at one metre outdoors and half a metre indoors. Clearance is 65 cm and 58 cm respectively. Outdoor height changes use Rowan's gallop slope. The bake rejects narrow traverses over steep rock and floods the graph from Brindlewick to exclude disconnected shelves. A traveler who lands on one of these can join the reversible network with a one-way descent.

**Across the valley.** Split the outdoor graph into 32 m squares. Keep one crossing per continuous stretch of up to 18 steps on each border. Both banks must allow travel along the stretch. Retain diagonal links without two orthogonal steps around the corner. The local search in `trailgrid.h` assigns 10 to a straight step and 14 to a diagonal. `tools/passes.c` fills each square from each doorway. It stores costs, destinations and runs of up to 32 steps in a single direction. It then walks every encoded connection against the actual grid. A second flood verifies that every point in the field can reach at least one doorway inside its own square.

**In play.** Try weighted A* for nearby trips and smaller maps. For a long trip or a difficult local approach in FIELD, solve only the two endpoint squares. A* follows the baked crossings using exact costs and an octile lower bound. Reconstruct the entry, baked links and exit in order. Both searches reuse the same sparse workspace. The limits are 4,096 visits per search, 4,096 unsmoothed points, and 120 KiB for the principal arrays including local fills. No per-frame allocation. Sheet coordinates are transient. All the planner needs from a saved flag is a world coordinate.

Shortcuts test the baked links around the squares they traverse and recheck the grade of the final segment. The immediate turn also checks live scenery. Only the bends, up to 128 per route, and invalidation state survive in Game. Position, travel mode, target and deviation govern replanning. This is a directional aid. It cannot predict moving occupants or guarantee a shortest path. No walking data enters a save.

<!-- retained text ends -->

[Current page](../../ARCHITECTURE.md) · [Contents](README.md) · [Previous](people.md) · [Next](navigation.md)
