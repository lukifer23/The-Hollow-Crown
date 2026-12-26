[Current page](../../TEKKO.md) · [Contents](README.md) · [Previous](early.md) · [Next](home.md)

> Historical record through 1.33. Consult the [current guidance](../../TEKKO.md) before acting on it.

<!-- retained text begins -->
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

As of 0.48, `launch.sh` accepts any [named route](../../../tests/routes.txt) present in the verified manifest. It also accepts `verify` for the adventure and `visor` for the first-person variant. Start with score (two records and three phrases) and glide (one saved reply and both wing colors). Check that both return to the menu with the replay verified. 0.49 through 0.51 write format 27. From 0.52, keep a matching data backup before switching away from the new format 28.

For 0.58, keep a verified 0.57 app and data pair. Test `tern` at 480 in isolated storage. Expect a fresh slot with three lit lamps, the little lamp, star cups, 28 XP and no story flags. Inspect the tern at all three chimes, the brass tools on Bess's apron, each turn of the Quilt and the tone on the last lamp. Try interrupting a call and continuing at the last completed light. The 54,626-frame Odyssey also checks the letter and an earlier cottage key. New topic and story records can prevent 0.57 from reading a newer bank.

For 0.57, back up the entire app and data as a pair. Waypoint records in format 29 need a compatible reader. Keep the 0.53.1 recovery copy. Run `sh /home/player/hollow-crown-preview/launch.sh flags` in an approved isolated session. Check both long searches, memory with the larger chart, the pass and the last Saltwake turn. Then use a disposable slot to test R2 from the map, held-stick input across confirmation, four flags, home and Continue. The virtual pad cannot establish the trigger threshold on a new unit.

For 0.56, back up the entire app and data before any approved update. Expect `mask 7` at warmup. Use the isolated `saltwake` run at 480 and compare frame times at the first brine view, in town and after both Continue actions. Inspect `cache_rows`, `row_built`, `row_bytes` and `row_upload_ms` alongside the close-cell columns. Preserve any newer bank when reverting the binary. Older builds cannot take over a character with the new survey record.

For 0.55, back up the complete data directory first, including format 29 banks. The new world entry and new topic bits are protected against older readers. Use `line` with the isolated runner, then `odyssey` for the late crossing and glide. Check the three collars above the instruction panel, signal contrast, right-stick movement, underside of the cable at the lamp brackets, pauses, held Y release, and Continue after saving aboard. Expect 37 XP and no coins on the fresh crossing. In Odyssey check for 23 stories and 1,327 XP. Both runs need physical verification.

For 0.54, keep a verified copy of all format 28 banks before touching a real profile. First run `sh /home/player/hollow-crown-preview/launch.sh social` from the isolated preview with the launcher and other games idle. Check the three faces, the two brass shapes and R1 for Questions. Test pressing B before and after stamping, then close and continue from the same disposable slot. Odyssey takes Pip's side of the story first and returns to a furnished cottage. Verify the bracket below the paper boats.

For 0.53.1 use the same three routes as 0.52 at 480. Check `Field warmup` for `mask 3`, then use `python3 tools/report.py <copy-of-trace.csv>` on the host to identify the first southern ground submission. Compare the `draw` column there, separately from `save_ms` and swap.

In 0.53 test Start, then Y on a new traveler and an older profile. Check the gold edge around the bell, the heading, the question and the active task. With more than one page, check both shoulders. B must restore your place in Pause. A must open a related journal entry without moving a pin. The final frames of `odyssey` exercise all nine plates. Format 28 is unchanged.

Bellcut in 0.52 runs 9,386 frames. Check the wire and the seam just north of the spool, the view across from the high shelf, the pipe call and the rising tide behind the salt gate. A reload here must keep the four marks. The chart scrolls through both sheets before heading back. Expect 18 XP, six observations, no coins and no bell story progress.

Beforebell in 0.51 runs 3,221 frames. Check the unarmed warning, a save with two lit stones, the first conversation with Orrin after the hatch, the belfry choice and a reload in the cottage. Expect 61 coins and 180 XP. [Comparison with 0.50](../validation/08-050.md#physical-051) uses Pasture frames 3,663 through 4,201 inclusive.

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

<!-- retained text ends -->

[Current page](../../TEKKO.md) · [Contents](README.md) · [Previous](early.md) · [Next](home.md)
