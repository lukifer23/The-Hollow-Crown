# GA36-MB preview

The Linux development unit identified as goodluckOS GA36MB over USB. The serial shell reported GA36-MB A23, armv7l, a 506092 KiB memory total, 455288 KiB available, 45.9 GiB free on the VFAT player partition and goodluckOS 0.0.1. appctl supported launch-application and reported a populated launcher. Do not select an install method from the OS number. The [optional home menu](#home-menu) was installed separately after the 0.28 standalone tests.

Starting at 0.47 verify GLES2 core `glDrawElements` works with unsigned short client indices. Check the ridge view while moving and look for gaps at the edges of close patches. The CSV splits submitted triangles into near, horizon, other static and actor ranges. Check their sum against `tris` and examine `wall_cuts`, `middle_cells` and `index_bytes`. The last is transient client data, separate from the patch upload budget.

## If the battery runs out

On the configured handhelds choose **Save and return to title** in Pause. Wait for the title and exit the game. The [goodluckOS hotkeys](https://github.com/CodeZombie/goodluckOS#hotkeys) include Start + Select to return to the launcher. Choose its power icon and confirm shutdown. A tap on the physical power button can leave the system running behind a dark screen. Charge before a long trip.

0.68.1 checks the card at the title and shows low charge using SDL2. Keep fault injection on the development host. Check for a charge warning on real hardware in normal use. Avoid deliberately draining the battery.

If saving fails, keep the game powered and charge the handheld. Retry **Save now**. An error after a flat battery can mean the system protected a damaged card by making it read-only even with ample space. This build of goodluckOS has no FAT repair option in the launcher. Avoid repeatedly power cycling, deleting saves or forcing writable access. Unsaved changes in RAM are at risk on exit. A restart alone does not check or repair this filesystem.

For maintenance, identify the mounted player partition, check its actual mount flags and inspect FAT errors. Preserve all readable saves, both banks and the relevant storage image privately **before** changing anything. Never repair a mounted filesystem. In the incident on the third handheld, a read-only [FAT check](https://man.archlinux.org/man/fsck.fat.8.en) against a private copy predicted truncation of two readable save files. Verify proposed repairs on a copy, validate recovered data and compare game files after remount. A generic automatic repair can lose progress. Use an isolated save and reload through the supervisor before returning the handheld to play.

## Preview boundary

**Up to 1.28.** [Since then](#kept-since-128). The third handheld had [1.10](VALIDATION.md#physical-110). It went from 0.76 to 0.93, 0.94, 1.05, 1.08, 1.09 and then 1.10, and keeps those games and matching saves at `.pre-093`, `.pre-094`, `.pre-105`, `.pre-108`, `.pre-109` and `.pre-110`, beside its older `.pre-073` and `.pre-076`. The first had [1.28](VALIDATION.md#physical-128). The first keeps 1.27 and its saves under `.pre-128`, 1.26 and its saves under `.pre-127`, 1.25 and its saves under `.pre-126`, 1.24 and its saves under `.pre-125`, 1.23 and its saves under `.pre-124`, 1.22 and its saves under `.pre-123`, 1.11 and its saves under `.pre-122`, 1.10 and its saves under `.pre-111`, 1.07 and its saves under `.pre-110`, 1.06 and its saves under `.pre-107`, 1.05 and its saves under `.pre-106`, 1.04 and its saves under `.pre-105`, 1.03 and its saves under `.pre-104`, 0.994 and its saves under `.pre-103`, the 0.993 game and a verified save snapshot under `.pre-0994`, 0.992 under `.pre-0993`, 0.991 under `.pre-0992`, 0.99 under `.pre-0991`, 0.97 under `.pre-099`, 0.94 under `.pre-097`, and 0.93 under `.pre-094`. Older rollback pairs remain at `.pre-093`, `.pre-092`, `.pre-091`, `.pre-090`, `.pre-089`, `.pre-088`, `.pre-087`, `.pre-086`, `.pre-085`, `.pre-084`, `.pre-083`, `.pre-082`, `.pre-081`, `.pre-080`, `.pre-079`, `.pre-078`, `.pre-077`, `.pre-076`, `.pre-075`, `.pre-074`, `.pre-073`, `.pre-072`, `.pre-071`, `.pre-071a`, `.pre-069`, `.pre-067`, `.pre-066`, `.pre-061`, `.pre-060`, `.pre-059`, `.pre-057`, `.pre-0531`, `.pre-052`, `.pre-051`, `.pre-050`, `.pre-049`, `.pre-047`, `.pre-046`, `.pre-045`, `.pre-0431`, `.pre-042`, `.pre-041`, `.pre-040`, `.pre-039`, `.pre-038`, `.pre-037`, `.pre-036`, `.pre-035`, `.pre-034` and `.pre-031`. Restore a matched pair in an idle maintenance window only after preserving all later saves. The [second](VALIDATION.md#physical-128) had 1.28 and the reversible menu, with 1.27 under `.pre-128`, 1.26 under `.pre-127`, 1.25 under `.pre-126`, 1.24 under `.pre-125`, 1.23 under `.pre-124`, 1.22 under `.pre-123`, 1.21 under `.pre-122`, 1.20 under `.pre-121`, 1.19 under `.pre-120`, 1.18 under `.pre-119`, 1.17 under `.pre-118`, 1.16 under `.pre-117`, 1.15 under `.pre-116`, 1.14 under `.pre-115`, 1.13 under `.pre-114`, 1.12 under `.pre-113`, 1.11 under `.pre-112`, 1.10 under `.pre-111`, 1.09 under `.pre-110`, 1.08 under `.pre-109`, 1.07 under `.pre-108`, 1.03 under `.pre-107`, 1.01 under `.pre-103`, 0.97 under `.pre-101`, 0.76 under `.pre-097` and its older `.pre-068` and `.pre-076` pairs. The Long Road package includes `longroad`, `ridge`, `crossing`, `livingday`, `secondchance`, `unmarked`, `mill`, `school`, `postmark`, `homestead`, `detour`, `naturalist`, `odyssey`, `visitors`, `lark`, `wedding`, `pasture`, `hedges`, `beforebell`, `bellcut`, `social`, `line`, `saltwake`, `flags`, `tern`, `decorator`, `kettle`, `watch`, `sail`, `refusal`, `notices`, `lamps`, `signs`, `barley`, `orbits`, `vesper`, `amber`, `barge`, `merchant`, `basket`, `leaves`, `nectar`, `listener`, `nightprint`, `knock`, `tideletter`, `bounties`, `wolfpack`, `owlhold`, `march`, `footprints`, `wardens`, `keeper`, `riverjobs`, `lowcrypt` and `briar` verification traces, and one for each release since, up to `friends`. Odyssey completes 39 stories in 0.77. It places Tor’s gift, frees Vesper, fills Penny’s basket, backs five routes, follows the white stag, lights a sky at home and hears Sedge across the cut. At 159,947 frames, budget at least 49 minutes even at 55 Hz. `livingday` runs a full 14:24 of simulated travel, visits Talla away from the anvil and restarts twice. Allow several minutes and keep the unit connected and clear of player activity. For a physical check use the complete longroad, ridge and crossing traces individually. `./build.sh endurance` is a Linux development tool. Its long temporary controller file stays on the development machine. For comparison, stage the new package in a **different** disposable directory on an idle development unit and verify its manifest there. Run the executable in that folder through the supervisor with `--tekko --width 480 --bench /tmp/<unique>.csv --trace <absolute path>/longroad.txt --verify-longroad --frames <half the line count> --card-test`. The standard launch script targets the installed preview path. Do not run it against the wrong build. Keep production profiles and the menu untouched.

For [the Starless Isles](TRAVELERS_GUIDE.md#ready-or-not), use `readyornot`. It plays through the last meeting first and ends in Brindlewick at night in the star-finder's cape. At arm's length check that the islands stand out against the dark, that a jump looks as if it'll reach, and that all four new stars show over the roofs. The installed proof should find 55 prints.

For [another dawn](VALIDATION.md#physical-087), use `anotherdawn`. It plays the last meeting first, then sets off again and ends in Windmere with two of the eight lights. At arm's length check the list of what comes along, the hold to set off and whether the lantern stands out against the houses. The installed proof should find 71 plates and 53 prints. Never launch 0.86 against a profile on its second journey. It will protect the bank.

For [the last meeting](VALIDATION.md#physical-086), use `meeting` (947 XP, 171 coins, ends on the green in the dawn coat). At arm's length check the marks round the table, the two costs, the pale figure against the wall and the pages of the ending. The installed proof should find 54 work slips, 71 plates, 52 prints and ten print questions. Never launch 0.85 against a profile that has begun the meeting in 0.86. It will protect the bank.

For [King's Rest](VALIDATION.md#physical-085), use `kingsrest` (787 XP, 206 coins, ends in the square). At arm's length check the five marks on the pipe, the gaps in the rings, the note on the small chair and how dark the city looks in a bright room. The installed proof should find 51 work slips, 67 plates, 47 prints and ten print questions. Never launch 0.84 against a profile that has been to King's Rest in 0.85. It will protect the bank.

For [the Glass Coast](VALIDATION.md#physical-084), use `glasscoast` (669 XP, 189 coins, ends on the beach). At arm's length check the edge of the sea in both places, the drops before a blowhole, the beam between the mirrors and the bow a Bottler takes. The installed proof should find 48 work slips, 63 plates, 44 prints and ten print questions. Never launch 0.83 against a profile that has been to the beach in 0.84. It will protect the bank.

For [Hushwater](VALIDATION.md#physical-083), use `underdeep` (559 XP, 184 coins, ends in the Listening Mine). At arm's length check the pans, the lake, the bar under the song and how dark the unlit rooms look in a bright room. The installed proof should find 45 work slips, 59 plates, 41 prints and ten print questions. Never launch 0.82 against a profile that has been to Hushwater in 0.83. It will protect the bank.

For [Emberfall](VALIDATION.md#physical-082), use `emberfall` (449 XP, 144 coins, ends in the old workings). At arm's length check the bellows, the scales, **Pull now** and the red sign. The installed proof should find 42 work slips, 55 plates, 38 prints and ten print questions. Never launch 0.81 against a profile that has been to Emberfall in 0.82. It will protect the bank.

For [An Inn of Your Own](VALIDATION.md#physical-081), use `roadhouse` (481 XP, 190 coins, ends outside the finished inn). At arm's length check the sale page, the ledger, **Lid!   Step aside!** and the gold line. The installed proof should find 39 work slips, 51 plates, 35 prints and ten print questions. Never launch 0.80 against a profile that has read the sale board or met Hettie in 0.81. It will protect the bank.

For [The Nightwardens](VALIDATION.md#physical-080), use `thorncourt` (529 XP, 416 coins, ends at Owlhold as a Warden Captain). At arm's length check the signs, **Jump!   Then again!**, **Stand in a gap!**, the trophy board and both gold lines. The installed proof should find 36 work slips, 48 plates, 33 prints and ten print questions. Never launch 0.79 against a profile that has read the hunt book in 0.80. It will protect the bank.

For [A Fair Fight](VALIDATION.md#physical-079), use `briar` (241 XP, 159 coins, ends at Owlhold). At arm's length check the rings on the water, the red sign, the gold line, the **A   Switch** label and **Heavy!**. The installed proof should find 33 work slips, 44 plates, 32 prints and ten print questions. Never launch 0.78 against a profile that has learned Frost or read the sign at Briar Edge in 0.79. It will protect the bank.

For [The Keeper Under the Water](VALIDATION.md#physical-078), use `keeper` (226 XP, no weapon, wears the coat), `riverjobs` (39 coins) and `lowcrypt` (326 XP, 97 coins, ends in area 34). Allow nine or ten minutes for each. At arm's length check the mark on the water doors, the bell numbers, the red sign and the brass line. The installed proof should find 30 work slips, 40 plates, 30 prints and ten print questions. Never launch 0.77 against a profile that has closed a water door in 0.78. It will protect the bank.

For [Who Lives Along the Road](VALIDATION.md#physical-077), use `footprints` (12080 frames, 226 XP, wears the sash) and `wardens` (12241 frames, 45 gold, 69 XP). Look at a fresh print beside an old one at arm's length, the lantern owl on the stove, Kevin's walk home and the hushfins at the quay. The installed proof should find 25 work slips, 34 plates, 28 prints and ten print questions. Never launch 0.76 against a profile that has read the lamp log or taken a job from the wardens' board in 0.77. It will protect the bank.

For [The Bell in the Water](VALIDATION.md#physical-076), use `march` (18,505 frames, 160 XP, zero coins, ends in area 31). Allow seven minutes. Check the arrows under the boats, the dots and bars on the slate at arm's length, the lit cup after dark and following Dot between lamps. The installed proof should find 27 prints. Never launch 0.75 against a profile that has seen the pups or the March in 0.76. It will protect the bank.

For [Leave a Light On](VALIDATION.md#physical-075), use `owlhold` (4,685 frames, 64 XP, zero coins, ends in area 31). Check the paw prints and posts on the long road map at arm's length, the blue light beyond the great lamp and Dumpling's walk to a lit post. On the title page check that a short press never erases, and that **X** brings a traveler back. The installed proof should find 26 prints and the four lamps. Never launch 0.74 against a profile that 0.75 has written. It will protect the bank.

For [Work at the Bell](VALIDATION.md#physical-074), use `bounties` (3,314 frames, 37 coins, zero XP) and `wolfpack` (1,033 frames, 13 coins, 5 XP). Check that all five slips are readable, the goose stays beside the traveler and the wolves run instead of falling. Never launch 0.73 against a profile that has taken a job. It will protect the bank.

For [The Second Knock](VALIDATION.md#physical-073), use `knock` for the board, glass first and the supper call (3,907 frames). Use `tideletter` for Joss, reeds first, both rims, a second crossing and the blue cup (5,188 frames). Each ends in area 31 with 58 XP and zero coins. Check the receipt after three low knocks, the two shapes at the high exchange and Tansy's first greeting after the call. Verify the return wire after reload. In the traces check `gate_fallback`, `terrain_tex_kib` and `upload_bytes` through the two forest approaches. The installed proof should find 25 prints and the four lamps.

For [The Last Shift](VALIDATION.md#physical-072), run `nightprint` with the supervised procedure above and a temporary traveler. On the 0.72 package it takes 12,433 frames to get from the village through the Watch, the Vault, the Night Printer and back. Expect the wing signal, five finds, three plates, 25 coins and 292 XP after reload. Check room builds, transitions, saves and normal play separately. `barge` covers the Underfair float on desktop and QEMU. Recheck it on hardware at the next Underfair change.

For the illustrated book use the standalone proof first. Look for the field plates, print and lamp PASS lines. Then run `leaves` through the supervisor on a disposable traveler. This walks through Ivi’s four drawings, a live fawn, a dodge and a save with a hostile creature still in the world. Look at the left page, the ink after a quick page turn, field-note marks and prompts under all four lamps. Check `plate_bytes` and `plate_ms` independently of terrain uploads. The two slots in 0.71 cut the largest plate submission on this handheld to 4.63 ms. For a new traveler in Blackroot run `listener` (4,574 frames). Verify the copper bend, motion among trees, the white coat and the Mosscloak after reloading.

For a display check run `./launch.sh proof` in the installed preview on an idle unit. Look for all three PASS lines in the indicated log, the actual alpha depth and four low-alpha counts of zero. The check uses a disposable traveler. At Ivi’s, press Y and move through all four patterns on a fresh slot. Each cutout should be distinct even before its animal is drawn. Confirm the black surround does not swallow the light. The `lamps` replay also tests Find animal, cancel, a field sketch and keeping the same lamp. Check the board at the bell, then follow a lead to the pass with `notices`.

For the new commercial route, exercise `merchant` at 480 with `--verify-merchant` (14,953 frames, 87 XP, 3 coins after investment) and `basket` with `--verify-basket` (6,862 frames, 48 XP). Check the sign, beetle and awning in motion, the fifth line in the ledger, and the cart arrival frames. Compare paired runs on the same device. Check every investment on disposable data. Keep storage fault injection on the host.

The [market journey](VALIDATION.md#070a--the-amber-caravan) is a desktop preview. On the next authorized test use the full package and isolated profiles. Run `amber` and `barge` at 480 with their matching `--verify-amber` and `--verify-barge` flags. With 0.70 expect 4,571 and 6,064 frames, 48 XP and a return to Hobb on each. Check the studs in the mud, cargo numbers, notice when Penny stops and save resumption on the far bank.

For 0.69, use `vesper` at 480 with `--verify-vesper`. Check for a clean 9,827-frame exit, 247 XP, courtyard, all three locks open, gold wings raised, lift open, mantle equipped and the reload verification line. The route tests the early empty-handed approach, both houses, defeat, retreat, alternate solutions and the signal. Compare the installed `refusal` route with 0.67. Keep this run in `--card-test` storage. Check the fog horn and armed approach separately by hand.

For 0.67 use `refusal` at 480 with `--verify-refusal`. Check all 5,154 frames and the reload in isolated storage. Expect 60 XP, no bell progress, all eight Watch bits, the court and the Watch story selected. Compare the `render_area` column for rooms 19–22 with the court. Check the new piece of music, the two rings, the R1 prompt and the order at the east end of the great hall by hand. The extra rooms are part of warmup in this build. The original unit passed the [0.67 drawing check and four supervised replays](VALIDATION.md#physical-067).

For 0.66 check `sail` at 480 with `--verify-sail`. Use fresh `--card-test` storage. The 4,309-frame run ends near the low perch at 43 XP. Compare the approach, a missed grip, L1 under the wings, the high perch, both descents and the map inset. Check grip timing with the physical controls in a separate manual session. Try Rowan on the same stretch. Time the near trees and the high view at the gate. A whistle or Len’s toy uses new optional records. Keep the full matching save directory with each rollback. The original handheld passed the [staged rescue](VALIDATION.md#physical-066). It received the full game after the 0.61 backup, then passed the installed watch route.

For 0.65 verify the pass on a disposable profile before switching any live installation. Use the complete `watch` trace at 480 with `--verify-watch` and isolated `--card-test` storage. The trace has 20,066 rendered frames. Confirm startup mask `f`, a stop at both gates, a crossing to Saltwake and a return to the bell at 24 XP with all eight observations. Check the glass, two flags over the gate, ibex on the road, the five rims at breakfast and Bess at dusk. Compare `bellcut` with an older matched trace for the return swap. Look for pauses around `ink_bytes` and missing scenery after Continue. Keep the matching data with each rollback. A flag at the fort is enough to make an older build protect the bank.

For 0.60 use `kettle` with `--verify-kettle` and a disposable `--card-test` directory. Allow five minutes for the 11,250 frames. Check for 56 XP, no bell story progress and verification after reload. Try the old boat, a sketch and a partly finished exchange on separate visits. Never run test commands against a player's data.

For 0.59 check `decorator` from the first frame with `--verify-decorator` and `--card-test` in a supervised disposable run. Allow about 2½ minutes. Check the views after leaving the cottage and the archive, when the horizon needs client indices again. Verify that the lamp walk (`tern`) and round trip (`flags`) work on their own profiles too. Never launch an older game against a profile that acquired new furniture records.

## Build

Use Zig 0.14.1, readelf, GNU Make, SDL 2.32.10 headers, and the private matching ARM SDL2 library. In an ignored .env.local set ZIG to the binary, SDL_HEADERS to the folder containing SDL.h and TEKKO_SDK to the folder containing libSDL2.so or libSDL2-2.0.so. This host discovered Zig in Barellwing/artifacts/tekko-tools/python/ziglang and SDL under LumenWild/src/build/{SDL2-2.32.10/include,sdlarm}. These are optional build-time defaults. No SDK files are shipped. Run from project root.

```sh
./build.sh tekko
./build.sh package
./build.sh emulate
```

The package is build/First-Light.tar.gz. Emulation additionally needs qemu-arm-static and ARM_ROOT pointing to a compatible glibc sysroot. It runs the headless simulation and the mixer checks. It cannot verify GLES, the speakers, controller feel or refresh timing.

The first ARM launch failed with an unresolved __aeabi_ul2d. The host-built SDL exposed compiler helpers absent on the handheld. tools/abi.sh derives a link-only interface from the SDK and hides every non-SDL export, forcing compiler support into the executable. This file never goes in the package. Check build/arm-inspection.txt for hard float ARM, /lib/ld-linux-armhf.so.3, libSDL2-2.0.so.0, libm.so.6, libc.so.6 and highest required GLIBC (2.34 here). GLES2 symbols come from SDL_GL_GetProcAddress.

## Smaller test transfers

Given two local release archives, `python3 tools/update.py previous.tar.gz next.tar.gz build/stage.tgz` prepares a smaller transfer. It checks both manifests, reconstructs the new release locally from the known old executable, compares every byte and tests rejection of a different base or existing output. It includes no profiles or menu. Add `--reuse-traces` to copy byte-identical `.txt` recordings from beside the installed executable when reconstructing an update. This needs `dirname` and `cat` on the unit. Every copied recording is verified against the new manifest before permission to execute is granted. The host simulation also rejects missing and damaged recordings. If any record differs on the device, use a fresh stage without this option. Use the full package when the installed binary differs from the base.

Use the same preflight and verification as for a full release. Confirm `tail -c +N`, `head -c N` and shell noclobber support. Verify the transferred staging archive's SHA-256 against local output before extracting into a fresh, empty directory. For a root shell writing to the VFAT player partition, use `tar --no-same-owner --no-same-permissions -xzf /tmp/<archive>` after checking the paths. Default ownership restoration failed here. From there run `sh assemble.sh /home/player/hollow-crown-preview/crown` to produce a separate verified application folder. The existing installation is read only. Launch the staged executable by absolute path with an isolated verification trace. Archive the previous application and make a checked copy of the save directory before promoting an upgrade. Keep rollback matched to the old save version. Leave the menu unchanged.

## Standalone installation

1. Identify the specific unit and USB interfaces with lsusb, udevadm and fuser. Avoid any active serial console or MTP transfer. Use a single authorized connection. Do not change roles or system settings.
2. In the device shell check the board, df -h /home/player /tmp, /proc/meminfo and appctl status. Require the launcher populated with no application. Check /home/player/.local is writable by player. Do not proceed over any existing preview directory. Keep all saves separate.
3. Transfer the archive to a fresh temporary location, compare SHA-256, check tar -tzf paths, then extract under /home/player. The clock on this unit produced future timestamp warnings. Use checksums for identity. No changes to device time are needed.
4. Run the commands below separately. Wait for the launcher to return before play. Verification creates an isolated random directory on the player partition, cleans up replay save and settings banks on exit (0.28 only cleaned up slot zero) and leaves logs and CSV in /tmp. Check the logged end state and CSV length. A supervisor launch acknowledgement alone does not indicate success.

```sh
sh /home/player/hollow-crown-preview/launch.sh verify
sh /home/player/hollow-crown-preview/launch.sh roads
sh /home/player/hollow-crown-preview/launch.sh river
sh /home/player/hollow-crown-preview/launch.sh snow
sh /home/player/hollow-crown-preview/launch.sh spar
sh /home/player/hollow-crown-preview/launch.sh inscribe
sh /home/player/hollow-crown-preview/launch.sh parade
sh /home/player/hollow-crown-preview/launch.sh foundry
sh /home/player/hollow-crown-preview/launch.sh kite
sh /home/player/hollow-crown-preview/launch.sh trail
sh /home/player/hollow-crown-preview/launch.sh quilt
sh /home/player/hollow-crown-preview/launch.sh weave
sh /home/player/hollow-crown-preview/launch.sh forest
sh /home/player/hollow-crown-preview/launch.sh glide
sh /home/player/hollow-crown-preview/launch.sh kestrel
sh /home/player/hollow-crown-preview/launch.sh longroad
sh /home/player/hollow-crown-preview/launch.sh ridge
sh /home/player/hollow-crown-preview/launch.sh crossing
sh /home/player/hollow-crown-preview/launch.sh livingday
sh /home/player/hollow-crown-preview/launch.sh secondchance
# 0.35 and later
sh /home/player/hollow-crown-preview/launch.sh unmarked
# 0.36 and later
sh /home/player/hollow-crown-preview/launch.sh mill
sh /home/player/hollow-crown-preview/launch.sh school
# 0.37 and later
sh /home/player/hollow-crown-preview/launch.sh postmark
# 0.38 and later
sh /home/player/hollow-crown-preview/launch.sh homestead
# 0.39 and later
sh /home/player/hollow-crown-preview/launch.sh detour
# 0.40 and later
sh /home/player/hollow-crown-preview/launch.sh naturalist
# 0.41 and later
sh /home/player/hollow-crown-preview/launch.sh odyssey
# 0.42 and later
sh /home/player/hollow-crown-preview/launch.sh visitors
# 0.44 and later
sh /home/player/hollow-crown-preview/launch.sh lark
# 0.48 and later
sh /home/player/hollow-crown-preview/launch.sh score
sh /home/player/hollow-crown-preview/launch.sh market
sh /home/player/hollow-crown-preview/launch.sh hunt
# 0.46 and later
sh /home/player/hollow-crown-preview/launch.sh wedding
# 0.49 and later
sh /home/player/hollow-crown-preview/launch.sh pasture
# 0.50 and later
sh /home/player/hollow-crown-preview/launch.sh hedges
# 0.51 and later
sh /home/player/hollow-crown-preview/launch.sh beforebell
# 0.52 and later
sh /home/player/hollow-crown-preview/launch.sh bellcut
sh /home/player/hollow-crown-preview/launch.sh visor
# 0.72 and later
sh /home/player/hollow-crown-preview/launch.sh nightprint
# 0.73 and later
sh /home/player/hollow-crown-preview/launch.sh knock
sh /home/player/hollow-crown-preview/launch.sh tideletter
# 0.74 and later
sh /home/player/hollow-crown-preview/launch.sh bounties
sh /home/player/hollow-crown-preview/launch.sh wolfpack
# 0.75 and later
sh /home/player/hollow-crown-preview/launch.sh owlhold
# 0.76 and later
sh /home/player/hollow-crown-preview/launch.sh march
# 0.77 and later
sh /home/player/hollow-crown-preview/launch.sh footprints
sh /home/player/hollow-crown-preview/launch.sh wardens
# 0.78 and later
sh /home/player/hollow-crown-preview/launch.sh keeper
sh /home/player/hollow-crown-preview/launch.sh lowcrypt
sh /home/player/hollow-crown-preview/launch.sh riverjobs
# 0.79 and later
sh /home/player/hollow-crown-preview/launch.sh briar
# 0.80 and later
sh /home/player/hollow-crown-preview/launch.sh thorncourt
# 0.81 and later
sh /home/player/hollow-crown-preview/launch.sh roadhouse
# 0.82 and later
sh /home/player/hollow-crown-preview/launch.sh emberfall
# 0.83 and later
sh /home/player/hollow-crown-preview/launch.sh underdeep
# 0.84 and later
sh /home/player/hollow-crown-preview/launch.sh glasscoast
# 0.85 and later
sh /home/player/hollow-crown-preview/launch.sh kingsrest
# 0.86 and later
sh /home/player/hollow-crown-preview/launch.sh meeting
# 0.87 and later
sh /home/player/hollow-crown-preview/launch.sh anotherdawn
sh /home/player/hollow-crown-preview/launch.sh play
```

As of 0.48, `launch.sh` accepts any [named route](../tests/routes.txt) present in the verified manifest. It also accepts `verify` for the adventure and `visor` for the first-person variant. Start with score (two records and three phrases) and glide (one saved reply and both wing colors). Check that both return to the menu with the replay verified. 0.49 through 0.51 write format 27. From 0.52, keep a matching data backup before switching away from the new format 28.

For 0.58, keep a verified 0.57 app and data pair. Test `tern` at 480 in isolated storage. Expect a fresh slot with three lit lamps, the little lamp, star cups, 28 XP and no story flags. Inspect the tern at all three chimes, the brass tools on Bess's apron, each turn of the Quilt and the tone on the last lamp. Try interrupting a call and continuing at the last completed light. The 54,626-frame Odyssey also checks the letter and an earlier cottage key. New topic and story records can prevent 0.57 from reading a newer bank.

For 0.57, back up the entire app and data as a pair. Waypoint records in format 29 need a compatible reader. Keep the 0.53.1 recovery copy. Run `sh /home/player/hollow-crown-preview/launch.sh flags` in an approved isolated session. Check both long searches, memory with the larger chart, the pass and the last Saltwake turn. Then use a disposable slot to test R2 from the map, held-stick input across confirmation, four flags, home and Continue. The virtual pad cannot establish the trigger threshold on a new unit.

For 0.56, back up the entire app and data before any approved update. Expect `mask 7` at warmup. Use the isolated `saltwake` run at 480 and compare frame times at the first brine view, in town and after both Continue actions. Inspect `cache_rows`, `row_built`, `row_bytes` and `row_upload_ms` alongside the close-cell columns. Preserve any newer bank when reverting the binary. Older builds cannot take over a character with the new survey record.

For 0.55, back up the complete data directory first, including format 29 banks. The new world entry and new topic bits are protected against older readers. Use `line` with the isolated runner, then `odyssey` for the late crossing and glide. Check the three collars above the instruction panel, signal contrast, right-stick movement, underside of the cable at the lamp brackets, pauses, held Y release, and Continue after saving aboard. Expect 37 XP and no coins on the fresh crossing. In Odyssey check for 23 stories and 1,327 XP. Both runs need physical verification.

For 0.54, keep a verified copy of all format 28 banks before touching a real profile. First run `sh /home/player/hollow-crown-preview/launch.sh social` from the isolated preview with the launcher and other games idle. Check the three faces, the two brass shapes and R1 for Questions. Test pressing B before and after stamping, then close and continue from the same disposable slot. Odyssey takes Pip's side of the story first and returns to a furnished cottage. Verify the bracket below the paper boats.

For 0.53.1 use the same three routes as 0.52 at 480. Check `Field warmup` for `mask 3`, then use `python3 tools/report.py <copy-of-trace.csv>` on the host to identify the first southern ground submission. Compare the `draw` column there, separately from `save_ms` and swap.

In 0.53 test Start, then Y on a new traveler and an older profile. Check the gold edge around the bell, the heading, the question and the active task. With more than one page, check both shoulders. B must restore your place in Pause. A must open a related journal entry without moving a pin. The final frames of `odyssey` exercise all nine plates. Format 28 is unchanged.

Bellcut in 0.52 runs 9,386 frames. Check the wire and the seam just north of the spool, the view across from the high shelf, the pipe call and the rising tide behind the salt gate. A reload here must keep the four marks. The chart scrolls through both sheets before heading back. Expect 18 XP, six observations, no coins and no bell story progress.

Beforebell in 0.51 runs 3,221 frames. Check the unarmed warning, a save with two lit stones, the first conversation with Orrin after the hatch, the belfry choice and a reload in the cottage. Expect 61 coins and 180 XP. [Comparison with 0.50](VALIDATION.md#physical-051) uses Pasture frames 3,663 through 4,201 inclusive.

Hedges in 0.50 runs 3,136 frames. Earn the mail coat on Rowan, reload while crossing the rail, dismount and jump back. Finish with 58 XP, the farm recorded and Rowan still mounted. In a manual run, try a shallow approach and a quick stop at a post.

Pasture in 0.49 runs 4,876 frames. Verify a restart with Bran on the hillside, the brush, Len and Marn, then another restart with three ewes walking uphill. Check the pennants and rose wool against the wheat at 480×360 and watch presentation costs while riding back in Odyssey.

Wedding runs 5,900 frames in 0.46. Follow Mallow south, wait for her to stop, reload at the reeds and halfway round the tree, check the flower on the map and hear Jory's reply. Expect 49 XP, no coins and no bell progress on Continue. By hand, try a detour on each leg and stop for two seconds with three blooms open.

Lark runs 6,036 frames in 0.45 and 6,032 in 0.44 from the village through the school and the washed lane. Check the blue bird and its brass key, the doorway behind Jory and the moving rings. A partial solution survives Continue. Expect 36 XP, one tea in the cupboard, one in the pack and the bell story untouched.

Visitors runs 6,828 command pairs. It meets Orla and returns across the arch to find Eda and Jory. Verify the blue wagon during Eda's greeting, both readings at the school, the Patchwork coat, 31 XP and one sunrise on reload. The guest list never needs real player data.

Odyssey runs 41,121 frames in 0.46, 35,516 in 0.45 and 35,492 in 0.44. Through 0.43.1 it ends at the river after 32,714 frames. Allow at least seventeen minutes on the handheld. One traveler follows Fox before meeting Orrin, lights the first fire after the second, claims the crown, returns to Ivi, finds the hidden leads and takes the last boat's rubbing to Willowwood. In 0.46, ride Rowan back south to find the beech first, meet Mallow and earn the wreath for home. Verify 1,234 XP, 191 coins, green ink, both fires, Gannet water, seven boat lights and all twenty journal stories on Continue. In 0.44 and 0.45 expect 1,185 XP and nineteen stories. Through 0.43.1 expect 1,149 XP and eighteen stories. Use a disposable profile and keep the console attached until the launcher returns and transfers finish.

Naturalist uses 10,720 ticks. Start at Brindlewick, find three species, listen for three replies and return to the window twice. Expect 36 XP, five Crafting points and an owl lamp after Continue. The four original pages stay empty. For a manual check use the speakers, L1 and Y at Ivi. Watch for slow frames on the climb and over the first trees in Willowwood.

Detour uses 9,630 ticks. Twice turn away while the next landscape is being prepared. Cross all eight arches, meet the four residents and finish Len's lamp after the return to Brindlewick. Verify 28 coins, 70 XP and the bell tracked on reload. Compare the gate counters and the crossing rows against postmark. Report cold loads separately.

Homestead uses 21,502 ticks. It checks the farm ending, gathering, the paper boats, a free change, Veil, Reed, the tower, the cottage and a final reload. In a manual test check the far-bank reply at the end of the seven notes and use X at the loom. Keep the music and effects sliders distinct.

In 0.45 Postmark runs 5,875 frames. Check X during the reply, the completed label on a return visit, R2 in the journal, a pinned lamp and X from Pause. Verify 105 XP and 34 coins after the restart. The postmark run follows the guide from spawn through two arches, all four windows, three petals and Fox's reply. It returns to the bell and verifies the saved drawing, both stories' rewards and the current quest. During a manual test, enter the lily from the side, tap Up, wait for the short turn and hold forward and Y. Confirm the gold needle is legible on the panel.

The kestrel run earns the Leafwing, returns to Talla for Sunsteel and the 15-coin upgrade, dives in first person at the bridge and lands an enhanced cut on the hound. It continues with 27 coins and 120 XP. For physical testing, tap Y then X near the apex, hold Y and add X, then check L1 and B after contact. Check the gold and blue inlay in both camera modes.

The mill run enters through the split wheel, rescues Purl on the high route, reloads mid-lock and harvests exactly two blooms. The school run starts under the falls, sends the boat low, repeats for Purl and fishes at Osier. Both routes use the game’s normal command and save paths in isolation. Check that the four directions and A respond at the helm, B leaves progress intact and the number labels remain clear.

The unmarked route checks the new investigation, a wrong bearing, a restart with one lamp lit, both market cart trips and a sale and purchase with Tippet. Use only a 0.35 or newer package for this route.

The livingday run advances a whole day and includes two title returns, the four walking residents and a cast in a shower. The shorter secondchance run spends four blooms in the kitchen, returns to Marn, waits until dawn, relights the lamp and checks for a duplicate reward after loading.

The glide run adds three wind lilies, a save and continue over Wick, the reply from Fox and both mantle colors. Expect 105 XP, 34 coins and the greenwood pattern at the end. Check holding Y while steering, dropping with B, the first-person handles, and the small postcard lettering on the panel.

The forest run crosses two arches, lights the four Blackroot houses, turns the drowned city and checks the street lamps, stars, 80 XP and 34 coins on reload. For a physical control check, try the optional lane indicator with the left stick and again with the D-pad. Test the jump after the blue cue and resume a paused ride.

The weave run learns Starweave on the High Watch, checks the practice page and beats the paired kites in both views with a save and continue. The quilt run records nine speakers, earns Patchwork, changes a remembered story and checks tea, coat and choices after reload. The trail run shoots from three marks with L1 and R2, switches views, reloads twice and checks that all birds and the Kingfisher finish survive. The kite run skates Mirror Lake, checks all three letter replies, lights the hearth, collects twelve feathers and returns to the sanctuary with 169 XP. The visor run switches to first person on the High Watch using the settings page, then follows the same commands and checks as inscribe. The optional roads verification walks both outdoor crossings and checks the discoveries and inventory on return. The river run checks the two valves, the north ferry and the empty crown after reload. The snow run checks Mirror Lake after reloading, the wind dragon and the storm gong. The spar run checks the rooftop lessons, interrupted rematch, counter, best time, rank-two Sunwheel, slow replay, guard footwork, reward and return to the village. The inscribe run earns all six Sunmarks, changes the pair, uses them in training and in the field and checks health, supplies and marks after reload. The parade run checks three ribbon challenges and the mirror shield after reload. The foundry run buys materials, forges a Bell maul, switches views, defeats the hound and checks the balance, crafting skill and equipped maul on reload. All verification routes use isolated card storage. Use Start, Save and return to title, then Exit game. Live saves belong in /home/player/.local/hollow-crown-preview. To roll back, wait for the launcher, move only the preview application directory aside and restore a prior verified preview if needed. Retain the data directory. Keep saved profiles separate from older binaries after a format upgrade. The standalone package never changes the menu. The separate menu can be restored independently.

## Home menu

![The Hollow Crown](shots/crown-card.png)

On any of the three configured units, go **Down three times from Barrelwing → A**. Doom is still available under **X → Left → Native**. The new button uses the existing library's supervised handoff after SDL teardown. Its entire command is `/home/player/hollow-crown-preview/crown --data /home/player/.local/hollow-crown-preview`. The stock menu, the other games and their manifests stay intact. The application package does not contain or require a menu.

The optional `bash packaging/launcher/build.sh` after `./build.sh tekko` uses an authorized copy of the owner's existing home3 output. Set `HOME3` if it is outside the default sibling location. Requires the pinned inputs listed in adapt.py, /usr/include/SDL2, host SDL2 and zlib development files, Pillow and the same fonts as the game. It writes **only** to ignored build/menu. Do not publish or package its generated files. It checks the untouched ARM executable byte for byte before accepting the build, then checks the new binary's imports and the host menu's pixels, inputs, launch request and fallback behavior. A link-only interface names the existing system libz.so.1. It never ships.

### Installation record

* The third unit went from 0.63 to 0.68 after a separate storage repair. The staged road-sign run and installed lamp run used disposable profiles. Verified both manifests, the previous save copy, live game directories for all three titles and the launcher. Retain both `.pre-068` directories and the off-device recovery copy.

* The third unit matched the original selector and running home hashes. It received the complete 0.63 package in three checked parts. Verified the combined archive and staged manifest, ran the bell story, promoted the application, then verified the chimes quest. The original menu and selector were backed up and compared before activation. A second verification started the new home and found all four Doom entries in the library. No step created a character in the player's slots. Keep the rollback pair under `.local/hollow-crown-menu`.

* The second unit matched the selector and original home hashes below. The clean 0.30 installation had no earlier Hollow Crown data. Its launcher backup and fallback paths match the first unit. The installed game passed a 200-frame run through appctl, then the menu passed verification before and after activation. After a normal supervisor return the running home hash matched the overlay. The standalone game manifest, Lumenwild manifest and Barrelwing executable hashes were checked again. A child can begin in an empty slot.
* On the first unit the preview update retained the earlier .previous directory and placed the former 0.1 application in `/home/player/hollow-crown-preview.pre-028`. A separate copy of the original profile directory is at `/home/player/.local/hollow-crown-preview.pre-028`. Retain it before upgrading to format 16. Never give an old program access to an upgraded profile.
* With the launcher idle, compare the model, console paths and existing launcher and menu hashes to the build inputs. Stage under fresh names. Check every file. Run the staged binary with `--verify` via appctl and examine its output. Wait for the launcher. Keep a verified copy of the old selector and menu, including their embedded art, **before** activating anything.
* This deployment placed the new `home` in `/home/player/.local/hollow-crown-menu` alongside `launcher.before`, `home.before` and `launcher.after`. Only the three-game branch of `/home/player/.local/launcher.sh` changes. After `sh -n` and checksums, stage its replacement on the same volume and rename into place while idle. Sync, read back and verify it. Run the installed menu's `--verify` through appctl, let the supervisor restart the launcher and compare the new process executable hash. Never kill a game or reboot to refresh a menu.
* If the game is removed, the separate menu is damaged or the previous launcher executable changes, the selector runs the original menu. If a future update changes these files, re-evaluate the new launcher rather than restoring an obsolete selector.

### Revert only the menu

On this unit the following checks and restores the known previous selector. Verify the device again. Run from an authorized serial shell only with the launcher idle, no transfers and no active player. Leave both game folders and all profiles in place. The menu refreshes after the next normal exit or a supervised verification run.

```sh
(
set -e
cd /home/player/.local
test ! -e launcher.crown-restore
echo 'a60b08c3b4f4a90545fa7b7413aa6a3e3d0e49c98b1e368f65de8b96c3b0c87e  hollow-crown-menu/launcher.before' | sha256sum -c -
echo 'e5286a45e1490322b0cf66768fc330637198d6fe5a19a14629a7b125ef3f526b  launcher.sh' | sha256sum -c -
echo '9b472563e1457cb835997d893fa3ab9433df208a5485e17a2174f8dee65fe864  ../lumenwild-v2/home' | sha256sum -c -
cp hollow-crown-menu/launcher.before launcher.crown-restore
sh -n launcher.crown-restore
echo 'a60b08c3b4f4a90545fa7b7413aa6a3e3d0e49c98b1e368f65de8b96c3b0c87e  launcher.crown-restore' | sha256sum -c -
state=$(appctl status)
echo "$state" | grep '^appd: running'
echo "$state" | grep '^launcher cgroup: populated'
if echo "$state" | grep '^application cgroup: populated'; then exit 3; fi
mv -f launcher.crown-restore launcher.sh
sync
echo 'a60b08c3b4f4a90545fa7b7413aa6a3e3d0e49c98b1e368f65de8b96c3b0c87e  launcher.sh' | sha256sum -c -
)
```

## Kept since 1.28

The game that was there before, and the saves that go with it, are kept beside each new one.

* The third went from 1.10 to **1.28** on 25 December 2026, with 1.10 at `.pre-128`. Installed and started, and nothing played on it.
* **1.29:** the original (with 1.28 at `.pre-129`), the third (with 1.28 at `.pre-129`).
* **1.30:** the original (with 1.29 at `.pre-130`), the third (with 1.29 at `.pre-130`).
* **1.31:** the original (with 1.30 at `.pre-131`), the third (with 1.30 at `.pre-131`).
* **1.32:** the original (with 1.31 at `.pre-132`), the third (with 1.31 at `.pre-132`).
