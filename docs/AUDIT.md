# What the refinement pass has found

[Current issues](KNOWN_ISSUES.md) · [Order of work](archive/roadmaps/foundations.md#the-refinement-pass) · [Current build](HANDOFF.md) · [Measurements](VALIDATION.md)

This records the earlier refinement pass. Use the current issues list for retests and open investigations. **P0** loses a save or stops the game. **P1** blocks, cheats or badly misleads. **P2** is a real weakness in play. **P3** is polish. Fixed items keep one line until the pass is over, then go.

## Fixed

| | Found | Fix | Checked by |
|---|---|---|---|
| P1 | Village at 33 FPS, outdoor fights at 44 | Smaller vertex programs, nearest first, shared corners. [0.88](archive/validation/18-086.md#088--the-clear-road) | Matched handheld runs, 442 picture pairs |
| P1 | Twelve work slips with stops in later places could never be finished | Stops are looked at before the area. [0.89](archive/validation/19-089.md#089--honest-work) | Every stop of every slip through the real game step |
| P1 | The mended inn earned nothing without a trading company | The two now run apart. 0.89 | An inn alone for several days |
| P1 | Nobody outside King's Rest had heard the ending | News from eight friends, greetings from Brock, Dot and Marn. 0.89 | Each of them met after the bell |
| P1 | A year passed minutes after the choice | Those lines wait for the bell. 0.89 | Both times checked |
| P2 | Answers, a sign, the telescope and the letter rack stuck in the past | An answer can now change once. 0.89 | Conversation checks |
| P2 | Quill's letters, one dragon counted twice, the River Warden's pronoun, a flour sack from the wrong farm | Corrected. 0.89 | Story text checks |
| P2 | Four guardians with the same reason | New motives. 0.89 | Read through in place |
| P2 | Six puzzle hints too hard for a young reader | Plainer words. 0.89 | Fit and spelling. **No child has tried them yet** |
| P1 | Flashing on the new porch, the wheelbarrow and in other places nobody had reported | Surfaces no longer share a plane, depth has 24 bits and pools of light don't hide each other. [0.991](archive/validation/24-0992.md#0991--quick-ways-round) | `build/flicker` over the whole game, kept as a permanent test |
| P1 | Side adventures could be on the notice board and nowhere else | A Side page, a place on the map for each, and a check that covers them all. 0.991 | `tests/discover.c` |
| P2 | Bare rooms behind the six new doors | Furnished, with something more to do in each. 0.991 | Every room flooded for dead ends |
| P2 | A story nobody had begun could send its map star to the place before the right one | It stops when it would turn back. 0.992 | `check74` |
| P2 | A new room without its own sheet showed the brass vault's | Every room has one, and a test names any that hasn't. 0.992 | `tests/survey.py` |
| P3 | A failed save closed the farewell for good | The page stays open and tries again. 0.89 | Storage failure route |
| P3 | A Bellbough wolf ran by Hearthvale's walls | Uses its own area. 0.89 | Hunt route |
| P1 | Big opponents fell in seconds, or could be held still until finished | Each blow does less on Adventure and Legend, and they find their feet. [0.90](archive/validation/19-089.md#090--a-proper-fight) | Simulated fights at all three settings |
| P2 | Tapping guard caught nearly everything | A short pause after a miss, except in Story. 0.90 | Guard check |
| P2 | A full Sunstring draw never beat quick shots | 30 extra damage, up from 18. 0.90 | Archery check |
| P2 | The Briar King looked like a large ordinary creature | A new model that changes with each cord. 0.90 | Matched pictures |
| P1 | King's Rest and its palace had bare walls, flat doors and no ceilings | Built again with a shared kit of windows, doors, signs and stonework. [0.91](archive/validation/19-089.md#091--best-clothes) | Matched pictures and full-geometry comparison |
| P2 | Most bosses were a simple shape with a face | Ten drawn again. 0.91 | Pose limits and matched pictures |
| P1 | Emberfall, Hushwater, the Glass Coast, the March, the choir, the crypt, the inn and the woods past the red signs were plain | Drawn again. Owlhold was looked at and left alone. [0.92](archive/validation/19-089.md#092--somebody-lives-here) | Matched pictures and full-geometry comparison |
| P2 | Valley trees, Saltwake and eight small creatures were plain | New crowns, lived-in houses and more to look at. [0.93](archive/validation/19-089.md#093--leaves-and-little-things) | Matched pictures and full-geometry comparison |
| P1 | Twelve optional adventures were never on the notice board, and no map showed the whole world | Side notices, a world map and a needle that crosses every region. [0.94](archive/validation/20-094.md#094--a-proper-map) | All 702 trips between places, door by door |
| P1 | The board said **All stories found** while later chapters were still to come | It says more go up when a chapter ends. The next chapter is always first. 0.94 | Board check after five chapters |
| P1 | Work from the later places came up as rarely as one day in 16 | Two slips in three. 0.94 | Sixty days of slips |
| P1 | 23 groups of older checks were missing from the release scripts from 0.80 to 0.93 | One table and one count. All of them pass on 0.93 as well, after one out-of-date number was corrected. 0.94 | The program says how many there are |
| P1 | The maps of 26 later rooms and towns showed small pictures with no names, and nothing on them could be picked | Every map lists its ways out, people and things, and the needle goes to any of them. 0.95 | 324 names and 61 ways checked against real doors |
| P1 | No map showed where the story carries on | A gold star on the world map. 0.95 | 245 stars compared with the real walk |
| P1 | A traveler with a pretty thing who followed a place on the world map couldn't save | Two records were written in the wrong order. [0.95.1](archive/validation/20-094.md#0951--a-bow-and-a-needle) | Every place saved and read back, with one bow and with everything |
| P1 | No house in Brindlewick could be entered except the inn and the cottage | Six opened, each with something to do. [0.96](archive/validation/20-094.md#096--open-doors) | A walk through all six from a first morning |
| P2 | The cottage never changed on the outside, however well the traveler was doing | Seven things to build and twelve colors. [0.97](archive/validation/25-097.md#097--room-to-grow) | Every one bought and saved with the buttons |
| P2 | The garden waited for somebody who's nearly always away | A housemate who picks and plants it each sunrise. [0.98](archive/validation/24-0992.md#098--room-for-two) | Checked ripe, unripe and with a full pantry |
| P2 | About 1,440 coins to earn and 490 worth of things to buy | Sixteen pretty things, 1,125 coins in all. 0.94 | Purchase checks |

## Open

| | Where | What a player sees | Plan |
|---|---|---|---|
| P2 | Inn and wagon | By calculation the inn takes over three hours of walking to pay back, and the last wagon route about six | Measure per hour of play, then adjust |
| P3 | Garden | Sleeping ripens everything at once | Look at it with the farm |
| P3 | Bell maul | The half swing is rarely worth using | Look at it with the next fight pass |
| P3 | Save words `inn` and `table` | One spare bit left in each | A new word before the next chapter |
| P3 | Village green | 36.8 FPS against a goal of 40, measured in 0.88 | Drawn more lightly in [0.98](archive/validation/24-0992.md#what-the-village-costs-to-draw). The [walk around the cottage](archive/validation/24-0992.md#physical-099) runs at 42.8. Measure the green itself again |

## What the trades really are

Fishing, cooking, trading and the inn are whole: something to learn, something to make and somebody to sell to. Since [0.99](archive/validation/24-0992.md#099--muddy-knees), so are gardening, prospecting and tracking. Smithing, farming and mining are parts of stories with a few things to do afterwards. There is no alchemy. The guide should not promise more than that.
