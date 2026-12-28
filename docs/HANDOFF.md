# The Hollow Crown · working handoff

**Released** [1.63 · Before the Roads Wake](archive/releases/1.63.md). Long-Road-1.63.tar.gz. 83 stories, 150 journeys. [What was I doing?](guide/starting.md#lost-your-place) · [Reed and Andarna](gallery/compass.md) · [Open reports](KNOWN_ISSUES.md#open-travel-reports) still need identification.

**Next** [1.64 · The Road Has Company](roadmap/living-roads.md#the-wheel-that-went-ahead). Meet a stranded merchant from either direction, solve the problem on foot or in a signed yard, then follow the goods to a familiar shop.

**Next action** keep the wheel, gate crossing and receiving stall on [one clock](architecture/simulation.md#local-searches). Test early arrival, no companion, fast travel, absence, [pin ownership](architecture/navigation.md), payment failure and reload. Repeat the busy stretches with the delivery. Keep the route free of actors cached with scenery.

* **Build** with ./build.sh desktop. Use ./build.sh check-release for the full suite and archive. [All checks](VALIDATION.md#how-to-check-a-release) · [Toolchain](BUILD.md)
* **Risk** [Windmere’s submitted triangles and synchronous saves](PERFORMANCE.md). Check [capacity](architecture/capacity.md) and the actual serializer before assigning a tag. Format 29 with 8,192-byte banks. Three player slots and a settings pair. Preserve both banks.
* **Devices** [Second](archive/releases/1.62.md#handhelds) started 1.62 in the normal player folder. [Four isolated 1.63 runs](archive/releases/1.63.md#handhelds) passed. [Original and third](archive/releases/1.59.md#installed-on-the-original-and-third) last started 1.59. [Rollback pairs](TEKKO.md#what-each-unit-ran). Re-identify before use.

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
