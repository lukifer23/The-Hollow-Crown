# A road without a hitch

[Performance](../PERFORMANCE.md) · [Renderer](../architecture/presentation.md) · [Field procedure](../TEKKO.md)

**Next stop** is still Roost frame 236. [1.44b on the original](../archive/releases/1.44b.md#where-time-went) saw 116–117 ms. [Matched runs on the second handheld](../archive/releases/1.52.md#cold-and-prepared-arrivals) cut vertex packing by 4.92 ms, leaving 104.36 ms overall. Profile the 36.48 ms spent building props and test earlier preparation without displacing another district. Recheck cold and warm returns from Osier. Keep the gains on Millrace, ordered triangles and both remote slots.

**Before changing the loader** reproduce a cold arrival and separate it from play. In footlights, entering Bellbough from the shortened recording cost [138.47 ms on the original and 132.23 ms on the third](../archive/releases/1.42.md), then [145.03 on the third](../archive/releases/1.43.md#third-handheld). None spent that interval saving. Preserve both the route prefix and the seeded start. They may have different cache contents.

[1.43b on the original](../archive/releases/1.43b.md#where-the-time-goes) covers a cold first frame, immediate arrival, the three reading intervals and a canceled choice. Compare those again after each change to scenery. Preserve the source, trace, cache state, resolution and save stages. Add repeats before inferring a trend.

| Exercise | What to compare |
|---|---|
| Bellbough, Windmere and Blackroot | Cold and return. Use the same waybell inputs with immediate confirmation and 15, 30 or 60 frames to read. Change the choice during preparation. |
| Walking or riding, flight and the busy valley | Cross a boundary in both directions. Turn away. Check surface, companions, obstruction, audio and input on approach. Check the busiest view of Hearthvale on whatnow. |
| Osier, the lower town, a house full of guests and the nursery | Enter, leave and reenter. Change the story, equipment or temporary effect between visits. Check that doors, clues and people reflect the current save. |
| Two destinations, then three or more | Repeat until the remote slots have turned over. Compare eviction, discarded work, retained memory, return to title, changed destinations and shutdown during a partial upload. Try a pending or failed save. |

* Keep the executable, route, initial banks, width, audio, device and storage identified. Separate the three handhelds. Repeat at comparable temperatures. Record startup and cold misses separately from ordinary intervals. Inspect each new pause over 100 ms, repeatable changes over five percent, dropped commands and audio breaks.
* Follow choice through simulation, scenery generation, terrain, ordering and bounds, welding, painting, geometry upload, activation and swap. Count bytes, allocations, residency, evictions and unused predictions. Check the first frame that can accept an action and display the result. Scripted command-to-swap excludes physical input polling latency.
* Remove redundant work first. Keep the valley pinned and two remote slots. Budget a limited prediction, incremental generation and uploads. Cancel safely. Activate only complete scenery. Check memory before retaining anything else. Any worker needs a measured benefit, bounded ownership, deterministic cancellation and shutdown. Keep GLES on its owner.
* The Way Between follows the new equipment and spell tests. Compare immediate and prepared arrivals with the same game state, including sustained travel on an isolated handheld where available. Aim for ordinary play around 50–55 presentations per second and prepared travel near ordinary frame times. Keep loading time visible in the measurements. Preserve the simulation, visibility, save order, file sync, directory sync and honest failure reporting.
