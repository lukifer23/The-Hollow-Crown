# Talla’s bench and the west yard

[Guide](../guide/hammer.md) · [Progression](progression.md) · [Magic](magic.md) · [Validation](../archive/releases/1.44a.md)

## Cooking from the cupboard

[The pot](../../src/game/cooking.c) holds at most three picks. One bit per pick remembers whether it came from the shelf. A manual undo and an unsuccessful refill must leave the source counts exact. Only the owned big room offers that shelf. A cookbook refill spends the pack first in a preview. Eating, sending or keeping rechecks the whole transaction before applying it. Learning a dish survives a change of mind. Nothing about a half-filled pot needs a new save field.

## The invitation

[The notice](../../src/game/later.c) uses yardOpen. Owning the knitted owl is enough to copy a lead. An unarmed traveler gets a step to Talla for the free kit, even with the cottage deed. [The tread](../../src/game/hammer.c) and the repair still require hammerOpen, which checks the owl and the kit. Keep a copied invitation separate from a visit, first repair, return and later conversation.

## Changing the bow

[items.c](../../src/game/items.c) opens the bench from the forge. [hammer.c](../../src/game/hammer.c) owns navigation, sample shots, the repair and its reward. [limbs.c](../../src/game/limbs.c) checks price, ownership, location, page and choice again on confirmation. Pay and fit on a copy of the traveler. Publish a valid copy together with one save request. Do the same for the glass socket. Keep paid and selected bits separate. No refunds or resale of the fittings.

| Base bow | Pull after 16 ticks nocking | Extra reach over 16 |
|---|---:|---:|
| Ash | 21 | 8 |
| Willow | 14 | 4 |
| Horn | 30 | 13 |

Keep the existing 21 pose intervals. [bow.c](../../src/game/bow.c) maps pull ticks onto them. An early release flies with the power actually shown. The old [brass birds](../../src/game/signals.c) still accept manual and assisted blue shots from the entire disk. Only the last few steps to a bird on the actual release line can exceed Willow’s usual reach. It cannot bypass cover. Keep the four cellar weapons and ordinary upgrades independently owned. Hopscotch suppresses the regular bow’s fittings until the traveler switches back.

[combat.c](../../src/game/combat.c) snapshots Firefly on a full ordinary shot. First contact spends that arrow’s opportunity. Check the shared recovery again on impact. From five steps away, leave a 210-tick area of light, start 360 ticks of recovery and interrupt susceptible nearby attackers through clear air. Exclude leaders, the instructor, reflected shots and later pierces. The light can reach the unlit creatures in [deep.c](../../src/game/deep.c). It grants no permanent lesson. A miss costs no glass.

## What fits in the roll

One traveler owns all equipment. [roll.c](../../src/game/roll.c) packs one alternate selection. An armed traveler qualifies at 2,500 XP, one trial mark, the first open catch at the mill or a repair on either route. Count earlier durable evidence. Check again when trading places. Require a quiet moment on foot with no pending projectile.

| Bits of spare | Selection |
|---|---|
| 0–2 | Weapon in hand, by stable code |
| 3–6 | Four cellar switches |
| 7–12 | Two Sunmarks, three bits apiece |
| 13–16 | Grip and bow limbs, two bits apiece |
| 17 | Firefly on or off |
| 18–22 | Three hand choices and the guard setting |

Decode into a copy. Cross-check arm ownership, marks, grip, limbs, socket and learned techniques. Remember the former settings in the spare. Swapping twice must restore both words without duplicating a material, lesson or payment. Zero means empty. Never copy ranks, prices, XP, story outcomes, cooldowns or a second inventory into a roll.

Format 29 adds optional 0x200088 (paid work, current bow, repair, reactions) and 0x200089 (spare) after the clocks. Both default to zero. Keep 0x20008a free for the unknown-field probe. [Migration](../../tests/migration.py) starts from a synthetic 1.44 bank. [Failures](../../tests/failures.c) breaks each of six changes at seven write stages.

## At the rail

[The floor](../../src/game/tread.c) and [its drawing](../../src/render/treadmill.c) share lane positions, tread height, head motion and the Firefly release window. Track the arrow for eleven ticks. Never move an arrow to the next pin. The hardest double blow starts with an empty arm. A guard can block it but cannot drive an absent pin. Keep short-lived movement, gear angles, bells and pauses out of the save. The traveler remains at the rail. The first success earns the spring, returning it pays once. Both approaches and the clean-round mark survive separately.

The [controller interruption path](../../src/game/loop.c) uses the same pause states as Start. [visitFrame](../../src/game/travels.c) excludes those intervals. Live action pages bypass the UI delay in [main.c](../../src/platform/main.c). Test two consecutive interruptions, including a drawn shot and an unconfirmed order. Replays bypass live timing.

[Hammer checks](../../tests/hammer.c) cover all 64 gear positions, Sasha, mistakes, the two closing shots one tick apart, seven preparations and three settings. [Archery checks](../../tests/archery.c) release at every pull tick and repeat each of 288 signal shots. The Hammer recording takes the fight. Odyssey takes the untimed walk.
