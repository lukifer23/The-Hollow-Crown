# First Light 0.9

Use README for commands, ARCHITECTURE for save ownership, VALIDATION for measured results and TEKKO for supervised standalone runs. Development is Linux first. No runtime dependence on the sibling games. No SDKs, device files or private logs in commits.

The 0.1 interactive preview is installed at /home/player/hollow-crown-preview on the development unit. The earlier preview is in hollow-crown-preview.previous. No shared menu changes. Recheck device identity and supervisor state before doing anything, especially if a player could be using it. Never automate input into a real profile. The test runner uses a temporary journal and the packaging script embeds its generated command trace alongside the executable.

Main has a tabbed journal, optional hints, eight trackable quests, skill training, local discovery maps, migration from versions 1 to 6 and a controller test page. The camera now supports both shoulder and first-person views. Character art uses a posed rig, and the road surface comes from the world survey. The village includes a fishery, a kitchen, a trading post, a forge and a cottage with a working loom, pantry and bed. The Hush Below has four rooms, two interlocking seals, independent shortcuts, maps and hidden records. Friends have a care page and nicknames. A hatching sequence leads to travel or bell healing. Two roads lead to Windmere and Bellwater. Ama in Windmere introduces Rowan, a rideable sunhart and a replayable mail run. Ivi's field guide rewards four sketches. Orla at Bellwater and Nim in the Counting House open the way to the empty crown. Both puzzles and the ferry route are playable without combat. See README for inputs.

Next work in priority order

1. Have a player try the right stick, A confirmation, triggers, camera near walls, first quest directions and save/continue on the actual panel. Check analog centering and label comfort. Review a longer thermal run. Keep the launcher separate until that passes.
2. Extend the field guide beyond its four Hearthvale species. Trees near the camera can pop. Enemies use local grid searches around obstacles. Several activities are single interactions. Audio is synthesized and has not had a listening pass.
3. Follow Nim's clue to the White Spine. Link the first of five lights to the mystery of the bell. Check landscape upload latency on the device. Maintain the v1 through v6 migration tests when introducing new fields. Follow desktop fault injection with real suspend and recovery testing on expendable storage.
4. Expand relationships and their effect on town life, then extract per-player state for authoritative co-op. No game transport is implemented yet. Do not assume a direct connection between two USB peripherals.
