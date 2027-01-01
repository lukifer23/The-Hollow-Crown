# iOS delivery plan at aabd20e0

This is the January 1 baseline. [The Second Dawn](ROADMAP.md) carries forward these obligations.

The game reference is [2.0 Definitive Edition](UPSTREAM.md).
The iOS build remains in development.
Keep all code, validation and release notes on `ios/duo`.

| Work | Progress | Exit evidence |
|---|---|---|
| Native engine | Running | App launches the real game with its data and existing saves |
| Touch and menus | Two grips, editable icons, one-thumb steering, stationary look, stick sprint, direct scene taps, Guard skills, direct activities and campaign replays | Every interactive screen reachable, cancelable and legible without controller legends |
| Game audio | Directional effects, exact mono fold-down and repeated foreground recovery on simulator | Device listening, route recovery and interruption checks |
| Visual pass | In progress | Matched captures for menus, village, travel, weather, action, foliage, light and shadows |
| Performance | Matched views, eight-minute simulator run and 23,434 verified ticks on the Duo with companions | Warm and cold comparisons, memory stability and on-device sustained frame pacing |
| Save integrity | Original banks retained | Migration and failure suite, progress readback, relaunch and physical device backup |
| Release | Open | Full game, device, battery, accessibility and distribution review |

## Next iterations

The travel stick now turns into a held course and supports looking around
from rest. Exercise the two camera modes on stairs and at doors, during
combat and a sprint, on both grips. The Friends page now separates
portrait gestures from actions and opens to a fresh angle for each
sitter. The [six companion captures](gallery/README.md#friends-at-the-hearth)
cover the modeled hare, bellwing and four household pets. Check Cinder's
wing stroke as an adult in low light, and watch Sasha during a fetch and a
swim. Keep testing a 310-point safe height alongside the usual compact phone.

1. Check direct taps at town boards, the crypt and the vault after every
   camera change. Use the same saves to test the quick tap, a hold and
   both kinds of drag. Check the ring and feedback with Reduce Motion
   and Haptics off. Walk past the object while a finger is down.
   Keep the touch tests for the recap, the nine named weapon choices
   and the Captain's rail passing. Accept and finish a new village job
   and play the Captain's bout on foot. Check that no advice mentions a physical key.
   Keep one thumb free to steer during combat and allow one-finger play at
   the rail. Check both grips and the smallest supported landscape height.
2. The visual pass covers native text, terrain, lighting, shadows, higher
   refresh rates, weather-driven clothing, gravel, meadow relief, animated
   water, fishing, architecture, foliage, bark, animated smoke and fire,
   local lighting, combat particles, flying projectiles, character meshes,
   weapon finishes, detailed faces, a clearer view near walls and moving
   ground cover. Check the [Abbey and palace](gallery/README.md#palace-walls-and-stained-glass)
   from both directions under sun and moonlight. The new fir and leaf meshes use the actual tree
   branches in Hearthvale. Check near-camera cutaways with the stick
   reversed and the raised cedar beside the inn at night. Nearby people and several animal rigs now use curved
   faces in one Metal batch. The seven haircuts have front and back
   checks. The fitting room now exercises all nine lid positions during
   a blink. Test the motion of loose ends while sprinting and turning
   on the physical cover. Draw aims on drag and fires on lift.
   Dragging it onto Dodge lets one thumb cancel a shot while the other
   thumb steers. Test both tired and rested releases in a crowded fight.
   Check that the haptic cue when the stick enters sprint is distinct
   from a fully held arrow. Try the maul at both refresh rates. Confirm
   that turning Haptics off also silences the layout editor.
   Gear is on the action side for both grips, with a single row on
   shorter screens. Check a quick upward slide while steering on the
   physical cover. The fourth weapon stays hidden until earned. The river test now opens a rock with the maul.
   Run and Guard moved beside Attack. The stick alone now covers
   walking and sprinting. The larger center control takes over a duplicate
   quick shot or cast. Use sits on the upper arc within 1.75 button widths
   of the center. Run controls the camera once the movement thumb
   joins. Test a sustained right turn on the physical cover while
   steering past a door, after a hit and with the grip reversed. The cover delivered about 119 frames/s
   in the first short travel sample at full resolution. Recheck the
   busy streets and dungeons over longer sessions. Use the two Metal
   wait timings and touch delivery interval to separate display pressure
   from game work in Bellwater. The cottage orbit checks Reed,
   Cinder and first-person clearance. Four motion replays check guard,
   dodge, aim and release against the real attack clock. Keep checking
   enemy windups, companion movement and camera clearance.
   The new ride comparisons include the skater, ferry, Cinder, teapot,
   leaf, winter fair and model city. Recheck the refresh transition
   from a stopped glide to the next swipe on the physical cover.
   The sky, rain, puddles and snow now follow the game clock. The ten
   island backdrops have continuous shading with the star reveal and
   story colors tested at every quality.
   Lighting and material coverage now includes every enclosed area in
   the 181 journeys. The interior check captures 122 distinct first
   playable views. Check the soft floor shading around chair legs and
   columns at Balanced through Ultra, including after room eviction.
   A second field now accounts for stationary objects between lamps
   and their receivers, including furniture outside the frame. Sweep the
   camera past the Low Crypt waybell and the Boat House workbench.
   The six raised rooms now follow their actual ramps. Check the
   reflected lamps on slate, wood and marble in motion on the phone
   at High and Ultra, especially when descending Rain Stair.
   The clock now drives reflected light as well as the shadow projection
   in glazed halls. Compare the sky behind the West Window and light
   beneath the galley portholes on the cover after the next install.
   Check the drifting dust against a moving character in the beam.
   At night the effect should disappear without dimming the lamps.
   Keep the cottage and inn weather projection, the
   schoolroom entry after a menu and the vault and archive doors in
   regression tests. The cover simulator now solves the last stone,
   beats the Brass keeper and reloads the nest objective with touch
   alone. It also solves Tuck’s mirrors and checks the equipped technique
   after saving and loading. Follow up on device with a prolonged dungeon
   fight, a room with moving lights and the stairs close to a wall.
   Keep the road, parry, rainy
   camera turn and approach to the hearth in the motion comparison.
   Keep the wet and snowy walks to test boot contact and plant movement.
   The pass between Izzy and the snowman also checks camera travel and
   fading objects in the foreground. Review other crowded areas at speed.
   Pause, settings, notice boards and charts now adapt to the safe width.
   The higher-density chart and fitting room use compressed Metal textures.
   Character creation and the five book tabs have 44-point touch checks.
   High and Ultra now animate cloth and preserve the earned markings on
   all 20 outfits. The move guide now supports rotation and scrubbing.
   Supplies, recipes, weapons and market listings have separate inspection
   and action controls. The 25 accessories use the same touch model,
   with paired lights and fitted fabric in the mirror. Business accounts, repair estimates,
   the pantry, school cupboard and wagon basket have direct controls.
   Conversation cards, questions and stories use the full safe width.
   The two design choices require a separate confirmation. World and
   Closer support direct selection, scrollable directories and explicit
   navigation actions. All 26 quilt patches and their two story sides
   have direct controls. The night roads, reflected lamp puzzle, nine
   companion tricks and eight instrument lessons have larger targets
   and end-to-end input checks. Dragon flights now separate steering from
   destination changes. The night mail test flies all six relays with
   guard duty and checks every reply. Six aerial motion pairs check
   flight, wing and rider samples. Check sustained physical delivery on
   the cover during a race or a storm. The inn and caravan now use
   ledger tabs, scrollable rows and separate price confirmations. The
   night glass, fishing, room colors and table games have larger targets.
   All six casebooks now support direct pinning, scrolling and theory
   choices. All three trial bridges, the lamp crossing and each
   Emberfall board now have direct selection and touch replays.
   The hatchlings, nests, flyer selection and loft drawers also have
   direct choices and a safe-area camera. The two cisterns, skating,
   post, teapot, fish book, field guide and Another Dawn have direct
   actions and touch regression tests. The copper pot, river compass,
   survey tower, exchanges and cable puzzles have direct taps and input
   replays. Keep the full 44-point check on the compact and both cover
   layouts. Test the change in camera height under village doorways and
   the return to normal distance with either stick placement.
   Repeat sustained playback after the graphics changes. Verify the new
   frame release and temporary limits under memory pressure on the Duo.
   High and Ultra use two shadow ranges with tighter detail
   around the traveler. Measure the cost against
   the [current results](PERFORMANCE.md).
3. The simulator covers fresh, progressed and recovery journeys, flags and
   job transactions. Try Guard while steering in both grips, then cancel a
   slide. Verify Aa, Undo and reset on each screen. The right-stick test checks a cold relaunch, reversed drag areas and
   a charged shot. The weapon test reads back real speed, heading,
   draw strength, missiles and defense. Keep the travel, combat, menu, rotation and layout journeys passing. The full Metal
   sweep requires successful touch play in the lock, window, night roads,
   Sundrift, loom, wire, both boats, fishing and home improvement screens.
   The replay checks travel text and actions against the full set of buttons,
   including the optional Gear tray. Test more activities with UIKit.
   The compact phone and iPad check control
   placement against the status and objective. The tablet also checks
   the route inspector. Keep the migration suite passing.
4. Repeat the checks at multiple aspect ratios. Protect the player's existing
   saves on reconnection. Verify the exact Release build on the Duo before
   making device-specific quality or frame-rate claims.

Track current findings in [KNOWN_ISSUES.md](KNOWN_ISSUES.md). Update
[HANDOFF.md](HANDOFF.md) and [VALIDATION.md](VALIDATION.md) at each milestone.
