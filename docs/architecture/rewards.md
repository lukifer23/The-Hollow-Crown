# Treasures worth finding

[Back to the Ledger](ledger.md) · [First clues](../guide/seasons.md#finders-keepers) · [Compare the Pack](../gallery/number-nine.md) · [1.105 checks](../archive/releases/1.105.md)

## Four trails

Velvet’s notices name a first stop. `sideSite` follows the next clue. The [compiled inventory](../../benchmarks/desktop/1.105-ledger.json.gz) joins each trail to three actual sites, the corresponding arm and the arch back home. Earlier versions exported the first prop index as if it were a site. The in-game route was already correct. Keep those old files with their releases. [Ledger checks](../../tests/ledgercheck.py) reject substituted, missing and misplaced links.

Each clue has to open before it counts. The [treasure walk](../../tests/trove.c) checks the destination, works the mechanism, talks to the site and checks the next step. The last step grants the weapon. The first change in the holdings table is only the first clue. Look at `finds` and the step on Continue.

| What opens it | Stops in order | Against the same level 25 traveler’s ordinary weapon | Why keep it |
|---|---|---|---|
| Bodkin, Frost | Bellwater Falls, White Spine, Drowned March | 31 against 35, 3.6 m against 3 | A quick first hit with a step in. Keep Sunsteel for its grip and stronger cuts. |
| Hopscotch, Glow | Windmere, Owlhold, Hearthvale | 29 against 32, both 16 m | One arrow reached three separated hounds in the controlled check. Use the ordinary bow for adjustable limbs and Firefly. |
| Come-Back, Frost, Glow and the maul | Glass Coast, King’s Rest, Hearthvale | 34 against 42, 9 m against 12 | A target four metres away took the returning light twice. A moving foe can get away. Reach farther with the ordinary staff. |
| Number Nine, maul | Hearthvale, Blackroot, Emberfall | 45 against 49, both 3 m | A longer stun on small foes and a timed swat that sends a shot home. Keep the bell maul for the stronger blow. The pan also cooks. |

Those are displayed damage and reach, before the individual attack, target or an extra hit. The [base gear](../../src/game/story.c) starts at 19, 14, 24 and 28. [Treasure modifiers](../../src/game/trove.c) subtract 4, 3, 8 and 4 from the corresponding blow. The traveler above has the full XP bonus and all twelve oddities. The Pack check puts each weapon away, sees the damage change, and gets exactly the same setup back. The controlled attacks use their own targets and preparations. [The Crypt comparison](../archive/releases/1.104.md#eight-preparations) uses different equipment again.

Talla gives the first three weapons away. The maul costs two sky glass and a honeycomb. Her [forge](../../src/game/items.c) improves sword, bow and staff for 15, 12 and 17 coins respectively, with one glass for either ranged upgrade. The [grip trial](../guide/yard.md#try-a-different-grip) and [bow practice](../guide/hammer.md#try-a-different-bow) let the player try the timing before spending. Six coins and one glass unlock both grips. Eight and one glass unlock the other limbs. A further glass after the mirror lesson buys the Glow socket. Changing back costs nothing. A [spare roll](workshop.md) stores a selection from one owned collection. A pan left in the spare cannot cook supper.

## Gran’s pan

The traveler’s first lesson in star jam earns the recipe, ten XP and five Crafting. The [new ending of the trip](../gallery/number-nine.md) spends 11 coins on two flowers and honey, then makes the same meal outside without wearing the Pocket Stove. A first preview is cancelled. The second is eaten. On Continue the ingredients are gone once, the effect is active, the pan is ready and the traveler has 618 coins and 1,241 XP. Cooking a known meal in the pan pays no extra XP or order fee. The jam adds 0.08 to mana recovery per tick until morning or a replacement meal.

[Supplies](../../src/game/items.c) checks the weapon in hand and the same outdoor, foot, movement and danger rules used by the stove. The [kitchen](../../src/game/cooking.c) knows how the player entered it. The pan opens only the book, uses carried goods and offers a meal for one. The ten dishes still use the ordinary cost, meal and cancellation rules. A stove takes priority, with room for experiments and orders. The home pantry stays at home. Check [all dishes](../../tests/cooking.c), [switching rolls](../../tests/hammer.c), [publication failures and retry](../../tests/failures.c) and [both linked endings](../../tests/again.c). A wooden spoon can travel to Another Dawn. Its owner keeps the actual cookware, oddities, supper and spare preparation.

## What stays at home

* **Twelve oddities.** [Locations and gifts](../guide/seasons.md#twelve-odd-things) and the compiled clues identify each. The boot takes a fifth off dodge cost. Summer adds ten to tea. Ear, sneeze and pebble add two to bow, two to staff and three to maul. Fish and acorn help mana and stamina, the biscuit helps at low health, the pocket extends Glow, the wave extends chill and the King’s list adds a coin to the fight receipt. The ticket pays up to three at dawn. If no coin fits, the stamp stays dry. Collect any part and the player has to travel before collecting again. Keep the separate payment and saturation checks. A combined recovery trial demonstrates the collective effect of the gifts. It cannot by itself establish the individual size of each bonus.
* **Three sets.** There are eight pieces apiece in the bells, socks and stones. [Under the rug](../../tests/trove.c) starts with an empty hall, brings home a boot and the first pieces and finds a visitor. The complete collection changes the front door, Rowan’s attire and the path. These are deliberately personal rewards. Displaying one leaves its owner’s bonuses intact.
* **Clothes.** [Sources, descriptions and carry rules](../../benchmarks/desktop/1.105-ledger.json.gz) are in `tables.outfits`. Keep Wayfarer as a fresh start. Feather Guard, Windmere Post, Glassbinder, Stormweave, Patchwork, Heron Mantle and Mosscloak support defense, travel, magic, archery, tea, parries and tracking respectively. The sash, ferry coat, apron, nightcoat, Marram’s coat, Lamplighter’s cape, Dawn coat, Star-finder and Storyteller reward particular experiences. Preserve their identities without requiring numerical upgrades. The trunk can carry these sixteen earned looks. The three made at the fair belong to the traveler who made them. Distinguish those from 25 companion accessories and the twelve little curios.
* **Magic and mastery.** The [two Watchfire courses](../guide/practice.md#what-comes-home) give 55 and 90 XP on the first corresponding wins. Later stars do not require another first payment. Check the Needle on a double line, spring after a guard, frame at the apple tree and Bell at the lift. Preserve the [Last Bell and Glow](magic.md#a-second-use-for-the-bell) in the Unlit Rooms, including the crystal’s spent interval. The [household reminders](../archive/releases/1.94.md#back-at-the-house) and optional return visits carry the achievement beyond the fight. Reuse the previous comparisons where the underlying mechanism is unchanged. VI.f owns the next household and spending tests. XI owns longer field combinations after changing kit and after linked replay. Unaided discovery remains open.

## Practice after 100

[Net XP, award sites, skill points and mark depth](../../benchmarks/desktop/1.105-gains.tsv.gz) come from the recorded controls. Build the traces, then from the configured build directory use `make -f Makefile -f tests/gains.mk build/gains` and `python3 -B tests/gains.py --jobs 3 NEW.tsv.gz`. Use a fresh output name. This is an instrumented native build. The extra hooks do not ship. An award row has the site, amount requested and actual grant. A net row gives the before and after values. Count either side once. A change of traveler is separate. [The reader](../../tests/gains.py) compares the inputs, marks, visits, speech and XP with the ordinary recordings.

176 streams including the joined opening, 7,062,726 ticks. The camera variation shares its trip and flags has no gains. 3,348 XP calls at 196 source locations, 3,276 positive. The paths overlap and are deliberately directed. Only Odyssey reached 100. The next highest ending XP was 3,728 in nightpost. A traveler on the treasure route got to level 25 with no Blades, Archery, Magic or Defense practice. Compare innkeys at level 18 with 100 Blades and 63 Defense.

| Odyssey tick | Minutes at 60 ticks/s | XP / level | Blades, Archery, Magic, Defense, Exploration, Crafting | New opportunity |
|---:|---:|---:|---|---|
| 25,835 | 7.18 | 564 / 12 | 5, 21, 29, 10, 100, 5 | First Growth step for bow, magic and travel |
| 185,309 | 51.47 | 1,718 / 35 | 11, 42, 89, 28, 100, 44 | Travel reaches its last step by specialist practice |
| 466,491 | 129.58 | 4,963 / 100 | 11, 42, 89, 28, 100, 69 | Magic reaches its last step |
| 609,753 | 169.38 | 9,852 / 198 | 11, 42, 89, 28, 100, 75 | Rank four Crafting, still missing both fish |
| 748,304 | 207.86 | 12,012 / 241 | 15, 42, 89, 34, 100, 75 | First Slipcut step |
| 748,533 | 207.93 | 12,012 / 241 | 39, 42, 89, 34, 100, 75 | Second Slipcut step without any XP change |
| 789,034 | 219.18 | 12,852 / 258 | 39, 42, 91, 34, 100, 75 | One point from the next Defense rank |

On this recording 376 of 409 XP calls gave a positive amount, at 140 sites. Median interval between positive calls was 886 ticks. The longest was 37,676, from 316,080 to 353,756. After reaching level 100 there were 253 more calls, 220 positive, worth 7,889 XP. Yet the next change in mark depth waited 281,813 ticks for sword practice. Exploration was already full at level 12 and 58 of its requests were capped. A direct level increase alone cannot tell the player which capability they are close to earning.

The soup is a useful counterexample. The fourth rank begins at 60. At level 100 there was already enough Crafting, but [bell soup](../../src/game/items.c) also requires meeting Pollard and landing both March species. This traveler met Pollard at tick 276,777. The two final Odyssey records both have the meeting bit and neither catch. A purchase or a higher level cannot supply that knowledge. Check the directions again in VI.f.

Keep the +16 ceiling at level nine and the six [existing skill paths](../guide/skills.md#growth). [Field notes](../../src/game/handbook.c) points a veteran toward the closest rank in an already practiced, unfinished skill. Ties follow skill order. It counts practice points, which can come several at once. The [furniture maker](../../src/game/room.c) now uses the regular training path on new work, so crossing a rank gives the same feedback as other crafts. Rearranging a room cannot train a skill.

Elapsed simulation minutes above describe one scripted order. They exclude time someone might spend thinking, reading or exploring on their own. Use the returning, peaceful, specialist and mixed journeys in XI to judge other orders. Look for long stretches with no useful new choice, especially if a favored skill has already filled up. Keep voluntary player observations separate.
