# First Light 0.2

Use README for commands, ARCHITECTURE for save ownership, VALIDATION for measured results and TEKKO for supervised standalone runs. Development is Linux first. No runtime dependence on the sibling games. No SDKs, device files or private logs in commits.

The 0.1 interactive preview is installed at /home/player/hollow-crown-preview on the development unit. The earlier preview is in hollow-crown-preview.previous. No shared menu changes. Recheck device identity and supervisor state before doing anything, especially if a player could be using it. Never automate input into a real profile. The test runner uses a temporary journal and the packaging script embeds its generated command trace alongside the executable.

Main has a tabbed journal, optional hints, two trackable quests, skill training, a discovery map, v1 migration and a controller test page. See README for inputs.

Next work in priority order

1. Have a player try the right stick, A confirmation, triggers, camera near walls, first quest directions and save/continue on the actual panel. Check analog centering and label comfort. Review a longer thermal run. Keep the launcher separate until that passes.
2. Improve contact shadows, intersections with furniture and NPCs, camera near obstacles, movement animation and weapon impact timing. Current terrain mesh approximates the height function. Trees near the camera can pop. Enemies use visibility and home steering, not pathfinding. Several activities are single interactions. Audio is synthesized and has not had a listening pass.
3. Expand the vault beyond one chamber and the valley beyond its current ring. Add height and terrain cell streaming only with measured need. Maintain the v1 migration tests when introducing new fields. Follow desktop fault injection with real suspend and recovery testing on expendable storage.
4. Expand relationships and their effect on town life, then extract per-player state for authoritative co-op. No game transport is implemented yet. Do not assume a direct connection between two USB peripherals.
