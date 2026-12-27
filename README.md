# The Hollow Crown

**For three hundred years nobody in Avarra saw the sun. This morning it came up, and somebody ought to find out why.**

An open-world fantasy RPG for **Tekko One** and **Linux**. One player, offline. No accounts, chat or real-money purchases.

[Play](#play) · [Your first morning](docs/START_HERE.md) · [Traveler’s guide](docs/TRAVELERS_GUIDE.md) · [Pictures](docs/GALLERY.md) · [Build and test](#engineering)

![Nine places: a village lane, a bridge by a mill, a walk with a very large dog, a flight on a dragon, a wolf having its ears scratched, a town of quilted houses underground, a beach with seals, a snowy town, and a dragon on a cloud above floating islands](docs/shots/one/avarra.jpg)

## A look around

The bellkeeper has been waiting his whole life for this morning. Ask him what woke him. Or take the long way round. There’s a dragon who needs a bed, a clockwork fox whose tail came home without him, and a storm on the mountain that knows its own name.

| [Fly after a kite](docs/guide/crosswinds.md) | [Find Pockets](docs/guide/pockets.md) | [Face Rattlefin](docs/guide/footlights.md) |
|---|---|---|
| ![A dragon and rider following a red kite above the mountains](docs/shots/crosswinds/aRedBow.jpg) | ![A clockwork fox on Bobbin’s workbench](docs/shots/pockets/restOfMe.png) | ![Rattlefin sweeps the boards in the drowned theater](docs/shots/footlights/aFanOfReeds.png) |

Follow **69 stories** and meet **140 people and friends**. Ring 35 waybells, catch 20 kinds of fish, cook ten dinners or invest in eight businesses. The main stories have peaceful ways through. If you like a fight, learn to catch a blow, train with the wardens and take a dragon into a squall.

## What's new

**1.45 · The Traveling Fair.** Knot always leads the parade. Just once, he’d like to see it. [Catch three socks](docs/guide/thursday.md), serve tea to a goose and take a pair of boots dancing. [Watch the parade](docs/shots/thursday/threeTowns.mp4) or [wind up the little one at home](docs/shots/thursday/musicBox.mp4).

**1.44b · The Way Between.** Heading home from the mill? The waybell can now keep the road to Windmere ready. [See where the trip got quicker](docs/archive/releases/1.44b.md#where-time-went).

**1.44a · The Second Hammer.** There’s one hammer in Dot’s practice hall, so why does the floor knock twice? [Take a look underneath](docs/guide/hammer.md), try a different bow at Talla’s bench or [watch both ways through](docs/shots/hammer/twoAnswers.mp4). Keep a spare set of gear and magic for the next long walk.

**1.44 · Three Schools of Magic.** The sun has come up and the wheel at Osier is running backwards. Cress has two thousand trees to save. Ask Joss about ice, borrow a pan from Tuck and learn [what a root can do](docs/guide/millrace.md). You can fix the wheel without waking its keeper. Or you can ask him to fight.

[Release notes](docs/CHANGELOG.md) · [What passed and on which device](docs/VALIDATION.md) · [What’s next](docs/ROADMAP.md)

## Play

### On the handheld

On a configured Tekko One, move **Down three times from Barrelwing** and press **A** on **The Hollow Crown**. For installation, updates and rollback, follow [the Tekko guide](docs/TEKKO.md#launcher-and-updates). The original Doom games are under **X → Left → Native**.

### On Linux

From the repository root, with Bash, GNU Make, GCC, pkg-config, SDL2 development files, OpenGL ES 2, Python 3 with Pillow, and Liberation Sans Bold and Serif Bold installed, run

```sh
./build.sh desktop
./build/crown
```

Set `FONT_DIR` if the two Liberation font files live outside `/usr/share/fonts/liberation`. [Build notes and recording tools](docs/BUILD.md)

## Your first morning

Choose **New journey**. Walk up the road to Brindlewick and look for a blue hat under a bell.

| What to do | Tekko | Keyboard and mouse |
|---|---|---|
| Move and look | Left and right sticks | WASD and mouse |
| Talk or confirm | A | E or Enter |
| Go back or dodge | B | Q or Backspace |
| Find something to do | Click either stick | H |
| Open the journal | Select | Tab |
| Pause | Start | Escape |

[Finding a story](docs/guide/controls.md#finding-a-story) · [All controls and the first walk](docs/guide/controls.md) · [Story walkthrough with spoilers](docs/JOURNEY.md)

## Saving

Three travelers can each keep a separate journey. The game saves as you play. Before switching off, use **Pause → Save and return to title** and wait for the title screen. If a save fails, **keep the game open** and follow [the recovery steps](docs/TEKKO.md#keeping-your-place).

Save format 29 reads earlier profiles. Before changing builds, back up the entire save directory. An older build can reject newer entries even in format 29.

## A sword, a bow and a spark

[Learn Sunsteel, the bow and staff](docs/guide/controls.md#a-sword-a-bow-and-a-spark) · [Try Dot’s bridges and bouts](docs/guide/yard.md) · [Choose skills and Sunmarks](docs/guide/skills.md) · [Keep a spare roll](docs/guide/hammer.md#remember-a-preparation)

## Engineering

Dawnforge is the game’s C11 engine. The same fixed 60 Hz simulation runs on Linux, on ARMv7 and in headless controller tests. The Tekko renders the world at 480×360 by default with a 640×480 interface. [Measured performance](docs/PERFORMANCE.md) · [Earlier timings](docs/SPEED.md)

| I want to | Start here |
|---|---|
| Pick up development | [Handoff](docs/HANDOFF.md) · [Code map](docs/ARCHITECTURE.md) · [Known issues](docs/KNOWN_ISSUES.md) |
| Build or test a release | [Commands](docs/BUILD.md) · [Validation](docs/VALIDATION.md) · [Player test cards](docs/PLAYTESTING.md) |
| Write a story or add art | [Content](docs/CONTENT.md) · [Story continuity](docs/NARRATIVE.md) · [Credits](THIRD_PARTY.md) |

### Where things are

| Folder | What's in it |
|---|---|
| [src](src) | The engine and the game, in C |
| [content](content) | Conversations, signs, the field book and maps, as plain data |
| [tests](tests) | Checks that play the game and look at it |
| [tools](tools) | Programs that build the art, the sound and the packages |
| [packaging](packaging) | What goes on the handheld |
| [benchmarks](benchmarks) | Performance recordings and device checks |
