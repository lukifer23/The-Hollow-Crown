# The Hollow Crown

**First Light** is an original offline 3D adventure for Tekko One, developed on Linux with the C11 Dawnforge engine.

For three hundred years nobody in Avarra saw the sun. At dawn the bell of Brindlewick rang. Its clapper lies buried in the churchyard.

![Arrival in Hearthvale](docs/shots/012.png)

## Play the development preview

Linux requires Make, GCC, pkg-config, SDL2 development files, GLES2, Python with Pillow, and Liberation Sans and Serif Bold (set FONT_DIR if outside /usr/share/fonts/liberation).

```sh
./build.sh desktop
./build/crown
```

Choose a slot with arrows and Enter. Pick a cloak, follow the road to Orrin and look for the gold diamond. Travel with WASD, look with the mouse or JLIK, interact with E, jump with Space and run with Shift. Click to attack, Q to dodge or back out, F to block, R to cast, right click to shoot. Tap Left or Right to change weapons, Down for tea and Up to face forward. Tab opens the journal and Enter shows the map. Escape pauses. Settings and Field notes are on the pause page.

On a controller use both sticks, A to confirm, B to dodge or cancel, X to attack, Y to jump, L1 to guard, R1 for sparks, L2 to run and R2 for the bow. D-pad matches keyboard arrows. Start pauses and Select opens the journal. Avoid Start and Select together on goodluckOS.

![Orrin in Brindlewick](docs/shots/176.png)

This early version covers one small valley, a tower chamber, inn and cottage. No co-op or additional regions yet. See [research](docs/RESEARCH.md) and [provenance](THIRD_PARTY.md). Keep SDKs, saves and device-specific files out of Git.
