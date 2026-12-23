# What the refinement pass has found

[Order of work](ROADMAP.md#the-refinement-pass) · [Current build](HANDOFF.md) · [Measurements](VALIDATION.md)

A working list, kept short. **P0** loses a save or stops the game. **P1** blocks, cheats or badly misleads. **P2** is a real weakness in play. **P3** is polish. Fixed items keep one line until the pass is over, then go.

## Fixed

| | Found | Fix | Checked by |
|---|---|---|---|
| P1 | Village at 33 FPS, outdoor fights at 44 | Smaller vertex programs, nearest first, shared corners. [0.88](VALIDATION.md#088--the-clear-road) | Matched handheld runs, 442 picture pairs |

## Open

| | Where | What a player sees | Plan |
|---|---|---|---|
| P1 | Twelve work slips with stops in the inn, Bellwater, Emberfall, Hushwater, the coast or King's Rest | Standing at the marker does nothing, so the slip can only be dropped. `workStep` returns before it looks at the stop | Next release. Walk every stop of every slip through the real game step |
| P1 | The mended inn | Earns nothing unless the traveler also owns a caravan route. `loop.c` skips the call that runs both | Next release. Test the inn on its own through the real game step |
| P3 | A failed save during the farewell | The page closes and the rope will not open it again that session | Keep the page open and show the notice |
| P3 | A beaten Bellbough wolf | Runs off using Hearthvale's walls | Use the wolf's own area |
| P3 | Save words `inn` and `table` | One spare bit left in each | A new word before the next chapter |
| P1 | Anybody outside King's Rest | Nobody mentions the end of the story, not even Orrin or the guests who sat at the table | Lines for both endings, Orrin and the guests first |
| P1 | King's Rest, before the bell is rung at home | People speak of a whole year passing minutes after the choice | Hold those lines until the bell |
| P2 | Quill | Says forty-two letters were stamped. Forty-one were. The traveler carried the last one by hand | Correct three lines |
| P2 | Posy, Bettany, Quill, Marram, Boom | Some answers never change after the lid comes off or the raft sails | An after-answer for each |
| P2 | Number sign, telescope, letter rack | Still describe the world before the ending | An after-line for each |
| P2 | The farewell list | One dragon can be counted twice | Name it once |
| P2 | Eight late adventures | Somebody old was told to wait and is let go | New motives for the Undertow, the Colossus, the Big Copper and the bad winter |
| P2 | Vault, Citadel, Low Crypt, exchange | Six hints are hard for a seven-year-old | Plainer words, tried in play first |
| P2 | The Briar King | Looks like a large ordinary creature | A new model and a change when each cord breaks |
| P2 | Brock, Dot, Marn | Never notice a Warden Captain or a mended inn | A greeting each |
| P3 | River Warden | Called he, it and they | They |
| P3 | Village green | 36.8 FPS against a goal of 40 | [Known and accepted](VALIDATION.md#where-the-village-settles) unless scenery is thinned |
