# How a traveler grows

[Code map](../ARCHITECTURE.md) · [Capacity](capacity.md) · [Workshop and schools](../roadmap/equipment.md) · [Player’s guide](../guide/skills.md)

## The traveler today

* **Experience.** Stories, victories, discoveries, lessons and some repeat activities call [gainExperience](../../src/game/progress.c). XP belongs to the traveler. There is no spending, class choice or level gate on the ordinary roads. Level is one plus whole groups of 50 XP. [Base damage](../../src/game/story.c) gains two per group through 400 XP. It gets nothing further from level. [One helper](../../src/game/level.h) owns levels and the damage ceiling. At 99,950–99,999 XP the last level is 2,000. Pause → Field notes → [How you grow](../../src/game/handbook.c) reads live training and remaining XP capacity. Check its text for each weapon, rank boundary and the last partial group.
* **Capacity.** Through 1.42 the next award at 9,999 was lost, although other rewards still applied. Since [1.43](../archive/releases/1.43.md#experience) the same signed field accepts 0–99,999. The [writer](../../src/platform/save.c) uses the original low word and, when needed, a positive surplus. Never add rewards before checking room. Call the saturating helper once for each. At the ceiling keep the outcome, report what fit and preserve existing XP. Check the shelf, journal, pack, backup and reward notice together. Plan another review at 75,000 on a connected journey or sooner if repeat yields suggest it.
* **Practice.** Blades, Archery, Magic, Defense, Exploration and Crafting earn ranks at 5, 15, 35, 60 and 100. Each rank can add two to its weapon, reduce guard or sprint cost, or improve tea. Crafting covers the maul. [Techniques](../../src/game/techniques.c), [charged arrows](../../src/game/combat.c) and [Starweave](../../src/game/starweave.c) also read discipline ranks. Equipment, posture, spacing, treasure and some outfits matter.
* **Preparation.** Rank one opens a [Sunmark](../../src/game/sunmarks.c). Wear two and change either for free. Slipcut, Amber Eye, Hearthfire, Bell Ward, Updraft and Pocket Stove support different outings. [Talla’s fitting](../../src/game/yard.c) changes timing. [Bobbin’s finders](../../src/game/braid.c) can lead a gatherer to materials. Another Dawn starts a [separate traveler](../../src/game/again.c) with selected keepsakes and familiar clothes.
* **Money.** Gold has its own 9,999 limit. The six-coin grip, seven-coin wire and eight-coin bow order fit that purse. Wire and glass have free sources. At eleven coins a glass, buying both pieces and having Talla fit the bow and Firefly costs 30 coins in all. [Sales and finds](../../src/game/earnings.h) require room for the full payment and any goods before consumption. A story gift may fill the purse without blocking a friendship. Use giveCoins for those. The dialogue receipt shows actual gains and short payments and lives only on that panel. Compare balances with `CROWN_BALANCE=1` on the existing save matrix. It reads the real ledger at ordinary saves, before synthetic boundary cases. Keep ordinary roads accessible. Follow retained earnings, foregone rewards at a full purse and time to afford a useful improvement across peaceful, action, business, direct and completionist routes before changing the limit.

## The clock

[main.c](../../src/platform/main.c) delivers monotonic elapsed time only to live control. Skip title, creation, Pause, background, transition intervals and gaps of one second or longer. [visitFrame](../../src/game/travels.c) carries the fraction between frames. Time is independent of simulation steps, in-world days and the system date. Dialogue, the journal and puzzles count. **In play** estimates activity using a 90-second input grace while walking and five minutes on other pages. No action history is saved.

The two [totals](storage.md#time-in-a-slot) saturate independently of the session clock. Resume starts a visit, defeat continues it, slot changes and Another Dawn start afresh. Replays and stills never advance these counters. Keep LEDGER_SECONDS for the separate old estimate and compatibility. [Which numbers answer which questions](../duration.md).

## Growth on a mark

[One calculation](../../src/game/sunmarks.c) reads the traveler's current level and practice. The [three steps](../guide/skills.md#growth) need 550, 1,700 and 4,950 XP plus 15, 35 and 60 practice respectively. A specialist with 100 practice can take the last two at 1,700 XP. The opportunity follows the skill. Taking a mark off removes its use, putting it back restores it. A linked traveler starts from their own values. No new save fields, claim flags or XP damage. The reminder favors a worn mark, yields to a rank notice and never interrupts play.

The [effect helpers](../../src/game/progress.h) also feed [the page](../../src/render/sunmarks.c). A shot keeps its range from release. A perfect guard fixes the ward's expiry. A landing records what the dodge cost. A missed cut or a free roll yields no stamina. [Boundaries and changes of kit](../../tests/sunmarks.c) · [Follow-through](../../tests/fieldcraft.c).

The stove keeps earlier alternatives. Bell soup still needs Pollard and both actual catches. Look up the current recipe again before paying. A stale selection, missing materials, a full stack or a failed write must preserve supplies and practice. [Failure coverage](../../tests/failures.c) includes a failed directory sync and retry. [Returning home](../../tests/odyssey.c) follows a veteran from the Snug to the cottage, opens Supplies, brews a second cordial and checks the result on reload.

## Commitments after the Art Pass

Experience stops adding direct damage at level nine. [Growth on a mark](#growth-on-a-mark) carries practice further. Measure the value of the changes in connected fights and peaceful journeys.

1. **Time in Avarra.** [Shipped](../archive/releases/1.43b.md). Retest 0, 49–50, 399–400, 9,590–10,001, 65,535–65,536 and the upper boundary. Compare an award and its flag across a failed write, retry and reload.
2. **Three Schools.** [Lessons, techniques and bindings](magic.md) use earlier proof of Frost and Glow. The three demonstrations earn six reversible choices in pairs. Look for the new willow bank, the apple tree and a light held in the ice.
3. **The Second Hammer.** [The spare roll](workshop.md#what-fits-in-the-roll) recognizes one trial mark, the first open catch at the mill, a repair or 2,500 XP. Armed travelers can compare their preparations at the bench or from Sunmarks. Require a quiet moment and deliberate confirmation. Remember the choices without duplicating a weapon, teaching a technique or supplying materials.
4. **Expeditions.** Use experience and a relevant accomplishment for optional advanced lessons and recognition. Compare the same threat with ordinary gear and with each [specialization](../roadmap/ashen-kingdom.md#mastery), including a mixed build and a companion. Record distinct actions, timing, costs, retraining and the quiet solution. Never scale a familiar threat to erase progress.

At every extension check an older traveler, a new arrival and an out-of-order completion. Derive credit only from unambiguous saved evidence. A completed quest earns its reward once. Keep unknown newer records protected, both banks on rollback and the original traveler intact on linked replay.

## The portrait

[Pause → L2](../guide/hammer.md#the-travelers-portrait) opens a [temporary view](../../src/game/portrait.c). Its tab, turn, row, close view, spare, alternate and confirmation flags belong to Game. [The frame](../../src/render/sitting.c) and [the five pages](../../src/render/lookingglass.c) use the same traveler. Only walking companions take a seat. The little dragon folds its wings for this pose.

The usual case reads the live Save. For a change, portraitKit borrows a stack copy and applies the workshop roll or a single arm to that copy. Combat and the card share damage, reach and timing rules. An equip request rechecks gearTrouble and the proposed kit on both presses. Only the second **A** calls the [pack switch](../../src/game/trove.c) and asks for a save. **X** uses the existing roll editor. **B** backs out of confirmation, detail or spare before returning to Pause. No portrait record lives on disk.

[Two travelers at the gate](../../tests/sitwalk.c) exercise the real switch and its limits. Check [font bounds](../../tests/seatproof.c), walking friends, an old roll and the whole [late traveler](../../tests/odyssey.c) after changing an outfit, a skill or a rule.

## What changed at rank three

The [1.85 Ledger](../../benchmarks/desktop/1.85-ledger.json.gz) records 28,957 snapshots on 170 input routes including 4,052 checked loads. The separate Visor camera track has its own picture checks. In `growth` each row gives the last input number, area, Continue flag, XP, level, bonus from level, weapon ID, bonus from rank, other gear, base hit, ready styles as bits, then practice in Blades, Archery, Magic, Defense, Exploration and Crafting. [Recalculate](../../tools/ledger.py) levels, caps, rank requirements and hits against compiled weapon values. [Drive actual blows](../../tests/fieldcraft.c) separately.

Read the last recorded sample per route. Each starts at zero XP. Compare the routes separately. Portrait and Another Dawn can change travelers. A command count includes reading, movement, travel and deliberate waits in an automated run. It cannot tell us how long a player will spend here.

| Route | Input | XP | Level | From XP | Blades | Archery | Magic | Defense | Exploration | Crafting |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| market | 1,596 | 20 | 1 | +0 | 0 | 0 | 0 | 0 | 28 | 5 |
| merchant | 30,012 | 87 | 2 | +2 | 0 | 0 | 0 | 0 | 76 | 5 |
| gonefishing | 10,860 | 190 | 4 | +6 | 0 | 0 | 26 | 5 | 70 | 0 |
| homestead | 21,472 | 339 | 7 | +12 | 0 | 0 | 22 | 5 | 91 | 8 |
| fardoors | 107,358 | 806 | 17 | +16 | 0 | 0 | 0 | 0 | 100 | 0 |
| hunt | 2,832 | 129 | 3 | +4 | 8 | 24 | 0 | 11 | 30 | 0 |
| foundry | 4,942 | 128 | 3 | +4 | 2 | 0 | 0 | 40 | 45 | 17 |
| briar | 44,744 | 238 | 5 | +8 | 100 | 0 | 10 | 38 | 80 | 0 |
| odyssey | 784,084 | 12,852 | 258 | +16 | 39 | 42 | 89 | 34 | 100 | 75 |

The visits to the three far towns reach the level bonus ceiling by input 78,729 without a single point in Blades. On Briar the traveler reaches full Blades well before level 9. Odyssey first shows the full +16 at input 22,249 with 420 XP, no blade practice and full Exploration. That sword’s 35 becomes 41 by the end through practice. More XP alone cannot make it hit harder. Keep the cap. Show where the points came from, what to practice and what the kit lets you do.

Only Foundry and Odyssey show a matching mark and kit at rank three at a recorded checkpoint. Even the last Odyssey save has 34 Defense, one point short of the new brace. Preserve the ordinary timed guard. The fully prepared comparisons include controlled setups. The records cannot tell us how often people will try these styles unaided.

## The watch walk

[Paper boats](../../src/game/lessons.c) check permanent practice first. Rank three qualifies, as does rank two at level nine or above. A clean bout, both ends over the last bridge, a hammer repair or all three magical hands also qualify in the corresponding discipline. Each traveler can instead solve a pair of short examples for the same use. A teacher’s first answer and familiar answer depend on what the traveler has learned. Selecting a skill or a title never spends practice. Every skill fits in either of two places on the cart. Empty is legal.

[The quiet crossing](../../src/game/shelter.c) saves a short undo stack within the attempt. Each entry restores the wheel track, spills and boat use before that move. [The oar](../../src/game/oar.c) uses distinct windows for catching a heavy blow, waiting out the false dip, crossing the rug and answering a sweep. Grip, clothes, guard window and the chosen pair change available moves. A spill or retreat costs no health or inventory. Restart at the same stop with fresh boats.

[One paid path](../../src/game/convoy.c) is the union of shelter and guard stamps. The first crossing of each stretch pays up to 30 XP. A second route or a cleaner run can improve the board but cannot replace the first finish, pay again or complete the story. The actual bowl goes out at the stove. Setting it out restores the traveler and pays up to 80 XP once. The regular [save path](storage.md) owns the stamps, cup and optional distinction. [Exercise](../../tests/driverchecks.c) old recognition, ordinary equipment, every skill, changed grips, all stops and both orders.

## Crates and commissions

[What the Bees Ordered](../guide/orders.md) shares one [chapter selector](../../src/game/addresses.c) between the story, hints and road. The reader can come in through either crate or Talla’s note. Copying a label doesn’t take over a manual pin. X follows the story. Once the press is set, favor an unfinished stop in the current village, then the original choice of address. Both fittings finish the story. Only new work pays XP.

[The order book](../../src/game/orders.c) reads the same [receipts](storage.md#the-address-press) at the crates and on Money. The Money view can point the traveler at an undiscovered shop in a known town or back to the press. It cannot sign. Recheck the leg, goods, purse, capacity and quoted price when signing. Commit the stock, coins and matching receipt together. Spending the payment elsewhere leaves the return on offer. Ownership and a working carrier each save one coin. A harvest or kiln shift must still be available. No timer replenishes either leg. [Tests](../../tests/parcelchecks.c) include a price change while the quote is open.
