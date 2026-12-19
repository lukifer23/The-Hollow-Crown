# The Hollow Crown

**First Light** is an original offline 3D adventure for Tekko One, developed on Linux with the C11 Dawnforge engine.

For three hundred years nobody in Avarra saw the sun. At dawn the bell of Brindlewick rang. Its clapper lies buried in the churchyard.

![Brindlewick title screen](docs/shots/000.png)

[Watch the 52-second desktop replay](docs/shots/journey.mp4) · [Actual Tekko framebuffer](docs/shots/tekko-bridge.png) · [Standalone installation](docs/TEKKO.md)

**Preview 0.1** covers a compact valley around Brindlewick. Investigate the glass tracks, cross the river, enter a buried chamber, fight a guardian and decide where a hatchling belongs. Or leave your sword behind, find a rabbit and light the flood lantern. There are ten villagers, three weapons, three difficulty levels, fishing, gathering, a tea recipe and a cottage with storage, two decor choices and a garden.

## Play the development preview

Linux requires Make, GCC, pkg-config, SDL2 development files, GLES2, Python with Pillow, and Liberation Sans and Serif Bold (set FONT_DIR if outside /usr/share/fonts/liberation).

```sh
./build.sh desktop
./build/crown
```

Choose a slot with arrows and Enter. Pick a cloak, follow the road to Orrin and look for the gold diamond. Travel with WASD, look with the mouse or J/L and I/K, interact with E, jump with Space and run with Shift. Click to attack, Q to dodge or back out, F to block, R to cast, right click to shoot. Tap Left or Right to change weapons, Down for tea and Up to face forward. Tab opens the journal and Enter shows the map. Escape pauses. Settings and Field notes are on the pause page.

On a controller use both sticks, A to confirm, B to dodge or cancel, X to attack, Y to jump, L1 to guard, R1 for sparks, L2 to run and R2 for the bow. D-pad matches keyboard arrows. Start pauses and Select opens the journal. Avoid Start and Select together on goodluckOS.

![Orrin in Brindlewick](docs/shots/176.png)

## Engineering

```sh
./build.sh headless      # build the simulation test runner
./build.sh test          # native, sanitizer, virtual pad and image checks
./build.sh debug         # build/debug with ASan + UBSan
./build.sh benchmark     # four offscreen widths, CSV under build/run.*
./build.sh capture       # build/First-Light.mp4, requires FFmpeg and libx264
./build.sh package       # build/First-Light.tar.gz with the ARM SDK configured
./build.sh emulate       # QEMU functional checks with the ARM sysroot
```

Use F12 for a desktop BMP. For a paced desktop run use `./build/crown --tekko --width 480` or `--half`. The default game width is 480. Pick 320, 400, 480 or 640 in Settings. For a bounded benchmark try `CPU_LIST=0,1 WIDTHS=480 PACE=--tekko ./build.sh benchmark`. The optional VM_KIB limit constrains virtual address space, which desktop GPU drivers can reserve in large amounts. It is not an RSS limit or a CPU emulator.

Read [validation and raw results](docs/VALIDATION.md), [architecture and saves](docs/ARCHITECTURE.md), [Tekko prerequisites](docs/TEKKO.md) and [handoff](docs/HANDOFF.md).

The valley is about 118 m across. The world, models, music, camera and combat are early work. The tower has a single chamber. Co-op, additional regions, mounts, a shared launcher tile and human playtesting are still ahead. See [research](docs/RESEARCH.md) and [provenance](THIRD_PARTY.md). Keep SDKs, saves and device-specific files out of Git.
