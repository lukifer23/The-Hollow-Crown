# The weight of a blow

[Steel and Sorcery](../archive/releases/1.104.md) · [Pictures and motion](../gallery/steel.md) · [First attacks](../../benchmarks/desktop/1.104-reach.csv.gz) · [Rebuild the table](../../benchmarks/desktop/1.104-reach.py)

## Where a warning ends

In the [encounter list](../../src/game/encounters.c), follow the placement ID as well as the kind. Copper Bolt shares a kind with a hound. Two kite toys share one with a moth. Three instances of the Big Dim have one real attacker between them.

The [journey sample](../../benchmarks/desktop/1.104-ledger.json.gz) includes warnings at 102 of 152 placements across 48 of 61 kinds. The join uses the 176 entries in **pressure**. Visor is a separate camera recording. The last column lists journeys with a warning anywhere in the recording, including common openings. It repeats across difficulties and says nothing about who took a hit.

[First blow](../../tests/tells.h) sets a stationary traveler 1.45 units away on a clear ray. Run combat twice from the call, once exposed and once holding L1. No neighbors or companion. Clockwork uses its own ribbon rules. Record windup, requested sounds at call and release, immediate HP cost, total HP cost, first hurt or lost ribbon in ticks after release (−1 if none), number of ordinary missiles launched, guarded HP cost, net stamina cost and both ribbon results. A lid has its own path. The clock follows a late shot beyond the usual observation window.

| Difficulty | Calls | HP contacts | Ribbon contacts | Delayed contacts | Missiles |
| --- | ---: | ---: | ---: | ---: | ---: |
| Story | 149 | 142 | 4 | 52 | 21 |
| Adventure | 149 | 142 | 4 | 52 | 26 |
| Legend | 149 | 142 | 4 | 52 | 26 |

All three Old cords stay quiet. Captain Clack's lesson and the two false Dims took no health here. Holding early kept every ribbon and reduced all 426 HP losses. Chime's shot arrived **47 ticks after release** on Adventure. The last mark on the bar is a useful time to move, a poor general time to put the shield down.

## What to look for on return

These are editorial and mechanical decisions for the existing encounters. Opening pictures cover Adventure at call, middle, last warning, release and seven ticks later, plus the quiet cord. Later phases come from the scripts and relevant journeys. Names below cover all 61 kinds. The table above cannot tell us whether a first-time player will read a turn.

| Ground | Keep, correct or follow up |
| --- | --- |
| Hearthvale and Cradle Hall | Stone hound lands quickly. A Millstone imp can pass under a jump, whereas the Brass keeper reaches far and changes to a ring below its health threshold. Keep the hound as the early lesson in facing. Glasswing fires a single long shot. Watch the lane when another fighter closes. |
| High Watch | Clack teaches timing without HP damage. Copper Bolt runs, Peal and Chime send separate shots, the Grand Rook opens a fan. Keep the delayed kite against the much faster Bolt. [Parade](../../tests/parade.c) checks the contest as a whole. |
| Noon Cage | Vesper's long ray, the floor signs and locks belong together. Reflection and the shadow give two ways through. A trip to the white line must preserve opened locks. [The wheel](../guide/mountain.md) stays useful afterward. |
| Low Crypt | Step round a Drowned sentinel's shield, keep covering after the Lantern wisp calls, jump Undertow's wave. He brings two more lights. Show both spark lanes in Adventure and Legend and clear only his lights' remaining hostile shots on surrender. Leave the Tide clasp and the ordinary inhabitants available. |
| Thornwild and court | Hedgeback charges, Gloamcap burrows and rings, a Straw warden warns faster with company. Old Hedge adds a rush and a stamp. Rattlebriar gives little notice, Lampwick repeats its hiccup, Long Tom reaches high. The Briar King needs his fan, ring and vulnerable stagger after a cord breaks. Keep the Old cords as targets and the [throne](../guide/nightwardens.md) as a separate decision. |
| Cellar and Old Workings | Potling closes sooner than Skillet. The Big Copper's lid comes back, so keep the swept strip. Clinker charges and Huffer shoves. The Ashen Colossus alternates close work with rubble and can call two more Clinkers. Preserve room between stones and the quiet machine afterward. |
| Unlit and Looking Rooms | Dimling needs light, Snuffer can take it away, the Big Dim hides among copies. Preserve the [Last Bell](magic.md#a-second-use-for-the-bell) alternative. Bottler exposes itself after a slide. Glimmer can be struck directly. The Tall Mirror pauses to admire itself after the danger passes. Similar fans have different safe openings here. |
| Armory and Bad Winter | Wait for a Tin Guard to lift the tray. Mothlight now shows the flight line. The Empty Armor copies attack choices and accepts stillness. Snowling raises its snowball close up. Flurry throws across the room. Keep the four stoves and the snowdrops as the real payoff. |
| Snaffle Gully | Snaffler gloats after a quick swing. Slinger now shows the mud's flight. Grumblestone can meet a wall. Pull the peg on Ma Snaffle and leave space for the twins. Keep the washing as the opening against the apron. |
| Four nuisances | Old Harrow leads into a stamp. The Spout can be led to a drain or frozen. The Draught now shows the broad gust before the door trick. The Tangle-Harp repeats its rings while the traveler works the pegs. Keep [their errands](../guide/nightwardens.md) distinct. |
| High Tide and the Long Hallway | Splot crowds the kelp while the Plug hiccups. Paper dart stings where the Headwind pushes. The desk is shelter from the big shout. Preserve the soup solution and the route back to the sign. |
| Topsy and the cupboard | Candlewick and Bit of Fluff have closely matching short attacks. Keep these incidental. The Chandelier needs its candles put out, the Dust Bunny hides under rugs. Wax and fluff share a fan, the openings reward different observations. |
| Dark Bit | Psst shares that short attack. The Shush must be seen even when its body cannot. Hold the eyes open through the warning and keep the warm star-stone as the chance to strike. Preserve all five [peaceful answers](../guide/starless.md). |
| Tooth Gate | Wattle screens another fighter. Sower's lane makes stone cover worth seeking. Hook flanks. A lone opening strips away the barley feint and transfer of the whistle. Keep [the group test](../../tests/watchchecks.c) alongside it. |
| Slate Cut and Hares' Turn | Gate ram commits at the stamp. Break the Toll bell or lead the ram into stone. Swift and Sure trade the lead. A light can hold one while the other is exposed. Keep the change of places and the missed spring in the return checks. |

### Limits and follow-up

The close exercise supplies first contacts for the Spout, Wattle and the ten kinds from High Tide through the Dark Bit that have no recorded warning in the journey sample. Others in those families' regions can be reached by peaceful paths. The table also identifies missed placements of familiar kinds. Retain those distinctions.

[Group and boundary tests](../../tests/feel.c) check turns, controller interruption, recovery and refuge shots. The ordinary chase loses interest past its leash or out of sight. A committed ram and a linked pair use separate controllers. Use the [live warnings](../gallery/under-the-arch.md#mind-your-back) and the [shared shot plan](../../src/game/warning.h) together when checking the camera. A lane predicts a launch direction and maximum reach. Cover can stop a spark earlier.

Carry off-camera turns in crowded rooms, first use without sound, optional fights past the lines and repeated approaches with a companion into VIII.e and XI.a. The same few opening rhythms on incidental foes deserve another look if long journeys show fatigue. Preserve the different openings against their guardians. Speaker balance and the moment somebody actually recognizes a cue remain open.
