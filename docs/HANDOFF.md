# The Hollow Crown · working handoff

**Active.** The owner restarted development on 30 December 2026 and handed it to Claude Code with standing authority to build, commit and push each release in turn. [How to work here](../CLAUDE.md).

**Released** [1.118 · A Life Remembered](archive/releases/1.118.md). Long-Road-1.118.tar.gz. 93 stories, 76 jobs.

**Next** [1.119 · Everything Together](ROADMAP.md#the-final-forging), XI.e.

**Finish line** [The Final Forging II](roadmap/kingdom.md) finishes the existing game. [The Master’s Touch](roadmap/kingdom.md#what-moved) adds ten passes, 1.110 to 1.119, before the physical trials. Every earlier obligation keeps its ID. Reserve 2.0 for an accepted standalone release. [Other expansions](archive/deferred-expansions/README.md) are deferred indefinitely. Maintenance only after release.

**Across the remaining passes** [Revised order](ROADMAP.md#the-final-forging) · [Open obligations and owners](roadmap/forging.md#mastery-meaning-prosperity-and-durability). Carry forward the five Compass passes, both votes, the new pay directions and the matched save comparisons.

* **From 1.118** III.f closed. The new pages are a table in `lifePage` in [recap.c](../src/game/recap.c), after the first five. A page needs a fact in the save, an existing print and under 145 characters. Nothing new is saved.
* **From 1.117** V.m closed. The Captain’s second bout is [rival.c](../src/game/rival.c) and one save field, `rival`. `build/adventure DIR styles` prints 810 veteran fights on five grounds. `iceHolds` keeps an early Glasswalker roll waiting, and nobody else’s.
* **From 1.116** V.l closed. The trail is three bits in `arms`, and [longwatch.c](../src/game/longwatch.c) holds all of it. A third sword isn’t in `ARMS`, so ask `hasPair` and `longReady`, never `ownsArm` alone. A coat that isn’t in the trunk list breaks Another Dawn if you’re wearing it.
* **From 1.115** II.d closed. A commission is a row in `commissions` in [jobs.c](../src/game/jobs.c), with a way of working, a rank and up to three versions chosen by finished turns. Nothing new is saved. Adding a job moves the first unknown number in `tests/migration.py`, now 77.
* **From 1.114** VII.c closed. [stories.tsv](../tools/stories.tsv) has two more columns, whether the voice changed and what we heard. `build/adventure DIR voices` prints what everybody says after both votes, using the save in DIR if there is one. A name is already on the page, so a new person needn’t say it.
* **From 1.113** IX.e closed. The 21 places are a table in [milestones.c](../src/game/milestones.c), and nothing about them is saved. `build/adventure DIR roadside` prints how empty each road is and how often leaving it pays. New sites in the open need a line in `reachByGuide`.
* **From 1.112** V.k closed. [leftbehind.c](../src/render/leftbehind.c) holds what stands by the walls below ground, and [underways.tsv](../tools/underways.tsv) says who left it. The two are checked against each other. A room longer than 32 m needs its own `hazeOver`, or check-lens fails. `box3` takes the bottom and the full height.
* **From 1.111** IV.e closed. [porch.c](../src/render/porch.c) holds what’s by each door. A new room with `doorway2` needs a row there, or its wall stays bare. Stock that changes with the hour is drawn in a room’s scene, not its shell.

* **From 1.110** I.f closed. [Every place has a disposition](../tools/rooms.tsv). Indoors the camera steps aside when a wall is behind it. After moving scenery run `make build/lens` and `python3 tools/lens.py build/lens SEED 60`, and read both counts. [Why both](archive/releases/1.110.md#how-often-you-lose-sight-of-yourself).

* **From 1.109** VIII.e closed for first words, returning, who asked and quiet spells. [welcome.c](../src/game/welcome.c) holds the lines. A quiet spell is measured by experience, coins and place. The half-minute autosave isn’t progress. Unaided people remain under VIII.d and XI.d.

* **From 1.108** X.b closed. Autosaves are written on a second thread. [Read the rules](architecture/storage.md#while-the-ink-dries) before adding a function that opens the save folder. A rule that compiles C straight into a program has to name its headers, and [stale.py](../tests/stale.py) checks.

* **From 1.107** X.e closed for drawing, pacing, memory and sound cost. The game now starts at 640 wide. [What to watch when changing a shader](architecture/presentation.md#the-short-way-to-the-screen). The wagon’s remaining late frames go to XI.c.

* **From 1.106** VI.f closed for payments, deliveries, the pond and the grips. The compared livelihoods and whole production chains in VI.c and VI.d are still open and belong to XI. The [paused draft](https://github.com/lukifer23/The-Hollow-Crown/commit/85c1a0a94153164e238298727c097833081d04ff) is included. Keep its branch, private evidence and rollback pairs.

* **Carry forward** [Two watches and the last slip](KNOWN_ISSUES.md#returning-to-familiar-work) · [Current comparison](archive/releases/1.107.md#before-and-after) · [Engineering follow-up](roadmap/forging.md#mastery-meaning-prosperity-and-durability)
* **Build** with ./build.sh desktop. Use ./build.sh check-release for the full suite and archive. [All checks](VALIDATION.md#how-to-check-a-release) · [Toolchain](BUILD.md)
* **Risk** [Windmere’s submitted triangles](PERFORMANCE.md) and the writer’s thread. Check [capacity](architecture/capacity.md) and the actual serializer before assigning a tag. Format 29 with 8,192-byte banks. Three player slots and a settings pair. Preserve both banks.
* **Devices** Last verified launches. Original [1.109](archive/releases/1.109.md#installed-on-the-original) · Second [1.109](archive/releases/1.109.md#installed-on-the-second) · Third [1.101](archive/releases/1.101.md#installed-on-the-third). [Isolated tests and matched rollback pairs](TEKKO.md). Recheck identity, play status and both banks first.

[Compass through all five passes](roadmap/whole-road.md#the-travelers-compass) · [Who owns a direction](architecture/navigation.md) · [Five visual comparisons](gallery/quiet.md) · [After the Ashen review](roadmap/living-roads.md) · [Code map](ARCHITECTURE.md) · [Defects](KNOWN_ISSUES.md) · [Story](NARRATIVE.md) · [Players](PLAYTESTING.md) · [Earlier handoffs](archive/handoffs/README.md)

## Earlier section links

Old bookmarks land beside the file that holds that section. [Full index](archive/handoffs/README.md)

* <a name="the-hollow-crown--133--the-grumbling-peak"></a><a name="current-build"></a><a name="previous-build--132"></a><a name="previous-build--131"></a><a name="previous-build--130"></a><a name="previous-build--129"></a><a name="previous-build--128"></a><a name="previous-build--127"></a><a name="previous-build--126"></a><a name="previous-build--125"></a><a name="previous-build--124"></a><a name="previous-build--123"></a><a name="previous-build--122"></a><a name="previous-build--121"></a><a name="previous-build--120"></a>[1.33 through 1.20](archive/handoffs/01-133.md)
* <a name="previous-build--119"></a><a name="previous-build--118"></a><a name="previous-build--117"></a><a name="previous-build--116"></a><a name="previous-build--115"></a><a name="previous-build--114"></a><a name="previous-build--113"></a><a name="previous-build--112"></a><a name="previous-build--111"></a><a name="previous-build--110"></a><a name="previous-build--109"></a><a name="previous-build--108"></a><a name="previous-build--107"></a>[1.19 through 1.07](archive/handoffs/02-119.md)
* <a name="previous-build--106"></a><a name="previous-build--105"></a><a name="previous-build--104"></a><a name="previous-build--103"></a><a name="previous-build--102"></a><a name="previous-build--101"></a><a name="before-that--09999"></a><a name="before-that--0999"></a><a name="before-that--09987"></a><a name="before-that--09985"></a><a name="before-that--0998"></a><a name="before-that--09975"></a><a name="before-that--0997"></a><a name="previous-build--0996"></a>[1.06 through 0.996](archive/handoffs/03-106.md)
* <a name="previous-build--0995"></a><a name="previous-build--0994"></a><a name="previous-build--0993"></a><a name="previous-build--0992"></a><a name="previous-build--0991"></a><a name="previous-build--099"></a><a name="previous-build--098"></a><a name="previous-build--097"></a><a name="previous-build--096"></a><a name="previous-build--0951"></a><a name="previous-build--094"></a><a name="earlier-build--093"></a><a name="earlier-build--092"></a><a name="earlier-build--091"></a><a name="earlier-build--090"></a><a name="earlier-build--089"></a><a name="earlier-build--088"></a>[0.995 through 0.88](archive/handoffs/04-0995.md)
* <a name="earlier-build--087"></a><a name="earlier-build--086"></a><a name="earlier-build--085"></a><a name="earlier-build--084"></a><a name="earlier-build--083"></a><a name="earlier-build--082"></a><a name="earlier-build--081"></a><a name="earlier-build--080"></a><a name="earlier-build--079"></a><a name="earlier-build--078"></a><a name="earlier-build--077"></a>[0.87 through 0.77](archive/handoffs/05-087.md)
* <a name="earlier-build--076"></a><a name="earlier-build--075"></a><a name="earlier-build--074"></a><a name="earlier-build--073"></a>[0.76 through 0.73](archive/handoffs/06-076.md)
* <a name="earlier-checkpoints"></a>[Earlier checkpoints](archive/handoffs/07-earlier-checkpoints.md)
* <a name="next"></a>[Next](archive/handoffs/08-next.md)
