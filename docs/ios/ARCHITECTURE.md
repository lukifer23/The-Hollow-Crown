# Native iOS architecture

## Ownership

`Dawnforge` builds the game, render and audio C sources, the original save
implementation, and the Apple platform layer into a static library. The app owns
the Metal library, UIKit views, scene lifecycle and app sandbox. No SDL, OpenGL
driver, emulator, second campaign implementation or network service runs in
the app. The XcodeGen specification is `ios/project.yml`.

The Apple targets build `ios/Rendering/DFRenderer.c` as the renderer
entry point. The console renderer in `src/render/gpu.c` stays upstream.
Both consume the shared world and scene builders. Apple uses the Metal
pipelines for shadow ranges, haze, materials and display composition.
The host builds the same Apple sources for these checks. `DF_IOS_PORT`
keeps the four iOS detail presets independent of the legacy console
resolution migration, including an untagged High setting from an older
iOS build. Native campaign tests retain the console preference rules.

## Frame path

1. `DFViewController` configures a landscape `CAMetalLayer`. Layout uses
   drawable pixels for the scene and UIKit points for input and safe areas.
   Display-link target timestamps feed the time accumulator.
2. `DFTouchView` tracks fingers by identity. `DFInput` combines stick state
   and edge-triggered presses into the existing `Cmd` structure. `DFNavigation`
   binds a tap to the row, tab or action emitted with the panel. It changes
   focus and delegates gameplay actions to the ordinary game handlers.
3. `DFGameHost` advances fixed 60 Hz steps. A stall is capped at six steps.
   Focus changes drop stale motion and require release of held input. Save
   requests use the canonical completion path. The application pauses the
   display link and audio and clears the accumulator on resume.
4. The scene uses the full landscape aspect with matching field of view and
   culling. A separate transform fits the original interface inside the safe
   area. Renderer panels provide their own controls. UIKit supplies concurrent
   movement, camera and action touches over the Metal layer.
5. `DFMetalGL.mm` accepts the scene builder's fixed drawing vocabulary. It
   binds explicit Metal pipelines from `Dawnforge.metal`, with opaque and
   blended variants. Vertex and index buffers for cached geometry stay on
   Metal. Range updates use ordered blits. A three-slot stream owns reusable
   upload pages and waits for the owning submission before reuse. Textures
   and drawables are real Metal resources. Capture is an explicit readback.
6. AudioQueue takes interleaved stereo signed 16-bit PCM at the bank's
   original 22,050 Hz. Three 256-frame buffers hold up to 34.83 ms of
   source audio. The callback and game audio updates share a serial queue.
   Interruptions, background transitions and media service resets have
   separate recovery paths. While the queue is running the main
   thread checks for progress at intervals of at least 125 ms. It
   requires four observations of the same count over at least 500 ms.
   Before the first observed advance it waits at least 1.25 s to allow
   for startup. A pause or reactivation starts a new observation
   period. Automatic retries after errors are limited to one per
   second. A muted stream remains healthy while its count advances.
   A profile records successful enqueues across starts. Main-thread
   events in `DFAudioEvent` accumulate until the next recorded frame.
   They distinguish a route change, interruption, reset, application
   switch and watchdog restart without recording device names. The
   callback never writes the CSV. `audio_update_us` measures the
   time the game thread spends on mixer updates that frame, including
   waiting for the serial queue. It excludes the driver's session
   activation and the time to open or dispose of a queue.

   A profile times entry to the existing synchronous dispatch and
   the game update separately. Each active fill records its mix and
   enqueue durations. At a new peak interval between fill starts,
   keep the preceding fill through enqueue and all intervening game
   updates on that serial queue. The next synchronous update brings
   back a copy. No extra wait, allocation or file access in the audio
   callback. The game pointer is valid only during the synchronous
   call. The regular game keeps the untimed update. See [reading
   intervals](BUILD.md#reading-a-refill-interval).

   The mixer lives from host startup to host shutdown. During a
   queue rebuild, finish any active fill, ignore buffers returned by
   stop, then dispose the queue before touching the mixer. Reopen
   with the current listener and a short master fade. The original
   voice state, score position and rests survive. Pausing still
   accepts returned buffers because that same queue can resume.

The travel layout reserves the status and direction strips first. Pause,
Book and Map share a row. The host also provides the current health,
stamina, mana, equipment and goal as read-only accessibility elements.
The values come from the same view of the game that painted the frame.

## Glaze and fire

`DFGlaze` marks pottery, shell, enamel and some small costume
details. `dfLit` applies the same sun and weather gain as the brass
next to it. An emissive wick has its own material. `glazeReflection`
returns the view reflected about the depth normal and a polish weight
that rises at a grazing angle and fades between nine and sixteen metres.

The cottage and inn add a broad cool sky reflection. The narrow, warm
one uses the same window projection and blocker test as the sunbeam.
Outdoors the highlight follows the key light, cloud and shadow. Both
paths use the existing local light loop in `bounce`. This gives
the reflected glint the lamp's actual color, energy, falloff and the
same occlusion checks as the diffuse pool at that quality level.
No second list of lamps or extra render target.

## The lamp in Hushwater

`DF_MEASURE_DEEP` adds a 20-byte record to each `underdeep`
step. Only that measurement build includes it in the table.
`DFDeepVisit.h` follows the 26 discoveries and the traveler's
remaining light. Inside the Unlit Rooms, two masks distinguish
an active crystal from one that cannot wake again yet. A
signed timer follows the nearest one on the way in. Keep the
alive mask indexed from `DEEP_FOES`, including the two copies
and two late dimlings. The first six residents include both
snuffers. Their wind-up and the puffs already in flight can
overlap. The boss's own light test uses `inLight`.

A separate host run supplies the game's expected state on
every tick. The report checks the discovery times, three quiet
activities, the first crystal, two puffs, the nine blows and one
reward directly against submitted samples. A frame can span
several steps or repeat one. Use tick numbers for these checks,
and presentation callbacks for delivery on the phone.

## Eight inscriptions and a red flag

The `watch` measurement follows the flag, current pin, two
sheets, inscription bits and the accounts collected from four
speakers. The game compares these to the command table on every
step. The frame report checks the original route's deadlines
for each discovery and answer, including the second visit to
Crook Rest and Bess repeating herself after reload. The expected
reward stays at 24 XP. `watch_windows.py` supplies four sets of
inclusive tick bounds for the desktop comparison and device
report. Keep the same camera input and the field page throughout
each window. No comparison fields enter a save.

## Five suns through the gate

At the Last Watch, the two beacon towers, gate and hall project
well beyond their own cells. The lookout can see the gate in
detail and one tower at reduced detail at the same time. The
hall can fill the arch before its court loads. Both meshes now
share the landmarks' full silhouettes, windows, banners and dials.
Other towers, curtain walls, library and postern keep their
distance rules. The stream radius and simulation stay the same.

## A clear path at the perches

Both approaches run across the perch on the x axis. Each of the
eight fallen feathers on a bank has an anchored stem, asymmetrical
vanes and a flexible tip. The sides share the pale central strip.
Only the ragged edges split. They follow the hillside when wind
would tuck them into the ground. Geometry stays in the usual draw
and shadow batches. No per-frame camera correction.

## The shepherd in real time

Only a `DF_MEASURE_SAIL` build adds the HighWind comparison
to the measured journey. The host requires three full flights,
an earned call after the rescue, both dismount positions and a
valid final traveler. On the phone the same pilot commands pass
through the game step. The host checks discoveries, quest status,
loop, brace, gust, lesson, flight phase, pan, tilt and centering
after every tick. The ordinary Release contains no journey table.

`journey_report.py` uses the active page for presentation timing.
The three visits to Sky Lift, page 45, have their own gaps and
costs. The two shorter windows are subsets of those visits.
Flight frames never contribute intervals to ordinary field play.

## The mist below the Watch

The far field fogged to a flat colour while the mountains behind
it stayed dark all the way down. From the pass, even the treetops
outlined the bottom of the panorama. On High and Ultra, the valley
passes its packed haze colour into a copy of the sky light. The
mountains dip with eye height and dissolve into that same colour
along a broken mist line. The tops of the nearby ridges rise into
cooler, clearer air as the clouds lift.

Apply this last tint to haze at each vertex. Applying a tint after
the depth composite left a bright fringe where the depth filter
met the sky. The vertex path uses one spare uniform, with the same
targets, shadows and sky draw. Interior air, other skies, sun
direction and travel cameras retain their existing inputs.

## The roots of the Watch

The Last Watch is the one field survey with three metres of
vertical error inside an eight-metre fan. Trunks and rocks
use the playable surface at every distance. `dfWatchVertices`
builds its matching 129 × 129 lattice once. `dfWatchPage`
emits 16-bit indices using the playable diagonal. All 64 pages
share the same 16,641 vertices. The 98,304 indices follow them
in the same buffer. They share the existing staging space during
construction.

`drawWatch` submits visible runs between close patches, retaining
caster bounds per run. The valley keeps every two-metre corner
on its shared eastern edge even at the coarsest detail. Other
surveys continue using adaptive fans. The closer surface retains
its faceted tint. Collision, plant placement and cache limits
are unchanged.

## Limestone over the Laurel Stair

The original Watch survey paints two-metre squares on an overhead
map. A single square can cover metres of nearly upright rock. On
this sheet both terrain meshes use just one grey value. `dfCliff`
keeps it in red and stores the horizontal components of the unit
normal in green and blue, including at the stitched corners. Both
meshes take central differences over the same height samples and
one-sided differences at the four outer edges. `watchGround`
visits each near corner once per build. Its 17 × 17 scratch grid
takes 578 bytes. No new buffer or texture persists.

`survey.w` selects this layout for both meadow shaders. All four
profiles recover the original shade. At High and Ultra the rock
emerges between roughly 23 and 53 degrees of slope. Two projections
of the existing slate texture share the dip of the stone and follow
the face around corners. A second scale breaks up the mineral
bands. The ground shader uses the local perspective footprint for
both. Each exposed pixel keeps the season, haze and moving key
light and skips the grass samples. The road can still catch the
wet sheen where the slope levels out. Other surveys use their
existing colour channels.

## The coast and the pass

The original renderer can share the 512² outer paint slot because
the Salt Reach and pass lie far apart. A menu cut or restored view can
land on either side before the shared texture has arrived. The iOS
path in `stream.c` gives each of the four field sheets a complete,
immutable chain at initialization and releases it with the horizon.
The row and cell queues still have their usual budgets. There is no
coast strip to upload on a spare tick.

On an Apple2 or later Metal GPU the Apple Silicon host and native app
sample the original little-endian 565 terrain using
`MTLPixelFormatB5G6R5Unorm`. See the [packed 16-bit table](https://developer.apple.com/metal/Metal-Feature-Set-Tables.pdf).
The simulator always uses RGBA8, as do devices outside the family
check. Its implementation can reject format 40 despite its reported
family. Both paths keep the same chains including the one-texel tail.
Only the terrain receives this treatment. The world surface still
needs eight bits for its material index.

`DFMetalGL.mm` writes new chains directly into shared textures.
District slots can be reassigned after the GPU samples them. Their
updates still use staged copies in command order, with the actual row
pitch in the blit. Do not write those textures directly from the CPU.
The host can choose the expanded path for a comparison.

## A House with Legs

The save already records a changed owner on the first frame of the
exchange. During its 66 ticks `DFKettles.c` draws the newly free pot
leaving the selected seat and the new owner's pot coming from the shelf.
Each keeps its own glaze, dimensions, bail and lid. The receipt can
stay open for a one-second reaction. `DFMotion.c` records the starting
pose tick outside the save. It clears on a change of page or step.
Fractional poses require consecutive ages, the same owner bits, mode
and seat. There is no input lock. Steady and Reduce Motion cut to the
settled state. The last cup hangs from its own bail and admits one
local light and flare at close range.

`kettles.py` builds the shell, body, pincers and legs at two resolutions.
Each figure shares its pose with both shadow ranges. At the boat the
crabs move their bodies relative to the bench. On the salt pans a
half-cycle covers the game's signed travel of 0.31 times the den scale.
Pace affects lift. Applying it to reach as well would slide the planted
feet. Below 31 projected pixels the old silhouette remains. Tor's
lantern always uses the stream geometry so its paper cutout can still
be flattened and tinted.

## The washing line

The Work panel renders `jobAsk` using the current variant. During
a choice, `commissionPanel` replaces the scrollable list. The
answer tap moves one step around the three replies through
`jobInput`. A fresh confirmation commits the selected answer.
Old touches fail when a slip, offer, question or selection changes.
Scrolling the list can still change the highlighted job without
canceling the drag.

The game advances the offer at payment. A receipt uses the previous
job ID and the recorded verdict, including the commissioned reply
and integer half payment on a mistake. Only the game changes the
purse, orders a save or decides eligibility. The Apple layer leaves
the entire job pool and all 76 pay scales intact.

## Turning a keepsake

The pedestal is an accessible menu target. A horizontal drag of at
least six points claims rotation until lift. `DFTouchView` converts
210 units in page coordinates to half a turn, including the first
movement. The preview uses the safe-area projection of the tray.
`DFNavigation` accumulates turns between simulation steps and limits
an unrevealed crown to the back face on the first pass. This lets
`keepsakeInput` observe a crossing even on a very fast swipe. The
original game owns the inscription, bell and journal destination.
Further turns can circle freely.

A tap eases to the opposite face over 18 steps. Steady or Reduce Motion
takes one step. Dragging can take over mid-turn. Cancel, scroll and
other taps clear the animation. The existing preview refresh window
follows changes in spin and expires at rest. Story page and side,
keepsake selection and stage of a pot exchange distinguish otherwise
identical controls when a second finger changes the page before lift.

## Four ways back

`DFWayBack.c` owns the camp lantern and wicket of each of Dot's
four hollows. The whole crown, including the wheat sheaf, waterwheel,
ice or mushrooms, shares coverage with the door. The lantern uses a
second volume. It can cross the lens by itself. The camera skips only
the old survey posts at these two objects and the lamp's walking
fixture. Walking, combat rays and the exit coordinates are unchanged.

An opaque gate and lamp use two reusable entries on the existing
geometry shelf. The gate key follows the hollow. Offscreen casters
can shade the approach, so both entries set `Still.keepShadow`.
The shelf keeps those spans in the Metal draw even outside the color
frustum. Partial and fully hidden objects go through the ordinary
crossing buffer including their shadows. On shelf exhaustion they
can still draw from the moving geometry buffer.

The walking solid sits beside the glass. Only the fully visible model
registers a site, with a post and a raised cylinder for the cage.
The door has a recessed panel, two jambs and a header under one action.
Both require the existing offer and an unobstructed ray. Turning the
camera can leave the prompt available after hiding the model.

## On the hooks

`DFHushwater.c` draws a hook or a crystal in the same rectangle
it registers. The footer follows the selection and leaves a gap when
there is nothing to lift. On a blocked placement Put back targets
the original hook. The actual move still belongs to `panShelf` or
`wakeLake`. Both respond to the selected index plus a single action
in the next fixed step. The footer and the drawing share the same
game state, including a hint that changes after lifting.

`dfHostTapTarget` binds the lifted finger to the stack or lake
configuration, cursor, count, held pan, origin and hint state.
`dfNavContext` also changes on the solved interval and the next
board. A departing board has no active controls. `automaticTicks`
validates the solved state and runs each remaining step on a copy
through the next board or the learned reply. `checkLakeBoard`
separately exercises every available hook and crystal at its UIKit
center on copies of the displayed board.

A physical Hum press retains ownership inside its own rectangle.
The accessibility element sends one activation, so `dfNavApply`
can latch that press for one line. `dfNavAfterStep` stops at the
required count or at the end of the exhale, including a miss.
Another activation cancels. Input cancellation clears the latch.
`lowSong` still owns the timing, assistance and five-line outcome.

## A lamp for three shadows

After `hideAndSeek` moves the Big Dim, the hit counter still
influences the opponent chosen by `advanceEnemy` and the combat
loop. Leave it intact. In `dfUnlitAdvance` recognize the two
splits by the change in the boss's toy count and the shared
wait. Track the previous hit and health. Only the remaining
frames of that impact disappear from the new body's pose.
Restoring without history uses the relative age of the hit
and wait counters. During the shared pause all three turn
toward the traveler, interpolating angles over the shortest
arc. A dissolving copy keeps watching through its last frame.

`dfOpponentBar` uses the boss for health, damage text and
accessible health when either copy has focus. Warnings,
wind-up, auto-aim and direct selection stay with the chosen
actor. These are rendering changes only.

## A bit of dark and a candle cap

`DFUnlit.c` keeps the small shadows and candle caps in the
Unlit Rooms on the pose clock. The old distance phase could
freeze at the top of a hop when a creature stopped for an attack.
Travel starts the next hop. A timer finishes it. The pads keep the
previous floor position and bearing between hops. The body can
turn, compress and spring back over them. The snuffer's handle
joins the pad and the moving bell. Separate envelopes for drawing
breath and aiming keep the nozzle on the missile line at release.
`MISSILE_HEIGHT` names the existing 1.23 m reference above ground.

The same clock runs out of view. A new game, a gap or a large
relocation starts at rest. The field book uses an independent
rest pose. Shadow opacity and the heel use the displayed lift.
The light test still comes from `inLight`. Dimlings rise and
shrink on defeat. The snuffer folds its arm and soft wax inward,
pivots about its foot and settles on heel and rim. Only that
short roll needs the lowest transformed vertex of every part.

`dfFigureAtRange` estimates height on the optical axis at the
distance to the center of the standing model. The smaller
bodies keep the face, paws, ear or loop, and nozzle. A turn near
the edge of the view no longer inflates them because of small
camera depth. Close contours still use `dfFigurePixels` for the
actual projection. The falling cap keeps its contact mesh.

## The Spout

`DFMotion` advances the one-footed pump once per pose tick.
`DFSpout` stores the last landing, compresses the spring over a fixed
shoe and finishes each hop at the live encounter position with a short
lead. It discards history on slot, area, pose or position cuts. The
handle rotates around its pin. The shoe, contact shadow and culling
test travel together to the nest on the existing return clock.
`combat.c` retains the simulated center for selection and the original
warning, pressure radius and shot plan. A visual arc cannot inflict damage.

`DFPail` rotates the oak staves around the pins and intersects the
inner walls and bottom with a horizontal plane. Overflow tracks the
lowest point on the lip. The reservoir dries at the bottom edge, then
the bucket swings upright. The 500-tick cycle is local to presentation.
`DFWorldTap` turns the touch ray into pail space. Only an available
rest interaction can use it. The camera uses shoulder assist in play
and a separate reply shot that respects Steady Camera.

## Travel shortcuts

`dfControlPreset` keeps Guide, Map and Book on the movement side.
Use a column when a row would cross into the scene and the lower
button clears the forward throw. Short screens need the row to leave
room for Gear. On the measured cover move the column to the edge
only if it can clear both camera positions and leave at least
30 points above the stick. Both hands share the resulting height.
`dfControlSwitchSides` normally mirrors offsets from each preset.
If a saved shortcut crosses the camera band, reflect the three
within the safe area together. Validate the whole result before
committing a switch.

To locate reachable papers on the Bell and Wardens' boards,
`dfWorldCenter` samples the face in world coordinates along the
Z axis at each height. Projecting at just the center depth misses
the sheet closest to the camera at an oblique angle. The ordinary
ray and obstruction checks still run on each candidate. No permanent
screen rectangle belongs to the board.

`DFTouchView` reserves one shortcut finger. Keep the initial slot and
command through release. Once the finger leaves the original target
or travels more than 13 points, the press is gone. Another finger
already on the stick keeps moving. A valid release calls `dfHostMap`
or sends a single tap for Guide or Book. VoiceOver activates the
command directly.

## Field magic

`glowAvailable` shares the existing decision in `deep.c` between
`askGlow`, the Guard menu and the touch combat banner. A leap
over a pulse still takes priority. The Big Dim shares a room with
other attackers. Check the source of the wave independently of
`frameOpponent`. In `combat.c`, estimate the first contact from
the current distance, `PULSE_EDGE`, `PULSE_STEPS`, reach and
`releaseDelay` including ice. The contact test itself stays in
`advanceEnemy`. Offer a jump 6 to 31 simulation steps before
contact when grounded, clear of a wall, outside a roll and free
to jump. Reserve the same row through changes of opponent and
keep Switch off that spot until the last wave step.

A valve uses the same `canCool` radius and cold timer as
the interaction. Cress's lesson enables Grow even without a weapon.
A drawn bow keeps first claim on the Dodge slot.

Guard reads the current, possibly mirrored plan. The leaf borrows
Dodge while choosing. A second finger on the leaf tracks that exact
Guard contact. Leaving the leaf, losing Guard or losing the skill
disarms the tap. A deliberate slide carries the held modifier on
release. An ordinary touch on Guide and the bottom suggestion must
both reach `openNext` while guarding. The named Grow prompt, Guard's
accessibility action and a controller chord can still request the
original combined command. The simulation owns all costs and timing.

## Space after a fight

`dfHostPlayState` checks the settled story bit, machine health and
return clock for Dot's four hollows. The overlay waits for the last
finger to lift before removing secondary shortcuts. Returning to danger
restores them immediately. `dfControlEquipment` trims a copy of the visible
plan. Gear shows the underlying saved frames. The Guard slide into Mend
and the bow's separate Draw slot keep their usual destinations.

In the Corrie the leaf, lintel and two posts share one scene identifier.
`DFWorldTap` intersects the moving leaf in panel coordinates and tests
the fixed posts and lintel at their own depths. If all the panel samples
are hidden, `dfHostSceneItem` tries seven points on the frame with the
same obstruction and control checks. Touch release still checks the
current prompt, depth and reach. The open middle stays clear.

## Four hidden finds

`DFHollows.h` translates each campaign approach to its object. The
wishing pool, drum and stand are room geometry. `DFJoinery.c` draws
the basket shell and the sealed card. `DFFinds.c` draws the moving
parts inside the view and leaves the wishes that belong to other people.
`DFWorldTap.c` tests a shallow disk or box, with the ray rotated around
the same pin as the basket lid and the cushion. Each still offers a single
named target. NPCs and nearer objects keep their usual priority.

`takeHoard` owns credit, capacity and repeat dialogue. The presentation
clock in `DFMotion.c` starts on the change to a successful reply. A
fractional tick affects the wrapper, wishes and lids while reading or
leaving early. Area, traveler and movement resets stop that clock.
The resting pose reads the four existing `TUCKED_AWAY` bits directly.
The reply lens in `actors.c` leaves the play camera intact and respects
Steady Camera. No new record, timer or physics enters the save.

## The Corrie

The two posts at each working door still stop the traveler. The camera
tests the snow banks and excludes the swinging door from the old
half-meter post survey. `DFJoinery` tests both posts and the swept face
against the line to the traveler and submits the entire frame, hardware
and panel as a single cutaway. A hidden panel cannot receive a tap.
`DFWorldTap` clips the ray in the rotating leaf's own axes. Solid
surfaces in front and the nearest usable site still limit the action.
`dfOfferedSite` suppresses the action until the latch resets. The slam,
sound, distance, resistance and stun still belong to `shutDoor`.

## Trial bows

The field action, spare roll, trial counter and loose hammer belong
to different systems. A contact that leaves **Shoot** drops only the
touch trigger and its queued edge. On the next input build discard
an interrupted practice draw before routing the command. A paused
fight also clears an unspent pull, including a lift in the same tick.
After release the bench still uses the charge to calculate the range.
Leave both the charge and the flying arrow intact.

Rows at the bench and on the rail turn into a single wrapped step.
Only **Open** can ask Talla for the next story or give the reward.
The two gear selectors use the existing arrows. Only the review can
lead to payment.

For the diagram, borrow a fraction of the draw or flight counter.
The draw counter determines the chosen limb's reach. Only the tip
reaching that mark changes the label to **Reached**. The readout
follows that same event. See [From the string](VALIDATION.md#from-the-string).

## Under the hammer

The live drills use the safe rectangle for projection. The instruction
band stays just above the wheels. The lower corner on the movement side
stays free. `dfHostKeepPress` follows the original control until a finger
crosses its bounds or the action changes. The brake readout follows the
active hold. The last workshop message can outlive it by 109 ticks.

The simulation decides which board is in reach, the direction of an
attack, the parry window and the exact catch. `DFYard` samples the
traveler, boards and press together. The height underfoot blends
across a board edge. A fixed 14-byte history of changed gears lets a
second click carry through the first. Facing follows the shorter arc.
The two samples survive a pause and clear on a new visit.

On release `dfYardPrepare` solves the traveler's nock and tip before
the command consumes the draw. This also works when a 30 Hz callback
skips the last pull. After the command, the latch determines the pin
or a miss. The arrow keeps its shaft length, turns through its first
two ticks and reaches the near face at tick 11. The range diagram
and field missiles remain separate.

## The hand in reach

`dfHostLayout` encodes the offered site as its ID plus one, with
zero for an unavailable action. `dfOfferedSite` also rejects a spent
object or a latched door. The reach value does not change any frame
in `dfControlVisible`. While walking through a prompt, the touch
view keeps every face, shadow, meter, contact and stick. It redraws
just the hand on a change between Action and Use, and skips even
that draw in icon mode. A change of stance, display or gear can
still require the full layout.

The accessibility element for the hand captures the reach revision.
Even a change between two doors that both say Use retires the old
activation. Returning to the first door does not revive it. Reuse
other elements when their rows and subjects are unchanged. The
scene hit test and the prompt retain their separate identity checks.
[Checks at the cottage](VALIDATION.md#within-reach).

### Crossing a threshold

A play context identifies the visit, including the area. A different
visit cancels every finger, stick, swipe, guard choice and pending tap.
The view also discards the old scene targets, advances a revision
checked by accessibility actions, parks the stick and clears any
pressed artwork. Holding through an exit cannot choose the prompt
on the far side. Revisiting the same area does not revive an old action.

The button arrangement has a longer lifetime. With Gear folded, an
unchanged play layout can continue across the threshold. The cottage,
riding, changed equipment, a newly quiet hollow or a need for combat
shortcuts can invalidate that layout. The editor, controller and
cancelled view invalidate it explicitly. UIKit may request another
layout while a button is pressed. Keep the grip only if its model,
bounds, safe insets and Reduce Transparency still match. Always position
the measurement stop button before that decision. The frame trace
counts full play layouts in `grip_builds`. The first frame on the new
side records before UIKit processes the change, so inspect the following
frames too. [Checks](VALIDATION.md#crossing-a-threshold).

## Keeping a menu action on its item

`dfHostTapTarget` captures a rendered control and the selection
that gives it meaning. The shop includes its recipe component, the
pantry includes direction or delivery terms, the ledger includes the
repair and the workshop includes the row, choice and kit page.
`dfHostTapCurrent` compares that information on lift and when UIKit
checks cached accessibility elements. A stale activation fails.
`dfHostLift` also checks the actual hit at the point of release.
Keep changing list rows out of `dfNavContext` so the finger scrolling
the list stays in control. A workshop mode change really does replace
the controls, including when a practice session pauses.

The story quilt uses absolute side choices. Turning to the other side
uses the game's own page turn once. Tapping the active side is quiet.
The conversation's separate story selector keeps its third choice.

## Touch in the scene

`DFWorldTap` collects bounds for rendered characters and active sites.
The Metal camera supplies the exact projection columns used by the world,
including the shift toward one shoulder. The first-person hand camera
cannot replace them. On a contact, the host projects body segments and
tests ray intersections with the current fixture. It uses the real
per-room solids, terrain height and the site exception for the object
itself. There is no depth readback. HUD controls and messages win.

UIKit holds the subject and its action text until lift. A drag beyond
seven points hands the contact to movement or looking. Holding beyond
0.45 seconds cancels activation. Interactions require a matching visible
prompt and the same eligible site at the next tick. Foe selection carries
the encounter number into the game. The simulation rechecks sight, range
and the presence of other awake foes. The high command bits are private
to `DF_IOS_PORT` and the save and command layouts are unchanged.
VoiceOver updates the position of an existing subject as it moves.
Its candidate points include the upper and lower side panels of a
door. Low targets use the top plane with samples toward the far edge
so the Watch stairs remain selectable from above. A companion with
at least twelve of sixteen coverage levels blocks the central part
of its body. This deliberately leaves gaps between wings and paws.

The nine Brindlewick entrances use the closest matching facade in
`houses` for the current eligible site. `DFJoinery.c` builds timber,
glass, metal, lamp cages and stoops in that facade's local frame.
The terrain under the sill sets the number of treads. Both plant
passes skip the strip in front of each door after drawing their
random values. The existing house buffers, projected detail,
light selection and camera and gameplay solids still apply.

## Data boundary

Resources are built on macOS and mapped read-only by `DFArt.c`. The loader
requires each named resource exactly once, checks its size against the
manifest, and rejects missing or empty files. The manifest also records
SHA-256 values for build comparisons. Saved games remain in Application
Support with the existing three slots, two banks, verification, sync and
migration paths. Test journey generation is a separate macOS tool. Only a
simulator build recognizes the disposable UI-test directory switch.

Stopping the host drains in-flight Metal and audio work, releases
renderer resources, unmaps the bundle and unlocks the card. The scene
can be restarted without restarting the process. Tables for streamed
paint refer to the current art slots and never cache mapping addresses.

## Design constraints

Keep console builds on their existing code path. Share game data, interaction
rules and save handling. Isolate renderer, timing, touch and audio platform
choices on the Apple side. Persistent IDs and save contents are independent
of the renderer's display settings. Validate changes against [parity](PARITY.md)
and record measured regressions alongside improvements.

## Image quality

The interface draws at drawable resolution. Scene quality controls the world
budget independently. High allows up to 4.2 million pixels, including the full
Duo simulator surface. The UI uses a 2048² single-channel sheet rasterized
from the original fonts and symbols with unchanged layout metrics. The sampler
has mip levels to filter smaller glyphs.

Outdoor lighting uses the camera, sun, clock and weather from the game.
High and Ultra reuse opaque geometry in two orthographic light views.
The inner 13.2-meter square covers the traveler, weapons and companions.
The outer square covers 44 meters. Both follow the camera in whole
light-space texels, with an overlap for the transition. A tent filter
weights four bilinear comparisons per map and adjusts the comparison
depth for sloping surfaces. The private 16-bit depth array has a 96-meter
depth span. On Apple GPU family 5 and up one instance per layer draws
both ranges in a single encoder. Other GPUs render the same two slices
in separate passes. Weighted leaves and blades bend identically in the
color and shadow passes.
The composite reconstructs world positions from scene depth, applies lighting,
contact shading, wet highlights and edge filtering, and writes to the drawable.
First-person objects and the HUD draw afterward. Offscreen tests use the same
pipeline with a readable surface. Apple-specific geometry and cache capacity
are isolated by platform conditions in the scene builders.

The HUD uses the safe-area rectangle while the world extends to the glass.
The camera for fitted portraits, the Paper Lock, the Eighth Window and
the survey lens accounts for both the size and the offset of the rectangle.
The Metal depth reconstruction uses the same vertical and horizontal
shifts. In free play the camera keeps its full angle. Aim brackets,
threat indicators and enemy marks convert back into the HUD rectangle.

The resource build generates a 1024² periodic terrain material from a
fixed seed. RGBA packs gravel, grass and a two-component slope. A startup
blit fills a private texture with mip levels and a repeating anisotropic
sampler. The second quality preset uses a single sample, High and Ultra
add a rotated second scale, and the lowest skips the detail layer.

A second 1024² RGBA8 sheet carries grain, lime plaster, masonry and
foliage. The geometry assigns materials directly. On a house the fibres
follow the framing and rows of slate follow the roof ridge. Leaves use
three projections blended by the surface normal. They use the rest
positions, so the detail stays on the branch as it bends. The method
also applies to streamed trees. Snow uses a paired tag on the same
surface. The material fades with depth and the lowest quality skips
the extra texture reads. Both swatches share one sampler and require
one private upload each at startup.

Marked river and sea faces use an opaque material byte. The water shares
the existing composite and uses world-space cross-currents, weather,
sun glints, rain impacts and view-dependent sky color. High and Ultra
sample the scene along a reflected ray with at most eight and eleven
steps respectively. A miss uses the sky. The scene contains only visible
geometry, so an offscreen bridge cannot appear in the reflection.
Light pools and spray preserve the surface byte. The original fishing
and navigation rules still determine water levels, catch windows and
which gates can open.

## Motion and power

The display link follows the window's screen. Travel and fishing request up to 120 Hz
on a capable panel. Most menus request at most 60. During a turn or zoom
the fitting room can use the faster cadence for 24 gameplay ticks. The system chooses delivery
within the range. A small timestamp tolerance handles nanosecond differences
at fixed-step boundaries. Each 1/60-second tick still consumes input, advances
gameplay and handles audio and saves exactly once.

For fast presentation, DFMotion retains the previous completed tick and
samples the traveler, camera, gait, nearby characters, pets and enemies in
a display-only copy. Wrapped angles take the shorter arc. Animation time,
weapon curves, landing and dodge samples are fractional. Area changes,
teleports, camera cuts, riding changes, game suspension and menu transitions
drop history. The original game owns every durable decision. Touch camera
motion integrates distance across coalesced events and limits large flicks to
three fixed steps.

When profiling, the renderer measures waits on the three streaming
buffers separately from time inside the layer's drawable request. Both
intervals are part of the submitting frame's draw time. GPU execution
and panel presentation can arrive several callbacks later, so match
those by frame number before comparing them. UIKit marks the first
new touch delivery after a simulation step. Only the next actual step
consumes that mark, even if an intermediate frame draws at 120 Hz.
Canceling input clears the mark.

The profiler can opt into a
[Metal display link](https://developer.apple.com/documentation/quartzcore/cametaldisplaylinkdelegate/metaldisplaylink%28_%3Aneedsupdate%3A%29).
Its update supplies one drawable, a submission target and a distinct
presentation time. The latter drives the fixed-step accumulator.
The normal link keeps using the layer request at composition time.
Both paths share the power policy, input, scene, renderer, command buffer
presentation and background handling. The comparison script checks
that a Metal update never triggered another layer request.

Thermal and power limits leave saved settings alone. A fair thermal state caps
play at 60 Hz and High. Serious heat or Low Power Mode caps it at 60 Hz and
the second preset. Critical heat requests at most 30 Hz and the lowest preset.
The UI always uses the full drawable. Test these policies under real heat and
display-rate changes before choosing a final phone default.

## Touch checks on the host

`tools/ios/replay.sh` uses the real campaign pilot and the app's C host with
readable macOS Metal surfaces. `DF_REPLAY_AUDIT` adds the trace and image
readback only to this host build. Each journey starts at the title after
opening a new card directory. At each named frame and panel transition the
runner records the actual rendered text and targets. It also checks control
centers with the point-to-HUD transform and exercises tap events or the
press, sustained and release ticks for action controls. Those probes stop
before executing a second simulation step. Additional checks branch from
the real game as the pilot reaches selected puzzles, purchases and catches.
The full replay checks that every required branch ran. They exercise taps,
previously earned resources, cancellations and actual outcome flags.
They use a copy of the game, run real ticks and never write a card.
Only the recorded pilot commands advance the original journey. Simulator UI
tests separately verify UIKit gestures, app lifecycle and persisted choices.

## Flame, smoke and local illumination

The Metal path collects light and effect sources at the actual positions of
lamps, windows, chimneys, hearths, spell projectiles and impacts. The effects
use the pose clock and combat timers. They never write to the simulation.
`DFEffects.cpp` projects billboards using the same eye, lens shift and
field of view as the scene. It rejects offscreen particles, sorts up to
384 sprites back to front and sends one instanced draw after the world
composite and before first-person geometry and menus. A soft depth test
handles intersections. Smoke follows the wind. Hot coals have a moving
solid flame and flying embers. The cottage and inn have wood grain,
plaster and woven cloth with distance filtering.

Quality levels 0 through 3 allow 0, 2, 4 and 6 local lights respectively.
The CPU selects sources by reach, energy and distance. The lighting pass
reconstructs the surface point, facing and falloff. High and Ultra check
the depth along the light ray for nearby blockers. The visibility estimate
only sees the frontmost surface inside the view. The main sun shadow map
remains independent. Frame profiles and review captures report both the
active light count and the number of submitted sprites.

## Character rendering

The face sheet draws 112 eye panels and 12 mouths from the original
curves at 1536 × 2496. Sampling the large drawings directly keeps freckles
and eyelids sharp in conversation. The Apple resource uses premultiplied
ink with a four-level private Metal texture. The original generator still
produces the same 512 × 512 sheet by default. Curved face panels and
caps select matching contours by camera distance and active quality.

The blink follows the original unequal intervals. Each face now has
nine lid positions. The upper and lower curves move over the iris,
pupil and glints while the lash follows the outer corner. At 60 game
ticks per second the eye closes over four ticks, rests for one and
opens over five. The renderer samples the same motion between ticks on
fast displays. The head, speech clock and jaw continue independently.
The first eight rows of eyes and the three rows of mouths keep their
addresses. Six more rows start at y = 512 in the original coordinates.
The vertex builder rescales the vertical component before packing it.

High and Ultra use the detailed travel outfit, hairstyle, wrist, hands
and weapon meshes near the camera. Pose, grip and foot placement are
solved before choosing the meshes. The rigid joint palettes mark cloth,
hair, leather, steel, brass and stones on the opaque triangle stream.
The lighting pass uses the marked surface, reflected view direction,
sun occlusion, rain and daylight. Equipment needs no extra render pass.
The display sample also interpolates arrows, staff shots and returning
crescents. Launches, bounces and reflections begin new flight segments.
Heights on straight shots account for the changing terrain below.

## Steering with the touch stick

`DFTravelCamera.c` receives a travel contact from UIKit. A short side
step, reversing, low pressure, aiming, fighting or an active manual pan
keeps the view with the player. A sustained turn eases toward the stick
heading at most once per simulation step. Before the game applies its new
yaw, the adapter rotates the movement vector back by exactly the amount
of assisted turn. This keeps a held direction straight. Returning the
stick to center or lifting clears that correction even between steps.
Terrain leveling uses the grade under successive foot positions. It
skips jumps, large steps and Steady camera.

Only a fresh touch near the fixed center can become a stationary look
after 370 ms. A floating origin or a movement already in progress stays
a walk. Stick look sends turn and tilt, with movement and sprint cleared.
The camera switch is stored in app preferences independently of the save
and the arrangement. Controller input follows the existing game path.

## Close camera and interactions

The [local open-air areas](CANVAS.md) can have an invisible boundary
close behind an entry. On foot the renderer measures how far the
existing eye is already off center. It aims for a lateral displacement
of 46% of the short boom, capped at 1.92 m of arm, with at most 72 cm
of adjustment. Reduced rise and pitch leave room under the objective
for the horizon. The same clearance sweep protects both grips. On a
raised view the traveler and attached gear stay opaque closer to the
eye. Steady, first person, rowing, carts, line travel and mounted
views keep their own framing.

A short outdoor camera arm leaves very little space between the cloak and
the wall. The Apple renderer sweeps an offset from the existing eye, then
checks the line back to the traveler. If space permits, the view moves
above one shoulder. The effect eases out by 3.6 meters and during aim.
On approach, the renderer probes wider margins along the existing camera
arm. This brings the lens forward gradually when orbiting past a post.
With little arm left outdoors, test for clearance from the traveler
to the raised eye out to 22 cm past the requested sideways shift. At the market the lens can
rise to keep the path visible even when a post limits that slide.
The full hard sweep still applies. The ordinary obstruction check shortens the view. On foot, a low round
fixture may instead let the eye pass over it. The renderer measures
clearance from the fixture table or the current snowman's height, then
sweeps the raised ray in 28 steps. It checks the terrain horizon, other
occupants, walls and the roof at each sample before accepting the eye.
Hard collision stays in the game. When a wall takes a large part of
the arm in one tick the
intermediate presentation uses the shortened radius and checks the eye
against the terrain and solids. Steady camera keeps its lens and height. First person, mounts, carts,
cutscenes and special cameras retain their original view. The adjustments
affect rendering and projected markers. The movement and aiming simulation
still uses the original camera.

When someone passes between the eye and the traveler, the body, sewn
panels, props and face ink use the same screen coverage. The crossing
draw packs four bits of coverage and three bits of material into the
paint byte. A four-by-four ordered pattern leaves holes through all layers
at once. Opaque depth still works at the other pixels and both sun maps
keep the full silhouette. The atlas stays in its own pass. Only overlapping
faces need separate ranges. The regular world pipeline has no new discard
test. This also applies to the rollable snowman outside the weather station.

The site strip and UIKit travel controls share a layout calculation in
`dfPlayLayout`. A single clear horizontal interval fits both the main
action and an optional Stories control. It uses the expanded weapon set
for its bounds so opening Gear does not move the target. The Metal quad
shader smooths the rounded edges at drawable resolution.

## Ground cover

High and Ultra select plants within 15 and 20 metres, respectively. The
positions come from world coordinates, surveyed planting squares, road
segments and the actual terrain triangles. The 64-slot cache keys each
8 m square by area and grid coordinates. A private sequence keeps gameplay
and the original survey seeds independent. A smooth scale transition hides
the outer ring. The field of view includes a margin for shadows.

`DFMeadow.c` builds one indexed mesh each for grass, ferns and daisies.
Each visible plant costs 48 upload bytes for position, orientation, size,
tint, wind response and pressure from the traveler's feet. The light and
camera use the same buffers and deformation. In the layered pass the
instance ID encodes both the plant and its target layer. The two smaller
presets skip this work. All presets retain the seeded survey flowers,
which now have folded petals and moving stems.

## Weather and motion

High and Ultra render a moving cloud field and distant ridges over the
field, Windmere, Bellwater, the Spine and the March. The panorama and
cloud noise are two-channel mipmapped textures generated by
`tools/ios/horizon.py`. The sky shader uses the time of day, the weather
and the view direction. Dropping to a lower preset releases both texture
chains.

On ten story islands, `DFSky.h` selects one of eight story palettes. The Metal
sky pass evaluates the 480-unit horizon per pixel with static dithering.
The palette only overrides a copy of the lighting data for that draw.
Cloud shadows in the valley still use the original sun direction. The
higher presets reuse the cloud field for wisps, mist and underwater
light. The story controls Um's color, the inverted horizon and the
exact placement and timing of all stars. No extra render target is
needed. The ten island backgrounds and their fixed story moments are
covered by [the sky check](VALIDATION-1.x.md#island-skies).

The [Kite Sea](gallery/README.md#white-spine) has its own far plane.
`spine.py` keeps the seeded 102 peak positions of `cirrus.py`. It
builds a premultiplied light and coverage strip (8192 × 192) and
seamless relief, slope and fill channels (512 × 512). Each resource
ends in its half-size version. The loader checks both lengths.
`dfMetalPrepareSky` selects one pair for the current scene and quality
cap and replaces the pair on a change. Unified-memory devices fill the
base level directly, other devices stage a copy. Metal builds the mips
before the first sky draw. No per-frame texture upload is needed.

`kiteSky` projects the sun, arcs, upper wind and peaks from the view
ray. Analytic azimuth gradients carry the silhouette through the wrap.
Two banks drift at the foot of the mountains. Projecting three heights
beneath the islands gives nearby clouds parallax in a turn. Their
motion follows render time. Low and Balanced use the small maps and
omit the finest curl. A downward ray can skip the entire skyline. The
original flight floor, island geometry, aiming, weather, collection
radii and collision rules do not sample the painted cloud heights.

Rain and snow use a separate allowance of 768 instances in the existing
depth-tested particle batch. A rolling 40 m cache stores terrain, roof,
river and bridge levels at fixed impact points. Wind and the camera
axes determine the direction and length of rain streaks. During fishing
rain is lighter and the weather pass skips splashes. Ripple cues from the
game remain visible. Rain on gravel also changes the reflected light in
shallow pools. Smaller profiles retain the original weather rendering.

The actor renderer remembers pose and hand motion. Fractional poses sample
the same starting history within a tick. A full tick commits the resulting
history once. When a display cadence skips the tick boundary, the next
sample measures the elapsed fraction from the last available pose. These
buffers are transient and clear when the renderer shuts down.

## Conversations

`DFConversation.c` fits the conversation card to the message, optional
receipt, real responses and safe width. It obtains questions, story
ownership, speaker names and available services from the game. Question
and memory rows select and ask in a single tap. At the two craft choices
a tap selects only the design. The game handles confirmation separately.
Safe text advances use the same rectangle as the reading element, and both
ends of a tap must be inside it. The controller still uses the original
conversation screens.

## Touch panels and chart coordinates

`DFGameHost` fits a 640 × 480 reference page inside the UIKit safe area.
It converts 44 points to reference units before the game builds the page.
Pause, settings, quest lists, boards, People, Places, World and the route planner
can extend horizontally to 920 units. Menus use that same centered rectangle
for the Metal viewport, vertex projection, accessibility frames, hit tests,
scroll pitch and chart gesture origin. Travel and the authored map projections
keep their own coordinate systems.

`DFPanels.c` paints the pause, options and contents pages. `DFMapPanels.c`
reads live station, discovery, direction, route and flag data. Visible rows
derive their pitch from the safe area. The selected card or position is also
a UIKit readout. Selecting a job or a place affects focus only. Confirmation
buttons dispatch the game's normal actions. Dense locations share a picker.
The map drag snapshots both the projection and visible right edge at touch
down, so the cursor stays under the finger as the chart recenters.

## Map resolution and texture memory

The iOS map samples the same 448 relief pages, vegetation roots, village
survey, waterways, roads and foundations as the world. It draws six texels
per metre. Discovery indicators and quest destinations stay live. The main,
southern and eastern rectangles share four metres of surrounding paint
at each join. `DFCharts.h` defines the world rectangles and the byte counts
used by the resource loader. The same rectangles supply the viewport
projection for the three Metal draws.

`tools/ios/block_texture.py` uses Xcode to produce complete mip levels.
Map art uses 6 × 6 ASTC blocks. Eyes and mouths use 4 × 4 blocks and a
four-level chain with premultiplied ink. The asset build checks every KTX
header and size, then writes just the blocks. Metal blits them into private
textures once per renderer start. The game draws these with its existing
pipelines and trilinear sampling. No map processing runs in a game tick.

## Fitting room and terrain at high refresh rates

The display copy used by the live mirror has its own angle and lens.
A half-turn eases over 17 ticks and zoom over 13. A drag takes the visible
angle as its start, even when the button turn is halfway through. The
letter grid routes to the traveler's pen or the companion's nickname
editor according to the active page. Both go through the game command
path. The studio backdrop uses a separate ASTC window and a woven Metal
border that extends behind the safe area. The window stays centered on
the character lens.

A draw can borrow the current, uninterpolated game for terrain selection.
Only the first display sample of a tick can advance the country cache,
including a cut to the title where the lens cannot interpolate. In play,
page priority follows the real traveler. A menu preview passes its own
location to the streamer. Further samples reuse the counts of pending
rows and cells. A missing row still disables wall culling. The previous
horizon detail bands take one byte per country page. Restoring them before
each additional sample prevents a partial camera step from changing the
next whole step's detail thresholds. Every sample uses its own view
frustum. Fixed views used to warm a scene outside the motion path still
load one unit of work per call.

## Close-up fabric

On High and Ultra, nearby characters use their own joint transforms
and outfit palettes. `DFCloth.c` subdivides only the cape panels. It
pins the shoulders and bends the hem with wind, stride, turn and landing.
The cloth follows the fractional pose clock. Raised trim and embroidery
attach to the underlying faces, including both weighted joints at a seam.
Patchwork clips each earned diamond to the panel triangles before bending.
The bow case has a fitted leather cover, bands and feathered arrows.

The colored vertices and signed 16-bit pattern coordinates travel in one
fenced upload. Woven wool, leather grain, combed fibers and overlapping scales share
a mipmapped 512 × 512 RGBA texture from `tools/ios/needle.py`. Each pattern stays
fixed to the material when the character turns. One scene draw covers the
batch and the sun pass reuses the bent positions. A full batch can hold
8,192 triangles. A crowded scene reduces subdivision on subsequent coats,
then uses the original joint mesh. There is no cloth state in the save.

## Characters on Metal

`DFFigures.c` reads the original joint meshes once. It finds the faces
that meet at each edge and rounds a shared midpoint on the tangent planes
of both endpoints. Open seams, edges shared by more than two faces and
creases of 60 degrees or more keep their original outlines on hard surfaces. The face under
the expression sheet stays flat against that sheet. A character's skin,
hair and clothes share a joint palette. Cape panels keep their separate
deformation pass.

The renderer stores 16 bytes per corner before posing. It groups up to
16 source faces per instance. Metal evaluates four smaller triangles
for each source triangle. The direct light and both shadow ranges use
the same transformed positions. Fabric, leather, hair, fur and scales
sample the original positions, so the texture moves with the surface.
High fades in the curvature within 8.5 m at the normal focal length,
Ultra within 12 m. A longer lens extends this range. Two cheaper presets
and distant actors use the original geometry.

The near hairstyles use a separate crease rule. Most of the original
locks are five-sided, with 72-degree edges. Weighting the adjacent
normals by their corner angles smooths the join across the two
triangles of a side. A one-time pass identifies small detached brush
strokes. It blends their light and dark dyes into the locks on the same
joint. Connected details and hard ornaments keep their outlines.
The last byte of a corner holds the dye weight. A highlight follows
the strand direction and the view as the head turns.

Joints 24–27 of the human palette let the Knot, long hair and two
braids trail their roots. The Knot's side waves and silk ties use
28–31 for independent bends from the same root. The latter mapping
applies only to the hair draw. A wolf still uses all 32 of its own
joints. The four spare bits above each corner's light level blend
the moving root and end. Color and shadow vertices use the same
transform. The original CPU path carries the whole Knot with the
primary bend. See [the mantle and Knot](#the-mantle-and-knot).

The batched path covers the traveler and residents, drake and hare,
hounds, the den mother, the brass frame, mill imp, glasswing, hart and
sheep. Other encounters can use their own meshes. If the renderer reaches
the bind buffer limit (16 MiB), 512 cached models, 64 rigs or 1,536
blocks in a frame, it can still draw through the original path.
The cache resets with the Metal host. Saved games contain no mesh data.

## One buffer per tree row

The horizon has 24 resident slots for 40 rows. The CPU retains
separate crown and trunk ranges, along with each patch's bounds.
Before drawing, `dfPackTreeRow` runs the room packer over the
row after snow. It writes full vertices into unused space beyond
the original row. The ground's index workspace is free until the
view assembles its ground draws. Copy those 16-bit indices just
after the unique vertices. If a row needs more than half the
staging array, or indexing would make it larger, upload the raw
geometry. No additional long-lived staging array or Metal object.

Bind the same buffer in both slots when indexed. Spans use the
original corner count and order. The renderer keeps any whole
16-bit offset resident in the colour and shadow passes. See
Apple's [draw](https://developer.apple.com/documentation/metal/mtlrendercommandencoder/drawindexedprimitives%28type%3Aindexcount%3Aindextype%3Aindexbuffer%3Aindexbufferoffset%3A%29) and
[instanced draw](https://developer.apple.com/documentation/metal/mtlrendercommandencoder/drawindexedprimitives%28type%3Aindexcount%3Aindextype%3Aindexbuffer%3Aindexbufferoffset%3Ainstancecount%3A%29)
alignment requirements. Unbind before the country submits
its own changing ground indices. Eviction still replaces the
entire buffer. An in-flight command keeps its old storage alive.

## The road to Gannet

`fieldmesh.c` keeps a horizon row available while the detailed
ground loads. Before the page arrives the same broadleaf crown,
spray, bent tip, rock or mushroom now comes from `standingTree`
in `grove.c`. The row stores stems separately so very distant
trees can still skip them. A nearby patch calls the builder once
for both parts. This preserves colour and wind anchors across
the handoff. The one-page limit, close-tree selection, collision,
canopy opening and actor placement are unchanged.

On the hills, long fir tips come from the close shape at every
other fold. The cedar keeps its lower and upper tiers. Village
sprays follow the same four rotations on both sides of the road.
A closed lower edge follows the inward fold of each distant
broadleaf. `leafLight` bakes the vertical colour change when
building the mesh. High and Ultra let the existing three-way
leaf pattern fade to zero over 22–72 and 22–92 units of view
depth respectively. Simpler profiles retain their shorter range.

In the district loader, neighbouring broadleaf faces share painted
corners by exact position, colour and material. Adjacent folds may
only have a single corner in common. Use the same bounded lookup as
the ground for leaves, including snow, and keep the preceding-edge
check for ordinary panels. Never share across the 16-bit base
change or outside a piece. The 128 KiB upload burst, two 3.5 MiB
vertex buffers and 320 Ki corner limit per district stay fixed.

See [mesh checks](BUILD.md#the-road-to-gannet) and
[cache costs](PERFORMANCE.md#the-road-to-gannet).

## Filtering the landscape

The survey, road grain, triplanar canopy, architecture and garment
shaders measure the projected footprint inside each pixel. Metal
interpolates perspective coordinates a quarter pixel to either side of
the center on both axes. `gradient2d` passes those slopes through each
rotation and scale into the anisotropic sampler. The canopy also uses
the slopes to blend the three projections. A covering edge no longer
needs another lane's texture coordinate. Clear and snow-covered ground
share these fragment functions. The grayscale road grain uses one R8
channel and its authored mip levels.

## Demonstrations and supplies

`DFMarket.c` draws directly from the bag, stalls, recipe costs, pantry
and trade checks. Inspecting an ingredient routes to the existing recipe
reader. Only the associated action button can pin a source. The wallet,
stock and upgrades continue through the same transaction code as the game.

The move viewer shares the adjustable control with route inspection.
Dragging the track selects an exact third of a tick on the live teaching
clock. A separate transient stage clock advances at the same speed and
continues across the replay loop. Pausing stops both clocks, including
blinks and pennants. No lesson clock is part of a saved traveler.
The viewer samples the strike, jump, projectile flight, impact effects
and trail at presentation time. Contact sounds run on simulation ticks.
The temporary preview actor and the player's combat state stay separate.

The 3D platform uses the camera cutout in its projection, a constant
afternoon sun, two ranges of shadow on High and Ultra and the actual
posed cloth stream for its waving pennants. In play, charged staffs,
weaves, blade tips, diving strikes and the maul send their light and
particles to the existing bounded effect batch.

## Fitting room lighting and accessories

In High and Ultra, the fitting room uses the two existing 16-bit shadow
layers as separate lights. A front key casts the hat's shadow on the
face. A warmer fill from the arch catches the silhouette and is masked
by the same cloth and hair. Both views cover 4.14 m across and 8 m in
depth. The receiver offset follows the actual depth range. Exterior
ranges keep their 96 m span. The two lights share the existing array,
geometry and draw pass on devices with layered rendering.

`dfHatShell` fits shaped fabric around the same joints as the hair.
Close views use 24 or 36 sections, or 42 for the seven umbrella panels.
The curved peak on the propeller cap also has a 12-section version at
lower quality and distance. `dfMirrorPose` eases lens changes for the
traveler, Rowan, the rabbit and the bellwing. The code still uses
`fineryInput` to check ownership, quote a price and authorize a purchase.
The touch context distinguishes the quote from the preview.

## Accounts

`DFAccounts.c` draws business statements and storage from `business`,
`innPlan`, `stock`, `inPantry` and `basketPrice`. The money and pantry
pages share the adaptive safe width with the market. Touch can change
an inspection row, the repair cursor, a delivery line or the quantity.
The game alone follows a site, accepts a quote, transfers inventory or
pays a bill. A delivery confirmation replaces all row and quantity targets
with two actions. The navigation context discards queued swipes on entry.

## Directional audio

The iOS target defines `DF_IOS_AUDIO`. The existing distance checks also
return coordinates of the strongest nearby source of each kind. The listener
follows player yaw and the camera orbit. Effect voices ease toward the
source's horizontal position. Stealing a voice releases its remaining stereo
tail. Ambient water follows its actual source. Two taps of ambient history
add room width without consuming extra random numbers. The score and UI
cues stay centered.

The mixer computes the original sample first. The stereo side signal is
limited to the smaller distance to either output limit, then subtracted
from the left and added to the right. Averaging the pair gives the exact
original sample, including when many sounds overlap. The iOS host build
keeps its mixer and scene objects separate from the portable objects.

The serial audio queue runs at user-interactive priority. Profiled runs
mark each AudioQueue callback at entry. Starting and running intervals
measure active playback. Pausing and paused callbacks have their own
return count, long interval count and maximum. Queue priming contributes
to the generated frame counters. Each start gets a new timing origin and
records the delay to its first refill separately.

## Light in the mill rooms

The two windows in each room use the same measurements for the pane
geometry and optical mask. A copy of the save samples the weather outside
the correct door. The original indoor state, scheduler and weather logic
stay in place. On High and Ultra, each window borrows one of the outdoor
shadow layers. An oblique projection clips at the inside of the glass.
The back wall cannot block the sunlight. The shelf, furniture, occupants
and frames can. The two layers are skipped after dark or in a heavy storm.

A separate Metal fragment function handles these two rooms. It clips each
eye ray against the two apertures and traces three samples inside each
visible beam on High, five on Ultra. Dust uses the same window depth and
the existing particle batch. Hazy glass samples the outdoor ridge and
cloud textures. The horizon follows the eye and trim stays on the glass.
The window projection and beam sampling add no work to the field shader.

`DFHearth.c` builds pots, stools, copper work and
linen with the room builders. Stationary meshes live with the original
rooms in GPU memory. Glazed surfaces catch the lamplight. The coverlet
uses the player's actual dyes and retains Mabel's woven rewards.

## Talla's table

`DFKitchen.c` builds the room furniture once. The pot, the bowls
and the torn crust have explicit profiles. A warm flat surface this
size would otherwise pick up the floor material. `DFWorldTap.c` uses
the pot, its handles and the sloping ladle as one action. The tabletop
stops a tap. The camera takes the larger of the two shoulder offsets
as the traveler looks from the table to the bin. The orbit depends
on distance and facing. Changing the prompt cannot switch it off.

The shared `steam` function submits one source to `DFEffects.cpp`.
Six to twelve sprites rise with the scene clock. Pots curl in two
threads, the pool spreads low over the water and only outdoor sources
feel the wind. The existing Metal pass sorts the sprites and reads
scene depth. `dfFXColdFrame` on the host omits steam for one batch,
keeping lamps and other particles for a comparison.

## The Sleepy Paw

`kittens.py` authors two meshes per part for a common 30-joint
pose. `DFKittens.c` moves the chest, hips, weighted forelegs, hocks,
toes, eyelids, ears and eight tail rings. The ink and irises follow
the same blink. `dfFigurePixels` and the current pose budget select
detail. Both versions use the linear Metal figure pass, with the
smaller carving available to the existing CPU skinning path.
The other appearances on the quay and in the play use the same
model. Check their posing separately.

`DFSleepyPaw.c` assigns one place per guest at the fixed step.
`CATS_HOME` and `houseCat` still come from the game. The quest
does not save movement. Crumb, Shadow, Upstairs and Button usually
play. Humbug fills a vacancy in basket order. Cuckoo watches from
the chair. Four paths share two narrow gaps. Each hunter checks
the landing, the gap and then the next steps before advancing.
A repeat wave extends the game from the current positions. The
animation clock stops with the game. `DFPaws` supplies world-space
support positions. Unplanted paws lift to clear the boards through
the last tick of a bound. The fast display samples both ends of
each step, including the moving feather.

`dfCatToy` supplies the wand end and loose feathers to drawing and
direct touch. A near miss on empty space has to clear both the
actual finger ray and the projected anchor. The weighted pot
also works. `DF_SCENE_FOCUS` locates the touch and accessibility
anchor at the same height. The original seven-second action,
notices, rewards and order of cottage visits are unchanged.

The assisted shoulder turns towards the floor show with the same
distance and heading inputs before, during and after a wave.
`dfPendant` fades a nearby cord, shade and globe together using
the existing sight pass. The pool of light stays on the floor.

## Six hiding places

`DFKittens.h` exposes the perch used by the room, marker and
`DFWorldTap`. The cat and its container share one subject. Other
jars, boxes, the worktop and the wardrobe can stop a ray. The
walking solid alone provides no pickup. The game still decides
reach, order and eligibility. Only the last of the six can be
found on top of the wardrobe.

The assisted orbit follows the angle and distance to the shelf even
when the prompt changes. In timber rooms, `nearShoulder` combines
the grip offset with the short boom and allows vertical movement
independently of a blocked sideways step. It keeps that shoulder
through the reply. `dfRafterEye` clips the final eye along the boom
against the lowest crossbeam and both sloping braces. The same
limit works before the first room mesh exists. A replay audit
checks membership and width against `paneledWalls` during carving.

## The Sugar Mouse

`DFHearth.c` turns profiles of colored rings into a stationary mesh.
`DFSweetShop.c` shares the same construction for Dilly's jars. Each
seal follows the facets of the glass. The shop uses the original
candy colors and counter. The cushion sits beside the dishes, clear
of the scales and a possible investment payout. The icing body and
sugar thread use continuous rings. The figure, toffee, savings and
kitten still come from the current game state. The shop never puts a
live cat into the room cache.

The [first pass](PERFORMANCE.md#the-sugar-mouse) showed why the
lighting fields need their own checks. The room can fit in the cache
while the baker has to scale down its contact field and blockers.
Keep both at the original density when adding fixtures.

## Chambers, towers, workshops and homes

`DFInterior.c` records a lighting plan for each enclosed area while the
room builder emits the stationary mesh. Warming the next room keeps the
active room's fixtures intact. At the end of the build, the pass examines
remaining untagged opaque faces for floor level, aspect, direction,
paint and ceiling height. Room builders can supply explicit materials.
A panelled room gets the home finish even when its game flag says
underground. Emissive colors remain available for clues and puzzle states.

Six Brindlewick rooms use the same door builder as the street.
`DFJoinery.c` reverses the hinge and the order of the glass on an
inward-facing wall. `DFBlownGlass` keeps the ripples and changing sky
without drawing an extra diagonal lattice over the modeled bars.
`dfDoorLight` places a single steady light just through the pane.
It follows daylight and cannot replace the main projecting window.
Low skips the room composite. On that preset `windowGain` applies
72% of the same sky fill to a private copy of the existing world and
figure uniforms. Colored panes inherit the tint in the vertex pass.
Unlit clues, the interface and the next camera keep their own colors.
The mat and saddle stay in the room mesh. The stairs, hood and lantern
belong to the street. The cottage and inn have separate shelter glass.

Dungeon floors have bevelled joints. Piers have fluted shafts. The new
lanterns have individual ribs and brackets. In the Snug, the chair seams,
pleats and hems are geometry. The stored furnishing choices still select
the dyes. The mipmapped relief sheet from `strata.py` gives slate, marble,
vault stone and hammered metal different responses to raking light.
Shading normals change after the shadow bias has been calculated.

The registered windows and fixtures use room coordinates. Stationary
lamps and small patches of emissive paint feed the same light selection
as a moving spell. The puzzle code supplies the current position of
moving lamps. Quality limits the final list to zero, two, four or six.
The High and Ultra shadow pass clips the room key below the ceiling.
In a windowless vault it also draws a wider range. In a glazed room
the other layer projects through up to four openings on one wall.
The shared layer spans at most 24 m between pane centers. The renderer
keeps the tint of each opening, follows round portholes and clips
against the actual frames, furniture and moving figures. For the
Drowned Choir the three dyes come from the glass mesh. The same
five-row pattern controls transmission, including the lead strips.
Daylight scattered into the room changes color at dusk. Light from
the apertures dims at night at every quality. Lanterns, stoves and
emissive puzzle cues retain their own behavior. The cottage and inn keep their
dedicated paired window path. Open areas keep the exterior lighting.

High and Ultra seed drifting dust in a stationary volume at each projected
opening. The chamber axes reject particles outside the moving beam and
the ramp height fades them near the floor. The fragment shader reuses
the existing arch and stained-glass functions for the color at each
grain. The window depth masks furniture and people between the grain
and the light. Scene depth independently masks the view to the player.
The batch has room for up to 156 of these particles on High or 248 on
Ultra, divided among the panes after reserving other active effects.
No new depth texture or simulation state is needed.

`dfMotionStep` also guards a change of area that leaves the old camera
in place on a modal return. The first playable frame gets the new
room's camera. A normal turn or a scripted eye change retains its motion.

## Boots, snow and wet paths

`DFTracks.c` observes the same footfall phase as the walking cue. It
records at most 12 recent contacts from the fixed simulation, including
a two-foot landing. Extra display frames only sample the resulting
arcs. A short pressure curve lets grass move back after a step. Snow
marks keep the original 36-entry history. A depth projection rejects
surfaces above and below each print and reads the visible terrain to
choose the tint. A mark crossing onto gravel picks up the color of the
stones. Bare terrain after a thaw loses the snowy tracks.

High and Ultra project the visible impressions and splash rings in
one draw. Wet crests are limited to wet road and water materials. Each
step record has its own seed so the effects cannot change gameplay
randomness. The other presets use the original snow geometry. The
host and replay recorder both advance contacts after each simulation
tick and clear them when the traveler changes, travels or leaves play.

## World and local charts

`world_paper.py` draws the regional geography in the coordinates of the
original world chart. The 2560 × 1200 RGB sheet ships as 1,823,728 bytes
of ASTC 6 × 6 including the complete mip chain. `DFArt` verifies the
size before `dfMetalWorldSheet` uploads it. `DFWorldMap.c` draws the
roads, stops, player, pins, bells and active story from the current save.
The artist's layer contains no fixed settlement labels or secret routes.
Wide layouts place the card beside the map. Narrow layouts stack them.

The world index copies the visible hit regions and orders them by name.
For local sheets, `dfLocalPoints` enumerates known landmarks followed by
`spotList` in the game's row order. The index includes stops outside the
current crop. Its Overview row has the game's row zero. Choosing a row
only moves focus. While the sheet is open it owns all taps, scrolling
and accessibility targets. `lookingAt` temporarily selects the area for
both drawing and site lookup, then restores the traveler's actual area.

## Weapon controls and timing

UIKit captures each finger on contact. The movement stick and drags
that start on Guard or Run share a single steering owner. When the
movement thumb joins a Run drag, the last Run position becomes the
origin of a separate camera control. A thumb that starts on Run while
the stick is active gets that role immediately. The first eight points
remain neutral. At 26 points the camera reaches full speed, with a
small margin on each axis so a sideways turn holds the horizon.
The simulation samples the held rate on ticks. Moving back to center,
lifting Run, cancellation, loss of focus or a screen change clears it.
A weapon owns a drag from its initial press. Draw and the two ways
of shooting a quick arrow share one bow contact. After seven points of
slop, `dfControlBowSweep` keeps the first 24 points at fine horizontal
gain. It integrates a smooth change up to 108 points so that splitting a
sweep across callbacks preserves the requested displacement. Reversing
or resting for over 160 ms restores fine control. Vertical gain and the
three-tick limit on queued camera motion are unchanged. A very fast
flick can still reach that limit.

`DFActionButton` paints the symbol and title at the display scale.
Only the timing ring changes with the move. `dfHostPlayState` reads
actual windup, contact, recovery, counter, bow and parry state.
`DFBattleHUD.c` reserves the weapon strip below the three bars for
combat cues. The status readout includes the current cue. The simulator
traces include speed, heading, pitch, guard and parry ticks, evasion,
bow tension and counts of the traveler's arrows and spells.

## Companions near the camera

The sight test compares an animal's height and projected position with
the camera and the traveler's shoulders. A hare under the lens can remain
visible. The drake uses its animated back joint, so hovering and settling
change the clearance. Its wings also have their own depth test in the
Metal fragment shader. A wingtip close to the lens fades before the rest
of the wing. First person reserves space for the bow and both hands.
Near site markers keep their center but taper with projected depth and
zoom. Their two bevels remain legible at the smaller size.

## Thumb placement

`DFControlLayout.c` computes a full plan in UIKit points. One large button
occupies the resting thumb position, with six smaller actions at a common
distance. The same plan provides menu placement, movement limits and the
rectangle available for location prompts. Controls have a minimum 44-point
diameter, with a three-point separation between their rounded shapes.
Round actions stop at the rim so a look gesture starting beside Shoot
can pan safely. The stick and rectangular buttons can still pick up
a press within four points of their edge. A finger that starts inside
the movement dial uses its visible center. Other drags
begin at the contact position. Steering from Run or Guard moves the thumb
on the resting dial, keeping the source control visible.

On the measured 678 × 466 cover, the large asymmetric inset protects a
camera in one corner. A bounded portion of the clear edge is available to
the lower controls. Both landscape directions keep the camera corner
clear. Other bounds or inset combinations use UIKit's safe rectangle.

The two grip presets have their own button anchors and reserved prompt
strip. A side change reflects edits about the new anchors and checks
the result for collisions. A right stick beside a lower camera stays
inside the safe margin. The menu groups and weapon square trade sides. Previous
profiles remain readable and default to a left stick when no grip was
saved. Free movement and free look use opposite halves of the glass.

Four direct Gear choices send separate Apple-only press bits. The
normal play step checks weapon ownership at the existing equipment
change, after pause, activities and other transitions have taken
their input. A tap or lift over a weapon closes the tray. A canceled
slide never reaches gameplay. The stick finger remains captured.
Two simultaneous choices cannot combine to select a different tool.
VoiceOver exposes the current choice as selected. The original pad,
save and command sizes stay unchanged.

The older control arrays have two fewer entries. The sword and bow
occupy the two existing arrow slots. The loader reads the saved stick
from the old final position and places the two additional controls
around prior edits. It rejects an invalid old plan before searching.
Every proposed placement must fit the same safe areas, quest strip,
context controls and rounded touch silhouettes as a new arrangement.
Only Done writes the full layout.

With combat on the left in third-person travel, the presentation eye
crosses the traveler's back. It checks the arc and the line to the
traveler for obstructions. The sight marks use that same eye. The
canonical game camera, weapon aim and first-person view keep their
original state.

The adjustment page is a modal UIKit view over the paused game. Its
controls and button faces come from the same definitions as live play.
The full plan must pass validation after any move or size change, including
the hidden equipment palette. Reading saved preferences also runs that
check. `NSUserDefaults` keys include the screen dimensions and safe frame.
The simulator test namespace stays separate. The editor owns all touches.
While it covers the game, the display callback updates audio health and
checks for a display change without acquiring a Metal drawable. Closing
the editor resumes normal rendering without replaying elapsed input.

### Releasing a drawn bow

Draw sends the original Guard and Shoot combination once the game
can start Sunstring. In particular, `attackStep` decrements cooldown
before testing the press. `dfInputBuild` waits through recovery only
while that same contact remains down. A separate Guard stays held.
Letting go early discards the delayed press. Dodge interrupts the wait.
The game still owns repeat fire, attack timing and projectile release.

During a real Sunstring draw, UIKit tracks whether the aiming contact
is over Dodge in the current layout. The shared hit test includes a
small allowance for drift after entering the button. Dragging away
clears the choice. The HUD, accessibility value and button show the
selected action. On release, the input bridge checks the current roll
cost again before emitting a single dodge press. The normal game step
handles rolling, direction, recovery and stamina. The fallback calls
`lowerBow` without adding a dodge press. Cancellation, loss of focus
and new input contexts clear the hover and pending choice. The next
input tick calls `lowerBow` on an interrupted draw before loss of the
held bits can fire a shot. An intentional release already in progress
finishes normally.

## Combat motion

`dfMotionAdvance` samples the traveler's actual position, facing, brace
and action once per simulated tick. It runs at every display rate.
The extra state fits in one small record. Each snapshot belongs to one
area, slot and camera rig. Warps, menus and mounts cut the history.
For a large assisted turn the hips and feet catch up during anticipation,
reaching the simulation's heading before the contact tick. A riposte
transfers weight from the guard stance, then extends to tick seven.
The counter still hits on tick five. The simulation retains aim, damage,
projectiles, invulnerability, hit testing and the original save data.

The extra subframe uses the preceding tick to sample guard height,
weapon fold and release, string tension and the beginning and end
of a roll. A change of tool folds through the closed grip. The skinning
filter discards stale joint velocity when the underlying action changes.
During a dodge, the third-person camera follows actual displacement,
bounded to 36 cm of lag with clearance checks. First person and Steady
skip that extra motion.

## Message placement during travel

On a change of layout, UIKit sends the visible control rectangles to
`dfHostSetControlFrames`. The host converts them into the same coordinate
system as the HUD, rounding outward. The initial frame and the host
replays use the full armed layout with the equipment tray open.
During a timed journey, the play layout assigns the disabled Pause
frame to the accessible Stop button. Its hit area is at least 44 points.
The button remains a sibling of the disabled touch overlay. The regular
build excludes it.

A second line below the objective remains clear of all buttons. The game
uses it for locks, race times and danger indicators. During ordinary
travel, short messages can use that space. `DFBattleHUD.c` measures
the remaining text and considers free intervals directly above and below
each obstacle. It reserves the action prompt and each placed message
before considering the next one. A two-line version avoids squeezing long
messages between the thumbs. VoiceOver receives the full text and frame
of each card. A spell's target number can move to an adjacent open spot.
The aiming brackets stay on the actual shot.

## Touch activities

`DFActivities.c` draws the wardens' roads, pet tricks, water inscription
and bandstand. The road uses a 2048 × 960 mipmapped ASTC background.
Edges, post locations, lit paths, dens and remaining lamps all come
from the current board. The water ray uses the moving lamp, water level
and angle, with the same reflection geometry as the game.

The instrument keyboard covers its seams. `dfHostKey` walks every
intervening key after coalesced finger movement. The touch queue holds
two full sweeps and delivers one onset per game tick in arrival order.
Cancelling touches, leaving the page and losing focus discard pending
input. Tune selection is presentation state. The game still decides
when a lesson finishes, an instrument is earned or the crowd dances.

## Frame memory

The final Metal pass clears depth before drawing hands, effects and the HUD.
On Apple GPUs it can keep that depth on the tile and discard it at the end
of the encoder. World depth stays available for lighting and reflections.
Both shadow maps must also survive their own render passes. The simulator,
other GPU families and the `DF_PRIVATE_PRESENT_DEPTH=1` comparison use a
private texture for final depth. A failed tile allocation or a memoryless
command error also selects private depth.

On background entry, finish submitted work and let go of the frame surfaces,
transient upload pages, shadow maps and sky textures. Retain the resident
country meshes and art. Rebuild from the current game state on return.
A memory warning or a GPU memory failure also limits the next minute to
60 Hz and Balanced quality, then Low if it happens again within that minute.
A lower player or thermal setting still wins. The temporary limits never
change the stored options.

### The first submission

The scene renderer warms its real terrain, village and arch materials
in a 32 × 120 offscreen texture. One clear serves the opening view
and up to four additional 32 × 24 survey viewports in separate rows.
Each row starts with untouched depth. The original survey mask must
still include all four sheets. The first visible scene resizes the
texture to the chosen quality and display.

The texture copies used to share that command. The CPU held their
source buffers while it built the whole scene. `dfMetalSubmitPaint`
now sends the 12 transfers after the last map, before building
the terrain. Private textures, mipmaps and the three presentation
buffers keep their original layout. The same queue owns both
commands. There is no extra wait in the gameplay loop.

The startup command keeps one retained reference to check its
outcome. `commitWait` finishes it before submitting any dependent
draws. If an upload fails, the encoder is already closed. The
unsent work is dropped and the existing interruption path discards
the renderer. The first frame, a background drain, a failed
initialization and shutdown all use this path. The diagnostic
separates bytes in temporary texture sources from geometry and
the stream ring. See [the startup measurements](PERFORMANCE.md#maps-before-the-hills).

`dfGLBeginFrame` drains the warmup command before allocating
presentation depth. It allocates presentation color only for offline
frames. UIKit supplies its own drawable. An initial error can therefore
show 0 × 0 presentation dimensions. Encoder reports include the
actual survey target, viewport, pass number and preceding draw count.
See [cold entry checks](BUILD.md#cold-hollow-entries).

### Aborted uploads and recovery

A command error has different consequences from a memory warning. A
failed blit can leave part of a terrain page, room or atlas missing even
when all surface allocations succeed. `DFMetalGL.mm` latches the error
until a replacement renderer starts. The diagnostic belongs to the
submitted command and includes surface dimensions, draw and pass counts
and uploaded bytes. A missing encoder, exhausted streaming upload
page or failed texture conversion also invalidates the renderer before
presentation. The diagnostic mode names the material, font, atlas and
resident geometry transfers. It records allocation at submission along
with the blit count and the frame's scene and shadow geometry, so
a later failure on an in-flight frame keeps its original workload.
Compare current allocations at error collection
with Apple's [recommended working set](https://developer.apple.com/documentation/metal/mtldevice/recommendedmaxworkingsetsize)
as context only. The recommendation does not measure available memory.

On interruption `DFViewController` cancels touches and disables controls.
The host releases the queue, pipelines and all render resources. The
live game, pose history, loaded art, mixer and save directory lock stay
in place. No save is opened, replayed or written for recovery. A memory
error applies the temporary quality policy. A memoryless failure also
keeps private depth on subsequent attempts.

The 448 distance bands in `DFCountryBands` belong to the last
camera, including the eight metres of hysteresis on the way back
through each detail boundary. The host copies one byte per page
on release and restores those bytes after a successful rebuild.
The warmup cameras cannot change the snapshot during a retry.
The same helpers keep intermediate poses on a single simulation
tick consistent. Buffers, indices, visibility and edge joins
are rebuilt. [Orrin's skyline](VALIDATION.md#remembering-the-hills)
exercises the difference between these bands and pending page loads.

Callbacks retry from 250 ms up to eight seconds apart while active.
The new renderer completes initial uploads and refills the nearby
terrain at the frozen position before resuming. No time accumulates
toward gameplay while interrupted. The profile build ends its timed
journey on failure. An interrupted validation run stays failed even
if the optional recovery diagnostic can draw again.

## Flight input

`dfSteeringFlight` distinguishes free flight, night flight and guard
duty from the letter and lamp menus on the same game page. Steering
consumes the analog axes. It suppresses automatic menu repeats so
full stick deflection cannot change the destination or abandon a race.
The arrow buttons and explicit controller directions still reach the
original route logic. Help changes the input context to clear held
movement and altitude. The pilot's side determines the gesture areas,
camera offset in the weather round and altitude button positions.

`dfWingMode` adds the Kite Sea while in PLAY. The frame trace records
1 for the Weather Round, 2 for Rime, 3 for night deliveries and 4 for
guard duty. Button and stick measurements reflect the last simulated
tick of the frame. Previous and Next count every directional hit in
that frame. The four collected label bits and steady timer separate a
manual direction command from an automatic return after a rescue.
A frame without a tick cannot establish a release.
Free flight uses the steering thumb's reach. Boost requires 12–18
points past the stick and at least 78% of its direction forward. A
bank can keep it down to 42% forward and 92% of the radius. Guard
duty keeps altitude and disables the speed gesture. Sailback crossings
still use their own camera and landing commands.

`dfHostAltitude` follows one contact across adjacent climb and dive
hit frames with four points of tolerance at their shared edge. Leaving
the strip ends that contact. Text, accessibility and activation frames
share a centered surface up to 920 units wide. Rime's bag includes the
card and letter in `dfNavContext` so a pending Pin or Offer cannot
survive paging. Revealing the address uses the game's original flag.
`dfPostBag` gives the reading element only the information on the page.
`dfFlightMessage` presents the same authored invitation, replies,
first light and landing choices with a separate reading frame. The
height in the altitude strip leaves the original slide seam intact.
Away from a post, the original Check and Letters inputs both open
`MAIL_READ`, so only Letters remains in the HUD. In reach, `postAt`
selects the named action independently of the steering destination.

`DFFlight.c` uses the current dragon, wind, lamp links, attack timing
and reply state. Selecting one of three lamps is a single step on
the existing selection ring. The directional readings use plain text
so a wind report cannot generate a course-change command. The thunder
panel selects a transient number and the game checks it on confirmation.

### Activity motion

The game advances at 60 ticks per second. On high refresh displays
`DFMotion.c` blends the camera and actors between successive ticks
of the same ride. It rejects changes to the course, boat destination,
flight, game slot and page. A mirror of the game supplies the draw
calls. Play, save writes, collision, scoring and sound use the original.

`skatePoseAt` and `aboardAt` evaluate the original curves at the
fractional clock. The skater's recorded tile and the ferryman's saved
dock stay fixed until the game records the landing. Flight markers,
the tea clouds, Cinder, leaf riders and stalls share the same presentation
time as the camera. A change of target or a new throw takes effect on
the original tick. The model city continues to support a smooth turn
after the reveal. It can idle at 60 Hz between gestures. Display and
thermal caps in `dfHostDisplayPlan` apply to every activity.

### Interior contact shadows

When the room cache builds a mesh, `DFOcclusion.c` clips fixed geometry
to the band 0.083 to 1.72 metres above the floor. The projection includes
edge-on surfaces so a narrow post still shades its base. Floor patterns
and ceilings fall outside this band. Heights weight the contribution of
each triangle. A summed area table produces the tight shadow at the base
and a wider penumbra using radii of roughly 0.15 and 0.58 metres.

The R8 visibility texture belongs to the mesh. It has the same lifetime
and the two share one allocation budget. The hall and shelter materials
sample it in world coordinates and fade the effect with height. Low skips
the lookup. Raising quality reuses the cached texture. Moving actors use
their existing shadows and stay out of this bake.

Six rooms have ramps between two landings. A four-component uniform
describes the slopes along x and z, the intercept and the upper landing.
The room builder cuts geometry at both slope breaks before projecting it
into the field. The shader and material classification measure height
above the same floor. The host checks 258 points per room against the
game's `surface()` function.

### Floor reflections

High and Ultra trace the current scene along a reflected ray for marble,
slate and finished boards. The off-centre projection includes the grip
and the vertical lens shift. The two depth refinements locate the first
visible surface above the floor. Confidence falls near silhouettes,
screen boundaries and grazing angles. The finishing filter widens with
the height of the reflected object. Direct lamp highlights share the
local shadow test. Only lamps in the active light list can contribute.
Rugs and the stitched ribbons at the press keep their woven material.

The reflection uses the scene and depth before composition. Objects
beyond the edge of the screen can disappear from it. The lamp highlights
continue within the range of each light. There is no feedback from the
previous frame, second room draw or reflection texture.

### Equipment and control reach

`dfControlPreset` fits both grips with the whole upper arc present.
`dfControlVisible` applies the context and Gear state.
`dfControlEquipment` then removes a duplicated quick shot or staff
cast from the live plan. This happens before UIKit builds the buttons,
accessibility actions and hit regions. The editor stores every position.
No profile migration or change to saved weapons is required.

The equipped attack retains its combat command when it displays Shoot or
Cast. Draw keeps its own chord and release gesture. The Cast shortcut
stays in place for a learned Heal so Guard can reach the same position
throughout the slide. The full arc returns when Gear opens.

### Keepsake case

The iOS case uses the fitting room's two portrait maps at High and Ultra.
The maps follow the stand, with a side light that clears the back of the
case. The matte lid and padded stand use an opaque material tag. Brass,
steel and cut stones share the equipment finishes. The portrait shader
fades occlusion near each map boundary to keep a clamped edge from
shadowing the wider shelf. The game clock and the traveler's weather
resume when the tray closes.

## Moving interactions and weapon choices

For a tap that activates on release, UIKit keeps a value copy of the
original region identity. `dfHostLift` checks the original context,
site, action, value, command and name before it queues a tap. A list
or door can reuse a region index during a drag. A hold still starts
on contact and goes through the existing release and cancel path.

The two or three alternatives in a Pack row use the same earned
membership and rotation as the shared inventory. The iOS buttons
carry an absolute request for the original, treasure version or
Longwatch. The journal tries the available alternatives on a local
copy and commits a matching choice and one save request. Switching
a weapon class using Gear retains that choice. No item identifier or
bank field changed.

## Companions and household animals

`tools/ios/companions.py` builds the river hare and bellwing meshes from
curved sections in their original skeletons. `DFCompanions` uses the
game's motion, pigments, growth, collar, ears, wings and tail. The tail
light follows the end joint and depends on Cinder's lesson and darkness.
The bellwing shares vertices along each folding axis. The wing seam test
checks the quantized exported meshes in 512 poses.

On High and Ultra the renderer reserves a complete animal before changing
the pose. Culling uses a sphere against the off-center lens. On the
near mesh the rounded edge displacement fades from full strength at 375
projected pixels down to zero at 230. Below that size the same Metal draw
handles 64 flat faces in the space of 16 subdivided faces. The color and
shadow passes share that choice. A fully hidden figure can still cast a
lower cost shadow. When a model exceeds the close range or budget, the
original posed mesh remains available.

`DFGroom` follows the changing cross sections of the four household
animals. Its 8,192-triangle stream shares the cloth vertex format. Lock
roots, barb shafts, scutes and strap fittings stay in local coordinates.
At lower quality levels the original tufts and perches remain. During travel,
a sight checkpoint covers the coat along with the underlying animal.
Sasha tests the distance to her spine. This leaves her visible beside
a first-person player while keeping a drawn bow clear. The bird on a
shoulder needs the traveler's pose. The dog can travel independently.

The shelter composite uses a second mode only for the Friends camera
3.3 metres from the hearth. The depth interval from 4.12 to 6.25 metres
softens distant room detail and rejects foreground taps. Other rooms,
field views and the text pass keep their own focus.

## The drowned watch

`tools/ios/undertow.py` builds the captain, sentinel and lantern parts.
`DFUndertow.c` poses them using the same projected detail and bounded
Metal instance store as the other figures. A single draw can contain
linear faces and curved patches. The audit checks each span and counts
both kinds. The helmet on the reward stand reuses the captain's parts
with the light extinguished. Low, Balanced and distant figures draw
the same moving joints in reduced armor. They keep the weapon, soles,
bell and shield. The light pass never subdivides them. If the bounded
instance list fills, the renderer can draw the same compact rig on
the CPU after checking space for all its triangles.

The game owns the attack counter and timing. `dfCryptAdvance` tracks
wind-up, release, cancellation, shield and bell once per game tick,
including when the enemy leaves the frame. It never spends stamina,
deals damage or creates a wisp. The warning fan shares its close radius
and forward angle with `encounters.c`. The warning for a lantern follows
the game's shot plan and stops at walls. The HUD measures whole words
beside Switch and tries the space below actual thumb controls before
drawing over a tall opponent.

`DFMarch.c` uses the enemy's actual displacement after collision to
predict a landing. Each suit keeps its feet in world coordinates and a
separate hip direction, so turning the shield does not drag both boots
around a corner. The free foot lifts, clears the planted one and settles
onto the tiles. During a reversal, the hip waits for the limiting
foot to turn and the next step frees the loaded knee. A conversation
ends the traveler's attack but preserves the enemy pose. The lifted
foot settles without advancing the combat clock. A preview samples
the two most recent fixed poses.
`DFUndertow.c` shifts and lowers the pelvis to keep both legs in reach
and solves each knee and elbow in its bend plane. The lifted sword
passes in front of the shoulder. The shield hand follows a point on
the door. The captain's blow takes 16 ticks to descend and still lands
at the original wind counter. All of this history belongs to rendering.

`DFMotion.c` finishes the outgoing traveler's joints when a display
interval did not draw the final pose. In ordinary third person in
the Low Crypt, a separate visual boom follows the open side of a pier
and sweeps for walls and doors. The shoulder shift tapers against
the same obstacles. The final projection also places taps and threat
markers. Steady camera, manual aim and first person keep separate
rules. The title warms the village-facing terrain rows.

The room uses arched openings, eight fluted piers, twelve lamp
positions, shadow casters and a wet stone response in
`Dawnforge.metal`. Only nearby lights enter the active light budget.
See [the gallery](gallery/README.md#the-low-crypt) for the isolated
art comparison and the [replay procedure](BUILD.md#comparing-motion-at-60-and-120-hz).

## Reading the frame clock

For CADisplayLink, `dt_ms` is a difference of target timestamps.
`budget_ms` is the time left until that same target at the call to
`dfHostFrame`. For adjacent submissions inside a continuous visit,
estimate host entry spacing as the later target interval plus the
earlier budget minus the later budget. CAMetalDisplayLink supplies
distinct presentation and deadline timestamps, so skip that estimate.
Submission spacing uses the displayed interval plus the earlier
submission delay minus the later delay. Both estimates use original
submission IDs. Skip estimates across missing or reordered frames.
They cannot time a physical finger or isolate UIKit's draw cost.

## Timed campaign measurements

The optional `DF_MEASURE_JOURNEY` build includes commands and expectations
from a real pilot and a separate host simulation. Every tick compares page,
area, position, health, puzzle and attack, plus coins, XP, Low Crypt progress
and the captain's health, wind-up, attacks and second phase. The frame
profile records the same encounter fields on the rendering thread. An
attack that spends two display callbacks in one tick earns one check.

The [measurement procedure](BUILD.md#real-time-campaign-measurement)
also saves a monotonic timeline, tick, route, low-power flag, maximum
refresh rate, [thermal state](https://developer.apple.com/documentation/foundation/processinfo/thermalstate-swift.property),
[battery level](https://developer.apple.com/documentation/uikit/uidevice/batterylevel)
and charging state, and [screen brightness](https://developer.apple.com/documentation/uikit/uiscreen/brightness).
This file records conditions at startup, every five seconds, on power
notifications at the next frame and at the end. Unknown levels stay
unknown. Serious or critical heat ends the measurement. Stop and completion
restore the previous battery monitoring and idle timer policies. Normal
play has no command player or power log.

The conditions file also reports the size of a command with its
expected outcome, the runtime VM page size and the remaining bytes
on the first page of the table. These byte counts stay out of the
frame loop. No addresses are recorded. `reference_kib` counts the
table pages through the last byte of the command at the recorded tick.
At tick zero the span is zero. The memory report compares changes
in that span against external memory on independent samples, including
on result cards between rounds. It leaves all measured totals intact.
Read-ahead, shared pages and eviction can separate the two series.

The Mac readers share one field index and store each frame in a dense
array of doubles. The general reader tolerates a partially flushed last
row in a live profile. The campaign verifier requires a complete trace
and uninterrupted frame sequence. It applies a route-specific check for
the Vault, the paired walk or the captain's fight. Only older captures
without the new encounter fields may omit the conditions file.

## The River Warden

`tools/ios/warden.py` builds two sets of authored surfaces. Both use the
linear figure path with smooth normals. The close set requires over 157
projected pixels and room for the rig. `DFWarden.c` samples the speaker's
gaze and jaw on the game clock even if a frame is skipped. `DFMotion.c`
interpolates between those samples. The Warden looks back toward the
traveler gradually when the lesson moves the player. His whiskers, crest,
jaw and beard follow the head. The cup stays upright in a separate hand
frame. The paddle travels with the other fist and the elbow bends to
connect that fist to the shoulder.

`oarBout` still decides the answer, sound and turn. The two rigid paddles
approach one another for nine ticks after an answer. On a miss the
borrowed paddle follows the actual choice. The scoreboard sits to the
left of the overhead stroke. Waiting for dialogue choices uses menu
cadence after the Warden finishes speaking.

## Shadow passes and command recovery

[Shadows at the tree line](VALIDATION.md#shadows-at-the-tree-line)
checks the whole depth array. For static field, terrain and village
batches, `DFTerrain.h` projects the existing bounds onto the three
rows of each snapped orthographic light. For any axis the largest
displacement from the projected centre is the dot product of the
absolute row and the half sizes. Expand all three dimensions for the
largest possible grass and leaf bends in `Dawnforge.metal`. Keep a
batch on any plane contact, unknown bounds or uncertain visibility.

A joined run keeps the union of its pages' two-bit masks. Mark the
first caster before issuing the run so a split across index buffers
covers every part. This changes only depth submissions. Each separate
pass tests its own bit. For a layered pass either bit keeps the draw
and both instances. Characters, moving props and instanced plants
keep their original shadow draws. Check the wind margin whenever
changing `dfBend` or the vertex positions.

The Mac audit runner renders into the two existing depth array views
in successive passes. A capable iOS device normally writes the two
layers together. Both paths share light transforms, casters, depth
resolution, filters and the receiver. Each submission remembers if
it actually used layered shadow draws. If Metal reports out of memory
on that command, a subsequent full renderer rebuild uses the two
views separately until process exit. This leaves the graphics setting
intact. A memoryless attachment error still has its own fallback.
See [cold launch observations](VALIDATION.md#cold-launches-and-shadow-maps).

## Wolf movement

`DFWolves.c` samples Dumpling, the den, Kevin and the twelve possible
ash wolves on each simulation step, even when out of view. An area,
slot or clock cut starts fresh. `DFPaws.c` keeps each planted pad and
heading in world space. Distance and turning advance a four-beat walk,
diagonal trot or staggered bound. Swinging paws anticipate where the
body will be at mid-stance. The final support cannot leave until the
next foot has landed for a whole tick during a walk or trot. High
refresh displays interpolate between that pair of poses.

Surface samples at each pad, across it and in front of it set its slope.
The chest and hips compress to reach the ground. The front legs bend
at elbow and wrist. Each hind leg solves the knee with an effective
lower reach, then folds shin and instep at the hock. The jaw, brows,
ears, eyes, neck and four tail sections follow separate joints. The
escort uses the second running pup's coat. Choosing that bed for Kevin
keeps one observer, one runner and the sleeping Potato at home while
Kevin is on the road. This is a presentation choice.

Both meshes from `tools/ios/wolves.py` share 32 joints and use linear
Metal batches. The higher mesh requires a projected height over 123
pixels, room in the batch and the existing quality and distance checks.
The shader adjusts normals for the different lengths of the leg links.
The last 24 ticks of flight from battle thin the body, floor contact
and shadow. A stable face selection works in both shadow passes. A
companion cut away by the camera keeps its full shadow. The two
coverage fields share the existing four bytes in the pose buffer.

## The stone and copper hounds

The ford sentry and the Tin Parade pup use their own silhouettes,
finishes and movement in `DFHounds.c`. `hounds.py` builds the two
levels of detail for each from the same joint locations. `DFWolves.c`
shares the paw solver and keeps separate animation histories for the
two new bodies. The original wolf measurement bits still identify
only wolves. The spinning ticket takes a private pose.

The sentry watches the ground height at the traveler. The neck gathers
against a raised shield when the player actually faces the bite. The
jaws close at the original attack tick. A maul interrupt extinguishes
the attack warning immediately and lets a raised leg finish landing.
A change of direction turns the posed body at most 0.166 radians a tick.
Neither the damage arc nor the encounter heading waits for the pose.

Bolt compresses the copper waist, tucks four legs in order and uncoils
during the original drive. The spring can hit a wall or Guard early.
The winding key stops on stun. As the housing compresses, the muzzle,
stance, shadow and touch silhouette move back together by at most one
encounter radius. Contact and hit tests still use the original enemy.

The carving breaks apart in world height order after deformation. At
most sixty glints, four triangles each, share the normal dynamic vertex
budget. If the close model would exceed it, use the small one, then
the existing Metal dissolve. When the instance buffer fills, moving
limbs still use the small pose on the CPU if it fits. If neither fits
or a wolf needs its special fade, the previous model remains available.

## Journey instrumentation

Only the opt-in journey build records and checks the board's five packed
slot words tick by tick, along with the existing position, health, coins,
XP, attack and crypt checks. `ios/Tests/Journey.c` writes them from the
original pilot. Rendered wolf counts and warning, pounce and retreat
state enter the frame CSV separately. One submission can include an animal
outside the final camera view. The measurements do not infer visibility.

A successful measurement pauses rendering, closes the audio session and
writes a short-lived `paused` file. Its lifetime ends before the real
title is opened again. `DF_AUDIO_SILENT` applies to journey queues only
while measuring. Stopping the game releases that state before the title
creates its new queue. A normal device Release omits the switch and the
recorded commands. Ordinary simulator runs can still mute their queue.

## Settling after a missed display

A pedestrian drawn by `afoot` uses the traveler's bones with
their own path and gesture context. They cannot reset the player's
reserved hands or idle clock. Near the market a guest can glance
without shuffling. They still turn their body on approach.

On the last simulation opportunity before advancing, complete any
missing poses of the traveler and working residents in site range.
A stationary visitor who turns toward the player keeps the ingredients
for a missing pose in the existing fixed history, for up to eight ticks
out of view. Use the actual player's position at that tick. Restore
the start of a fractional preview first. Draw no geometry and advance
no gameplay on this path. See [the bell road](VALIDATION.md#passing-the-market-stall).

## Keeping a boot on its mark

The iOS traveler advances [two soles](../../ios/Rendering/DFStride.c)
on each 60 Hz step, before surface impressions. The game owns distance,
heading, stride clock, contact sounds, jump, attack and hit tests.
The visual heading eases a reversal. An assisted strike starts its
turn from that heading and still meets the original contact deadline.
A skipped draw advances both feet. A second sample interpolates their
world marks before conversion into the displayed body's frame.
Break history at a cut, change of slot or area, discontinuous tick,
large displacement or incompatible action.

The heel, ball and toe use the same dimensions as the boot trace.
`roadStep` sets pitch from the rise under the sole, rolls through
contact and solves the ankle around the supporting end. The waist
transfers weight between legs and eases down before either knee
straightens completely. One boot stays behind as the other gathers
when stopping. Takeoff starts at the previous stride with the higher
knee leading and the legs reach back toward the landing gait on descent.
Guard raises the shield hand along an arc relative to the shoulder.
The sword hand and trailing edge respond to effort and the turn of
the hips. Keep [contact measurements](VALIDATION.md#weight-on-the-road)
alongside the film. The world marks do not change saves or collisions.

A raised shield now has a stationary goal for the forward foot.
Retain that mark when starting, changing direction and stopping.
`placement` adds only the strike contribution during a counter so
that the foot cannot advance twice. The raised arm eases through
the middle of its reach. Idle hands entering the view also need a
first velocity sample before interpreting a change as acceleration.
See [Hollis on the bridge route](VALIDATION.md#shield-on-the-bridge).

## Greeting a visitor

A guest who turns in place keeps a world heading for each boot in
their existing pose history. `dfPivotAdvance` chooses one landing
mark at push-off. A reversal waits for contact before lifting the
other boot. `dfPivotSample` follows the short arc across ±π between
ticks. `turnBoot` transforms the marks back into pelvis space, including
the character's breadth, slope and toe angle. The hips shift toward
the support side and the knee bends before full extension. A person
walking to work still uses their traveling gait.

The elbow leads from its actual bend plane. A raised hand travels
in front of the jacket. The shoulder rises slightly to reach the
moving brow. The open palm follows the cuff and rolls outward in
a wave. `helloHand` selects the same side for pose and model.
A crook or sword stays in the right hand. Two-handed weapons, brake
levers and guard take precedence. A greeting lets a previous gesture
settle. An idle habit that started during the wave waits for its next
turn. This state lives in the renderer. See [the map desk](VALIDATION.md#at-the-map-desk).

## The mantle and Knot

[`DFStride.c`](../../ios/Rendering/DFStride.c) advances four pairs of
angles with the traveler's planted feet, once per fixed gameplay step.
Each has a damped velocity and a limit on the angular step. Wind,
turn, pace and vertical speed move the upper fabric and tied hair.
The hem and loose ends follow those movements in turn. Sampling a
fraction of a step interpolates the previous and present poses. A
cut seeds both from the new state with zero velocity. There is no
integration during a draw or between shadow passes. No saved field
or simulation decision depends on these angles.

On High and Ultra, `dfClothPoint` keeps the full curve at the neck
in chest space. Below it, the cloth bends between the raised crest
and the independently turning tails. The same surface carries piping
and embroidery. The [iOS Knot](../../tools/ios/ribbon.py) keeps the
traveler's parting, fringe and nape. It transports the width axis
around three asymmetrical curves and binds a separate pair of short
tails under the band. Each quality level uses the appropriate cut.
See [the comparison](gallery/README.md#the-mantle-and-knot).

## Sailback camera

`SKY_LIFT` uses the active motion rate. `DFMotion.c` accepts adjacent
steps from one voyage, origin, slot and area. The fractional flight
clock drives `wingPath`, the landing fold, the camera, the flint kid's
climb and the seated traveler. The rescue leaves the traveler in place.
The view can pan across ±π. On iOS, Center follows a smooth curve for
at least ten ticks, scaled by the angle to cover. The next drag cancels
that turn at its current angle. Only the camera and gaze change.
The voyage clock, arrival, weather, sound and save use whole steps.
Terrain requests for a crossing use the current step's position
even when drawing the intermediate sample.

## The folded wing

`DFShepherd` shares the existing `SkyPose` and passenger frame. The
head, eyelids, jaw, cheek quills, tail and four legs use 32 joints.
`tools/ios/sailback.py` generates two levels of detail. The palette uses
the existing scute, feather and jewel materials. Six fingers per wing
bend with the downstroke. Adjacent panels share those curves and their
sampling positions. A narrow shoulder web carries the leading edge.
The farthest passes and tight geometry budgets keep the original animal.

At rest the toes fit the grade at each foot. The upper limb and the
second hinge solve in opposite directions. On the last part of the
rescue dive the pads aim at the kid's landing site even while the body
is moving. Takeoff releases the front pair first. Each pad pushes up
before the claw folds back. The perch quills are separate scenery.

At the two occupied perches `renderTravel` also samples the listening
pose between adjacent ticks. A different perch or a clock reset cuts
cleanly. The game still plays the notes and grants the reward on whole
ticks. On the crossing the rider's cloak and hair follow lift, bank and
wingbeat. High and Ultra retain the bent cloth at flight camera range
without keeping the close-up face mesh. The clasp uses the chest frame.

The `dfLit` material test includes the three consecutive animal tags
from fleece through scute. Keeping them outside the sun and weather
gain once left the face and breast at noon brightness on a dark slope.
Stained glass and case velvet retain their own handling.

## Riding Rowan by touch

`DFControlLayout` borrows the Room slot on a temporary copy in open
country. Reserve the entire weapon group before hiding unavailable
slots. The editor, stored coordinates, cottage Room action and profile
format stay the same. Mounted plans omit fighting controls. The rider
keeps the same steering, camera and sprint contacts. Dismount and Rowan
use independent release actions, including VoiceOver activation.

`DFInput` gives the first tick a held-only `DF_ROWAN_CALL` and then
continues the whistle while `rideInput` reports it active. This avoids
a Face press which would also snap yaw and pitch. The original game
still checks the unlock, progress to tick 25 and safe ground. The
whistle ends on a second tap, closing Gear, another gameplay action,
touch cancellation, a controller switch, focus loss or context change.
A Dismount release reaches the original dismount path only while mounted.
Getting on or off retires old button contacts. No menu preference,
save data, command size, trial score or controller binding changed.

## Rowan on the road

`dfReinsAdvance` carries each hoof in world coordinates at the game
rate. The shared `hoofprint` phases still define four walking beats,
diagonal pairs at a trot and a split gallop. Limit the sweep relative
to the moving shoulder as the phases change. Retain the location and
orientation of a loaded foot. Show at least two ticks clear of the
ground on a new step, so a 30 Hz view still sees the transfer. At rest
bring the extended feet home on staggered arcs. Use the original
jump height. A bounded chest pitch, sliding shoulder and yielding
haunch take up reach before a leg locks. The upper hind bend is the
stifle, the lower one the hock.

`dfReinsSample` interpolates adjacent targets and suppresses a contact
shadow during transfer. Keep the same saddle transform for the rider.
Gate numbers share the riding field. Only getting on or off changes
rigs. Finish the poses of villagers on skipped ticks even when the
traveler has no on-foot action. The hanging sun outside Tor's room
can cross this higher camera. Screen its board, arm and hangers as
one assembly. The iOS lens skips the old probes for this sign. House
walls and eaves still stop the camera. Keep lateral clearance under
cedar canopies, with checks for the entire boom.

`renderedFloor` matches Bellwater's sloping end boards and the terrain
where it overtakes them. The eye correction removes the blend of
both original collision heights from a fractional camera sample.
Movement, saves, targeting, gates and rewards still use the original
world. On the approaches from Windmere and Bellwater, spend spare
uploads on the paired gate's arrival point. Skip frames already doing
district work and share a single request across display samples.

## Windmere sunharts

`tools/ios/sunhart.py` cooks two cuts of the coat, ears, gaze, brush,
front and hind legs, split hooves and tack into `DFSunhart.inc`.
`dfSunhartLook` selects a linear Metal batch by projected height,
quality and space. The small cut can use the original CPU path when
the batch is full. Keep the distant silhouette, ride variants and
equipment rules in `sunhart`.

The leg solve stays in `hart.c`. Each ring down a leg shares points
with the next. The spare sail and tip joints turn the four rings at
the knees and hocks. Two more turn the hind stifles. Normalize the
adjacent axes before bisecting them to avoid shaft stretch pinching
the fold. The white tail follows two more hinges after the dock, with
a later phase toward the tip. No new history goes into the save.

The reed fawn has a shed tine and pale dapples. The white stag keeps
the copper fork target in Blackroot and the three living perches in
`nectar.c`. Mallow keeps her procession baskets. Rowan's harness has
a post star, swinging bells and the collar studs for the reins.

## The post rider

The traveler's rise, lean and turn use the same `HartSpring` as the
mount. `dfSeatLeg` sets the load on each stirrup in saddle space, solves
the hip and knee, then places the boot against the resulting shin.
`sunhart` returns two collar studs through the caller's frame-local
storage. Each `dfSeatTack` strip runs from an actual hand to its stud,
with slack between them. The cart handles and the Shadow Shepherd
retain independent attachments.

`tools/ios/post.py` reuses the livery pattern. The letter, seal,
satchel and scroll share a rigid joint on the chest side of the
garment pass. The split cloth and hair follow the stride with a lag
at the ends. The renderer reuses a spare CPU joint for the pack.
The separate Metal pose is still free to use that index for a hair
tip. This state is computed on demand and never enters the save.

## Rime in flight

`windDragon` still obtains the chest, throat, gaze, ear bells, jaw,
wing pivots and steering fan from `courierPose`. During flight on the
Apple build, `DFRime.c` maps the pivots into a second rig. It reserves
16 joints for independent upper limbs, lower limbs, wrists or hocks and
toes. The two outer wing groups trail the spars in the downstroke and
lie flatter on a glide. The train narrows and the feet draw up at speed.
`tools/ios/rime.py` builds 6,028 and 11,688 faces for this part of the
animal. Both meshes share pivots, palette overrides for the twelve
plumes and a linear Metal pass. Check capacity before selecting the
larger mesh and reserve scene space for the head and rider. The original
coat is the fallback when even the smaller one would crowd the scene.
Perched Rime still uses the original resting pose and geometry.

The same saddle transform places the pad, bridle studs, traveler and
stirrups. `dfSeatLeg` solves the rider's two segments against each moving
tread. `reachHand` guides the wrists and `dfSeatTack` hangs the two reins
from the final grips to the studs. The head follows a bounded sine of
the viewing angle, so a wrapped orbit does not turn the neck through
the entire range in one tick. The garment and hair respond to the
bank, air speed and delayed wingbeat.

Feather collection resets the flight boost to 105 ticks. A renewal
during a boost previously unloaded the wing, jaw and chest instantly.
`dfMotionStep` keeps the previous stroke pressure for that renewal,
including ticks with no draw. `dfRimeThrust` blends it into the first
16 ticks of the new pulse. It clears between flights or when the boost
expires. This value belongs to the display and never enters a save or
the calculation of speed, collision, damage or experience. On approach,
the automatic reveal uses a shorter arc. A normal hover pulls back
0.235 m less. Steady framing, manual orbit and flight input keep their
original ranges.

## A wing over the mills

The Kite Sea is a pinned room. `islands.c` records the first corner of
each shelf as it builds the existing static mesh. `chambers.c` reuses
the indexed room ranges, measuring every corner including icicles.
Adjacent visible ranges coalesce. If packing or range validation fails
the whole room still draws. The flight model and dynamic actors never
use these draw ranges for simulation.

On High and Ultra the sky lens uses the existing two Metal depth maps.
The 10.5 and 32 metre radii follow Rime and the high turn, 14 and 25 m
ahead of the eye. The key follows the painted sun's azimuth, lifted
above the ridge for readability. Map axes snap to texels. The guide,
pickup hoops, sparks and streaks use `DFKiteLight`. All three corners
of each luminous triangle stay out of both depth maps. They remain
visible in the world depth buffer. The low profiles keep the original
cost without shadow maps. No new shader pipeline or map pair is needed.

## Blankets and bread

`DFLandings.c` keeps both tower bases and the original compass
bearings. The exposed frame, curved plaster, shutters, arched door,
roof ribs, bell posts and enamel are in the retained island mesh.
A tilted axle carries the working spars. Each cloth row stays on its
spar at one edge and bends with the gust at the other. The same
basis places the strip left on the stopped frame. Render time drives
both, with no integration step or state on disk.

Only a change in the sent bits can start a bell swing.
`DFMotionStep` keeps that bit in display state until the delivery
timer ends or a new event takes over. Repeated replies, wrong guesses
and pickups cannot start the motion. The pennant uses the saved
delivery bit. The price, XP, route and `postAt` tests stay in the game.

`framedLens` applies the same scale as `aim`. It adds or subtracts a
multiple of the depth plane for each side of the shifted picture,
keeping the original rounding margin. The room, crowd, field, wheel
and nursery tests use this projection. The moving post bounds include
the blade tips and their shadow side. The higher guide remains independent.

## Gran's lamps

The brass shells have a fixed fracture, a turned belly and a dark
interior. The letter reports an old escape. Delivering it moves the
bell and raises a flag. It doesn't hatch a new animal. The wicker,
shells, orchard trunks, leaves and branches share the retained island
ranges. The moving lamps take their pivot from the very same branch
coordinate used when carving the room.

`DFLandings.c` reads the delivery bit for Frost Orchard. Only a new
seal uses the 43-tick reply clock, including fractional display phase.
A later visit starts warm and another pickup cannot relight the row.
Five shutters peel back around each amber core. Socket, stem, metal
and glass swing together. The stems and panels keep casting shadows.
The glass has the flight emission tag when lit. Each tree uses one
light at the intensity-weighted center of its lit pears, so all three
trees fit the High light budget. The effect pass depth-tests each glow.
The artwork has no private clock, allocation per lamp or saved state.

## The first fire

The First Hearth uses one retained bowl, staves, stonework and
cables. The pendants share their pivot with the middle of the span.
`DFKite.c` builds twelve folds of fire in world space. Cross sections
narrow, bend and advect the crest at different phases. Thirteen
cinders taper at both ends of their flights. The bed and the upper
flame feed the capped local light list. The crown and bowl still cast
shadows. The burning parts use the flight emission material.

`dfMotionStep` distinguishes a new `firstFire` from a lit hearth on
reload. Only the change from cold to lit uses the 66-tick clock. The
rise occupies its first 53 ticks. A fresh delivery and the new fire
can request faster presentation during the reveal. A half sample
borrows the hover stroke, recovery, pose time and camera, keeping
the committed reward, paper and position current. Opening the
reply itself is a cut.

The world lens uses the same safe-area mapping for play and mail.
`dfWorldToHUD` projects the center of a post with Metal's actual
columns without making the post a world tap target. In a reply,
the paper goes in the opposite half of the view. The player's
decision stays below the reading area at the foot of the display.

A contact on the exposed sky can claim a look gesture. The first
six points absorb small movements. Further motion goes through the
bounded touch look accumulator. The host uses the same sensitivity,
inversion and pitch limits as flight. It holds the current paper edge
until leaving the reply. No autopilot or thrust runs behind the paper.
On release the fast preview expires after 12 ticks, subject to any
ongoing reveal and the ordinary display and power limits.

## Back to the Spine

South Gate borrows its red columns, sun and votive cloth from
`sanctuary` in `winter.c`. The arch sweeps one section along an
ellipse, including the underside and lip of snow. The sun is legible
from each side and repeated on the paving for the steep view from
the rider. The stonework is part of the gate's existing retained
range. Each of ten short panels starts on the same knots as the cord.
Five segments turn successively under the wind. The curve uses scene
time with no accumulated physics state. The guide keeps its existing
range and destination. The smaller flecks at this stop taper out
before circling back. They do not cast a shadow or give a pickup.

`dfPostCard` also allows the sky pan during the South Gate decision.
The existing choice actions stay at the foot of the view. A pan pins
the paper until the card closes or the safe area changes. In the latter
case UIKit cancels the old touches first. The host can then project the
post in the new geometry. The departure invitation on the ground and
paging through the bag have their own controls.

## Field patrol

`DFPatrol.c` samples the actual encounter on fixed pose ticks. An
unrelated save, area change, large displacement or discontinuous tick
resets the anchors. The imp uses `DFMarch` with shorter steps. Predicting
which boot will trail after a turn and settling on both feet after
braking leaves the bent knees within reach. The original march uses
the same step function with the short-leg option off. Interpolation
only samples these poses. The steering filter never writes to an enemy.

The warning raises both hands. An increment of the attack count releases
them, even if a guard has already cleared the windup and stunned the imp.
An interrupted warning relaxes without a release. A guard needs the
matching shield and ground effects in the impact ring. For that pair,
the draw pass lifts the latter effect to the knuckles and preserves its
lifetime. The index, position, original color and height guard against
slot reuse. Game effects, damage, parry windows and saves are unchanged.
The wheel, sprouts, eyes, boots and hammers share one Metal palette and
the same defeat mask in both shadow and color passes.

## Lantern flight

`DFGlasswing.c` keeps one presentation clock per flyer. It derives
bank and pitch from travel, settles over the existing launch point
and recoils only when the attack count changes with a newly spawned
missile. On a discontinuity, start at the encounter's heading.
A ticket uses an independent pose. The story, warning line, collision
radius, projectile and targeting rules still belong to the game.

The forewing and hindwing have separate spars and hinges, with shared
rings along the folds. The moth folds its legs under the lantern.
The kites instead spend those joints on two trailing strips. Both
edges start on the moving lower spar. Each segment keeps its length
and turns aft as it approaches the floor. The dots and brass stars
remain on the smaller mesh. The near camera adds surface curvature,
cheek tufts and fine accents. The figure batch uses the same pose and
dissolve mask in the main and shadow passes. Interpolated play also
samples the common defeat recoil between ticks for the body and contact
shadow when consecutive fade counts agree.

## A gap in the fir

The camera can see past trees on the way to the traveler. During outdoor
combat it now checks the ray from the rendered eye to the current foe too.
`DFMotion.c` uses the existing `dfCanFocus` check at 60 Hz. A smooth
eight-tick opening follows the aim height. After losing sight it closes
over ten ticks at the last known position. Switching foes closes the old
opening in four ticks before starting the next. Changing area, slot,
page or clock continuity cuts the history. The render pose interpolates
the center and strength. The simulation, aim selection and collision
queries are unchanged.

Only nearby tree spans pass through the second cutaway. A span that
qualified just for the foe keeps its original detail and bypasses the
traveler depth clip. In the leaves pipeline the otherwise unused survey
vector carries slope, elevation, strength and depth. The parent tree
and its fine sprays share the wind, projected opening and screen lattice.
Use the ordinary spray pipeline unless the close branches need a cut.
No extra shadow pass, sight texture or depth readback. Rocks, structures
and interiors stay opaque. The trunk remains solid for movement.

## The river chest

The sun tea, coins, experience and claim flag still come from
`packFind` and `award`. In `dfMotionStep` the transition of `FOUND`
into the chest dialogue starts one 32-tick shutter roll. The previous
and current pages can differ. Interpolate only the lid across that cut.
A saved traveler with the reward already claimed sees the open chest
immediately. No timers or new fields enter the save.

`DFCoffer.c` keeps the slats, axle, lining and folded letter inside the
original walking bounds. Each slat slips down the back, leaving the
note in the tray. The reply uses the presentation eye. Steady mode
leaves the world eye alone. The meadow skips plants that would bend
into the case after consuming their normal placement draws.

The simulation selects a nearby site again on its next play tick.
`dfOfferedSite` rechecks availability for display, layout, tap identity
and queued activation, preserving the pinned resident rule in `nearest`.
An invalid site uses a render copy with no target. Never search for a
replacement under a waiting finger.

## The Drowned Stage

`DFTheatre.c` reads each pipe mouth, the flowing path, the blockage
and the five hinge positions from `stageWater` and `hingeAt`. A wheel
tap sets the row and passes a single turn through `stagePipes`. The
original board owns counterweights, hints, saved turns, release, XP
and the three lamps. Reset clears only this drawing. A held Reset
or Test flow remembers the drawing. A held Turn remembers its wheel.

At the rail and the last seat, tapping an option moves focus. The
choice forms part of `dfNavContext` so an earlier press on Choose
cannot answer a different question. `curtainInput` alone commits the
decision. `greenCamera` frames the paper and singer above the choices.
The reply separates what this tap does from where to walk next.

On the host, `show` restores the submitted panel around extra puzzle
and map probes. Gesture comparison uses the same frame whose regions
were written to the report.

## Old Harrow

`DFHarrow.c` tracks the resolved axle once per simulation step. The
encounter's walk phase can advance on a failed move. Each wheel instead
takes the distance along the mid-heading, less its signed offset times
the angle turned. Both irons stay at ground height when the beam
pivots. A damped hinge tips the stolen hat. The same model appears in
the book and in the field. Only the field uses the live pose history.

The warning, damage and recoil clocks belong to the game. After the last
blow or song the machine has 48 ticks to reach its usual resting place.
It compares the straight return with the two paths around a square
corner, once, against the traveler and three haystacks. It pivots between
straight runs, can reverse into its last row and faces the entrance at
rest. The floor contact and proximity test use the same moving center.
This short return is visual. A traveler can still step into its path.

On the iOS branch the third-person assist can lift at the long windup.
`DFMotion.c` spreads abrupt movement of a clear boom across ticks.
The stored view, movement, bow aim and first person keep their original
response to impact. In `world.c` only the camera ray can pass through
the hay. The banks remain solid. `DFHollows.c` builds three bounded
meshes once and submits them through the same coverage pass as a
Corrie door. Straw and cord fade together, casting a solid shadow.
The chaff stays in the room mesh. A separate picking cylinder still
covers each solid stack. See the [field tests](VALIDATION.md#old-harrow).
