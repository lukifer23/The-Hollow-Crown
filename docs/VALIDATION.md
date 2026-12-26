# First Light validation

19 December 2026, HP Ryzen 5 7535HS, six cores / twelve threads, 30 GiB RAM, 38 GiB swap, 207 GiB free at discovery. Omarchy 7.3.6-17, Wayland and XWayland, GCC 16.2.1, SDL2-compat 2.32.74, SDL3 3.4.22. Wayland with PipeWire and X11 with dummy audio opened hidden EGL windows on Mesa AMD. Offscreen runs selected the NVIDIA RTX 2050. No driver changes. GDB, CMake, Ninja, Make, Python, FFmpeg, libmtp, QEMU user static and ARM binutils available. No system Clang, Blender, Valgrind or perf found. Project-local clang-format used.

## Hardware measurements

Physical GA36-MB A23, KMSDRM swap interval 1, Mali400 GLES 2.0 Mesa 26.1.8. Max texture 4096, reported fragment medium precision 23, RGBA and depth16 FBO operational. ALSA opened. SDL detected the GA36-MB pad with A/B/X/Y on b1/b0/b2/b3, sticks a0..3, trigger axes mapped from b6/b7. No physical button presses or listening tests. The replay sends commands at the simulation boundary, two 60 Hz ticks per frame independent of presentation. It is accelerated at full refresh. Measurements are elapsed presentation intervals, with submission costs distinct from GPU completion. Startup is after SDL initialization to first swap. RSS is process high water, excluding separate kernel graphics accounting.

| Build and storage | Play frames | Median ms | p95 | p99 | Max | Peak KiB |
|---|---:|---:|---:|---:|---:|---:|
| [Initial village, 400x300, tmpfs](../benchmarks/initial-device.csv) |352|18.138|18.396|19.106|20.225|19256|
| [Full story, 480x360, card](../benchmarks/ga36-480-card.csv) |1442|18.139|18.271|19.165|36.161|19448|

Full story preview executable SHA-256 744406beea29cae228bf5fbb162ada288bc88d52c5e54254f7362a26810ceed4. First frame 1827.73 ms including renderer and audio initialization. 30 transitions median 18.165 ms, p95 35.944, p99 and worst 37.813. Worst save 30.997 ms, synchronous. Median simulation with input 0.228, draw submission 4.635, swap 12.936 ms. 1548 total frames. Flags 12ff, area 0, 61 coins, 180 XP after the cottage. Returned to launcher. [Separate GL readback](shots/tekko-bridge.png) verified by SHA-256 before conversion. No panel photography. No inference for other boards or prolonged thermal behavior.

## Desktop and emulation

* Headless route runs new game and continue in separate processes. It uses movement input, not warps. Unit fixtures separately seed inventory and combat cases. GCC ASan and UBSan passed, including 110000 simulation steps. ARM headless replay passed under qemu-arm-static with assertions enabled. No emulated GPU test.
* Desktop full route matched the handheld flags. Offscreen NVIDIA 480 wide unpaced median/p95/p99/max 0.132/0.166/0.203/1.805 ms. These are asynchronous host submission intervals without display sync. They cannot predict handheld performance.
* F12 captures the current framebuffer. At 0.1 tools/record.sh recorded the scripted adventure as silent video at simulation speed. Review found a bridge culled with the village and foliage blocking the camera. Landmarks now have a separate draw range and obstructing tree spans are skipped. More contact and clipping review is needed.

## Physical 0.1 preview after guardian and UI changes

Executable SHA-256 25d236b972cc5ab08fe7de9cf3f5fe043273a2d1bca5f584d260886618ddb251. Standalone folder verified before launch. [On-card CSV](../benchmarks/first-light-01.csv) has 1553 rows from the updated command route. The replay separately reopens the latest bank and requires the expected quest flags, 61 coins, 180 XP and one stored tea. It passed and returned to the launcher. A separate interactive launch opened the dedicated directory, pad and ALSA, and logged its first frame at 1824.03 ms. Physical controls, sound quality and panel appearance still require a human.

| Phase | Frames | median ms | p95 | p99 | worst |
|---|---:|---:|---:|---:|---:|
| Play |1447|18.139|18.291|19.175|36.144|
| Transition |30|18.127|36.068|36.372|36.372|
| Menu |75|18.136|18.940|37.100|37.100|

First frame after SDL init 1813.33 ms. Peak 18576 KiB. Median play simulation 0.225 ms, drawing 4.678 ms, swap 12.942 ms. Worst save 12.776 ms in this run. Test logs show an inaccurate device clock, so use generation numbers and monotonic timers. These are short, scripted samples on one console.

Desktop paced offscreen with affinity 0,1 and 480 width measured 18.139/18.140/18.382/19.248 ms play median/p95/p99/worst. Desktop peak was 135564 KiB. These measurements reflect the imposed 55.13 Hz cap. The virtual SDL pad passed edge, stick and trigger tests. Visual regression tests sample the deck and player colors on approach to the tower. Additional fixtures passed Reed's noncombat quest, the second dragon choice, changing decor and jumping the guardian pulse.

The graphical ASan run on the NVIDIA offscreen backend reported 1822 bytes in seven allocations at exit. A separate minimal SDL window and context lifecycle with no game code reproduced both direct allocation sizes and the same total. A Wayland diagnostic with D-Bus disabled still reported 128 bytes. No graphical leak-free claim. Headless ASan/UBSan passed. There has been no destructive power-loss test.

### Reproduction and save fault injection

A clean Git export of 0b00ef9 with explicit SDK/tool paths produced the identical ARM executable and adventure trace. Its Linux tests passed independently of the development build tree. The separate Linux tests/failures.c target uses linker-wrapped system calls on disposable profiles. Simulated ENOSPC, a short write, failed file fsync and denied rename each kept the previous 15-coin revision readable after reopening storage and left Save and return on the pause screen with error feedback. A newer version blocked writes. A bad CRC recovered the prior revision, retaining the damaged bank on the next write. Two other slots retained independent balances. These failures were injected on the host only.

## 0.2 journal and skills

Linux native and ASan/UBSan headless runs, SDL virtual controller and offscreen bridge/tower checks passed. The same simulation and migration assertions ran under qemu-arm-static. Includes every landmark, both quest tracks, map pinning, rank limits and effects, real v1 fixture upgrade, protected future records, interrupted writes and the save/restart/continue story. The ARM executable and package passed inspection (highest GLIBC 2.34). No physical run for this revision.

On this host's NVIDIA offscreen driver at 480 wide, unpaced with dummy audio, the accelerated route recorded 1,411 play frames at median/p95/p99/worst 0.133/0.166/0.216/1.718 ms. Thirty transition frames measured 0.140/0.229/0.242/0.242 ms. First frame 105.31 ms, process high-water 135,300 KiB, maximum save 0.080 ms in temporary storage. The driver can queue work. These timings measure the host loop and submission.

## 0.3 characters, camera and painted valley

Desktop ASan and UBSan verified mesh bounds on 432 traveler poses and 20 resident models at two distances. Reviewed the movement frames and dialogue camera, first-person setting and character customization captures. The save/restart route now tests appearance as well. Native, sanitizer and ARM emulation runs found connected approaches for all 34 interactions on a half-metre grid. The ARM package passed ABI and checksum checks.

NVIDIA offscreen, 480 wide, dummy audio, no pacing, 1,396 gameplay frames on the same command stream. Costs are host submissions. Ground rendering and actor visibility were measured in sequence.

| Pass | Median tris | Median draws | Peak KiB | Median ms | p95 | p99 | Max |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Updated models | 25,329 | 26 | 135,860 | .157 | .259 | .296 | 1.348 |
| RGB565 ground | 30,791 | 25 | 139,932 | .157 | .264 | .288 | 2.420 |
| Ground culling, batched draws, actor culling | 19,849 | 14 | 139,236 | .096 | .198 | .222 | 4.018 |

The last pass measured 34 transition frames at .134/.196/.218/.218 ms, first frame 80.95 ms, maximum temporary save .076 ms. The slowest play frame warrants monitoring. Of 26 paired screenshots, 22 were unchanged. Four changed in small distant wildlife areas. A read-only check on the GA36-MB A23 found the supervisor's application group populated. No on-device performance result for these changes yet.

## Brindlewick activities

The village and market routes exercise trading, gathering, recipes, weapon improvements and fishing with directional and button commands. Linux, ASan/UBSan and ARM emulation passed. The fishing checks cover early and missed bites, retry, catch limits, all three difficulty modes, a held button after landing and persistence of the catch. Reviewed the float, hook, reeling and record screens at 640×480.

## 0.4 homes and interiors

All seven pantry supplies round-tripped between pack and storage with capped transfers in both directions. Verified wardrobe cancellation, persistent wardrobe changes, preview cancellation and saved furnishings. The command route visits the inn, cottage and loom. Reviewed renders of the rooms, clothing previews and UI at 640×480. Fixed blocked views of the copper pot and the windowsill. Native, ASan/UBSan, ARM emulation, executable inspection and standalone packaging passed.

[Desktop 480-wide paced CSV](../benchmarks/desktop/0.4-480-paced.csv.gz) was recorded before the last windowsill camera adjustment. Ran with CPU_LIST=0,1 WIDTHS=480 PACE=--tekko, NVIDIA offscreen, dummy audio. Median/p95/p99/worst over 1,439 play frames were 18.139/18.153/18.485/19.108 ms and 40 transition frames 18.139/18.197/18.326/18.326 ms. Startup to first frame 101.25 ms, host high-water 140,440 KiB, max save 0.262 ms. This measures desktop pacing. No physical performance result for this revision.

## 0.5 The Hush Below

The 2,484-frame desktop command stream starts with a new profile, saves to title, loads the traveler, explores both wings, lights the old clock and returns to Brindlewick with Cinder. The final reload checks both seals and the earlier inventory and quest assertions. Native, ASan/UBSan and QEMU ARM runs passed, including the reverse order, unarmed exits, a wrong step, two mid-puzzle reloads, all 32 mirror settings, the only valid path to the lens, v1/v2 upgrades and connected approaches to all 54 sites. Reviewed the dungeon views and the maps, moved the beam above head height and corrected the overlay position.

Linux NVIDIA offscreen with dummy audio, 480 pixels wide, unconstrained, unpaced. The 2,274 play frames measured median/p95/p99/worst .084/.181/.207/2.225 ms and 67 transitions measured .117/.203/.217/.217 ms. Startup 641.09 ms, peak process RSS 141,184 KiB, max temporary save .091 ms. GPU work may still be queued. ARM hard-float packaging passed the symbol and SHA-256 checks.

## Companion checks

Tested both dragon choices, travel and town healing effects, all five bond levels, nickname limits and saving, both friends together through 3,700 movement ticks and 240 creature poses. The separate lamp route walks from character creation to adopting and naming Reed, shopping, lighting the lamp and reloading with the friend still present, entirely unarmed. Linux, sanitizer, ARM emulation and package checks passed. Reviewed the egg, wing motion, choice, trail, name editor and portraits. The last read-only supervisor check on the GA36-MB A23 still showed a populated application group. Logged out without staging changes.

## 0.6 Wildwood encounters

The hunt replay guards against an imp, opens the chest, dodges the hound, evades a glasswing, uses the bow and reloads with all three victories and 36 coins. The bell replay now jumps an expanding shock wave. Linux, ASan/UBSan, QEMU ARM and package checks passed. Reviewed attacks in the woods and vault, lifted the close combat camera, removed tree interference and corrected foot placement. Tested 720 opponent poses for finite coordinates and body bounds. A pillar blocked melee, both directions of missile fire and shock damage. The keeper successfully planned around it. Separate checks cover timed guard, ordinary block, knockback, invulnerability, assisted aim, manual aim and delayed projectile hits.

[Unpaced 480-wide Linux CSV](../benchmarks/desktop/0.6-480.csv.gz) uses the NVIDIA offscreen driver and dummy audio. Median/p95/p99/worst were .092/.200/.233/2.396 ms across 2,307 play frames and .107/.196/.255/.255 ms across 71 transitions. First frame 114.23 ms, peak host RSS 141,212 KiB, max save .075 ms. The graphics driver can queue work. These are desktop frame intervals. The 0.6 build has not been run on a console.

The extended hunt route visits Veil after quieting both flares, then Fen twice, and returns with 52 coins and long stride after another reload. The score route uses no weapons. It finds both records, meets Una and Pip, plays a wrong note, returns to title between phrases and completes the song. Checked each phrase, the visible pipes, free play, dusk and morning, crop and harvest timing, rewards and migration of the previous three formats. Linux, ASan/UBSan and QEMU ARM pass. Audio pitch events were checked in simulation. A listening test on physical speakers is still needed.

## 0.7 The old roads

Linux, ASan/UBSan, ARM functional emulation and package verification passed. Checked connected approaches to 67 sites, region-specific map state, v1–4 profiles and refusal to overwrite a future area. The roads command route uses two gates in each direction, visits both mills, fishes in Windmere, gathers honeycomb and glass and verifies the journal after returning home. Reviewed the initial views, rounded the apples, cleared a blocked trail, corrected the pond name and recaptured the maps and river.

[5,063-frame Linux travel CSV](../benchmarks/desktop/0.7-roads-480.csv.gz), 480-wide NVIDIA offscreen, unpaced with dummy audio. Play median/p95/p99/worst across 4,782 frames were .073/.171/.213/1.966 ms. The 32 transitions were .087/4.990/10.051/10.051 ms. Eight landscape builds and uploads took 3.192/9.820/9.820/9.820 ms of host elapsed time. This includes the title returns and reloads. GPU work can complete later. Startup 86.75 ms, peak process RSS 166,416 KiB, max save .089 ms. This desktop high-water exceeds the target typical RSS, while each current outdoor mesh is at most 3,144 KiB. No 0.7 physical measurement.

## 0.8 A Shadow for Rowan

The Linux, sanitizer and ARM emulation tests passed, including 72 reachable interaction sites, v1–5 upgrades and two complete circuits with no repeat quest reward. The ride trace starts with a new character, collects an apple out of order, uses Save and return in the orchard and halfway round the course, remounts after canceling, sets a record and crosses both roads on Rowan. Its 2,408-frame Linux graphics replay reached Bellwater on foot with 55 XP. Inspected the saddle, Ama, foreground flags and orchard. Hid distant gates to clear the starting line. The pose test sampled 180 sunhart and rider pairs. No physical controller or panel check of this version.

## 0.8 Field guide

The wild route draws four species through normal commands, reads the book and checks that Ivi teaches Quiet Step once. A guarded approach to the stone hound at seven metres avoided its notice only with Quiet Step. Both approaches triggered notice at three metres. The 2,345-frame desktop replay reached the healer with 67 XP. Inspected the observation view, guide pages and character close-ups. Corrected two indoor dens, a foreground obstruction and sunhart footing on sloping ground. Tests now include 384 wildlife poses, 48 foot placement grades, a v6 riding record and a future tracked quest with a readable older bank. Linux, ASan/UBSan, QEMU ARM and package verification passed. Real hardware is still on 0.1.

## 0.9 Bellwater and the Counting House

Linux, ASan/UBSan, ARM emulation, ELF and archive checks passed. The route tests 69,632 pipe layouts against independently specified solutions, solves the west side before speaking to Orla, resumes a partial circuit, uses hints on the east side, crosses six times, sets the bells out of order, tries the reward twice, then leaves and reloads in Bellwater with 12 coins and 125 XP. Tests cover all 88 site approaches, including ferry connections. Reviewed the actual map, waterfall and crossing images and corrected label margins, markers, foreground spray and camera collision with the dial. Automated frames check the star and traveler remain visible.

[2,562-frame desktop CSV](../benchmarks/desktop/0.9-river-480.csv.gz) from `ROUTE=river WIDTHS=480 ./build.sh benchmark` on Linux, unpaced NVIDIA offscreen with dummy audio. Play median/p95/p99/worst were .110/.191/.225/1.675 ms over 2,094 frames. The 64 transitions were .148/3.601/5.573/5.573 ms. The 13 landscape transfers took 2.933/5.330/5.330/5.330 ms of host time. Startup to first frame from SDL video initialization was 100.15 ms. Maximum resident size 147,332 KiB and longest journal write .096 ms. These include desktop driver overhead and asynchronous submission. No on-device result for this version.

## 0.9 Music, atmosphere and recording

The Linux release mixer rendered all 818.45 seconds of the eleven scores at full gain in .417 CPU seconds. No music slot was stolen or sample limited in those isolated pieces. The sample bank is 938,222 bytes. The live mixer state is 33,912 bytes on x86-64 and 33,716 bytes on ARM. The timing excludes SDL, display and recording I/O. Linux sanitizers and QEMU ARM passed the same loop, pitch, mute, voice pressure and buffer partition checks. The first pitch run showed too much of the lower octave on the highest chime. Reduced its backing part and checked all four again. Explicitly enabled assertions under the Zig release build. A desktop roads run with a deliberately missing audio driver also succeeded.

[River capture](shots/river.mp4) uses the same mixer as play. The original was 2,562 frames at 30 Hz. The repository copy is 20 Hz, 640×480. FFprobe reports 85.400 s for both tracks. FFmpeg measured −24.9 LUFS integrated and −4.9 dB true peak on the encoded file. This supersedes silent video export. Speaker balance and perceived comfort on Tekko remain untested.

## 0.10 Three Little Suns and new character rigs

The snow route travels to the White Spine, interrupts a glide, reloads from a completed stop, resets to the pier without losing a light, wakes Rime, rings the gong twice and returns to Windmere with 64 XP. The hint solver finished from all 198 reachable combinations of stop and light set. Verified connected approaches to 96 sites. Native Linux, ASan/UBSan, QEMU ARM, ELF and package checks passed, including v1–7 saves, future version refusal, wardrobe cancellation, restyling and reload.

Checked 432 traveler and 28 resident poses, with a peak of 2,100 triangles in the sampled poses. Tests measure stance slip at three speeds, leg continuity on 64 grades, hand placement, dodging, braking and the jump buffer. Reviewed all fourteen conversations and seven sets of creator looks from the front, close up and behind. Frame checks include both eyes, the skater and Rime waking. The [desktop video](shots/snow.mp4) comes from a 30 Hz replay with the game mix, downsampled to 20 Hz for distribution.

[2,867-frame Linux CSV](../benchmarks/desktop/0.10-snow-480.csv.gz) at 480 pixels wide, CPU_LIST=0,1, NVIDIA offscreen and dummy audio, unpaced. Play median/p95/p99/worst intervals were .109/.215/.242/2.003 ms across 2,566 frames. The 24 transitions measured .153/4.646/5.969/5.969 ms. Five landscape uploads took 2.760/5.654/5.654/5.654 ms on the host. First frame 88.02 ms, peak desktop RSS 151,740 KiB and longest temporary save .082 ms. Work on the GPU may finish asynchronously. This version has no physical handheld timing.

On the [half-refresh replay](../benchmarks/desktop/0.10-snow-half.csv.gz), with the same CPU list (two sibling hardware threads) and PACE=--half, play intervals were 36.278/36.494/36.929/2713.133 ms and transitions were 36.278/36.346/36.818/36.818 ms. Three play frames spent 2.58 to 2.71 seconds in drawing. None included a save or area change. The stalls warrant a separate driver and scheduling investigation.

The [synchronized comparison](../benchmarks/desktop/0.10-snow-half-sync.csv.gz) used the same inputs with SYNC_GPU=1 and PACE=--half. Play measured 36.278/36.681/37.001/37.626 ms and transitions 36.278/36.705/37.235/37.235 ms. The additional glFinish wait measured 1.806/2.381/3.497/4.055 ms across all frames, with 135,472 KiB peak RSS. That run did not reproduce the stalls. A single comparison cannot identify their cause. Ordinary play never forces this wait.

## 0.11 Weapons and handling

Linux, ASan/UBSan, ARM emulation, ELF and package checks passed. Automated combat checked a single edge press, held and buffered three-hit chains, timeout, late side contact, a miss behind the traveler, dodge direction retained during recovery, countering with a bow equipped, projectile release, damage and adjacent cover. The seven move views left the live fight unchanged. Tests capture distinct weapon previews, a sword strike, bow draw and cast. The pose run peaked at 2,342 triangles after simplifying the quiver and shield. The initial effect on a thrust ran outside the intended reach and was trimmed.

Reviewed the 640×480 game captures in the pack, from several angles in the guide and during the hunt. Moved the pack camera, changed the grip for inspection and joined the light trail to the weapon tip. Controller feel and feedback still need physical playtesting.

## 0.12 The Feather Guard

Spar uses normal controller commands to create a traveler, visit Talla, compare all three weapons, replay seven moves, climb the High Watch, read the map, earn four feathers out of order, interrupt a timed attempt and finish a rematch with a riposte. The 6.37 s result is simulation time for that attempt. After returning to the village and reloading, the route checks 12 coins, 35 XP, full health and the best time. Unit coverage includes crossing the bow ring in both directions during flight, dodge beyond reach, repeated close shots, unarmed directions and safe practice. The save tests upgrade v1 through v8 and reject a future v10. Screenshots prompted changes to the training camera, notice position and obstructing hourglass. Image assertions check the target, raised glove and rematch timer.

[Desktop CSV](../benchmarks/desktop/0.12-spar-480.csv.gz) from the 1,561-frame rehearsal before the final dodge-credit change. Linux NVIDIA offscreen, dummy audio, CPU_LIST=0,2 WIDTHS=480 ROUTE=spar SYNC_GPU=1, unpaced. First frame 90.51 ms. The 1,030 play intervals measured median/p95/p99/worst 0.181/0.373/0.482/2.168 ms. The 21 transitions measured 0.247/0.392/0.520/0.520 ms. Median simulation/draw/present times in play were 0.006/0.168/0.003 ms. Peak RSS 131,284 KiB, peak save 0.084 ms. The [reviewed clip](shots/spar.mp4) uses 30 video frames per simulated second and the in-game mono mix.

The final desktop suite, sanitizer checks, virtual pad, QEMU ARM simulation and mixer passed. Zig built the ARM hard-float package and the archive passed its file checksums. The physical GA36-MB reported a running application at 22:19 UTC on 19 December. The session logged out without replacing the installed 0.1 preview. No 0.12 hardware performance is inferred from this run.

## 0.13 Clothes of the four roads

Spar, ride, river and snow each unlock a different outfit, preview both sides through the journal, equip and read back the save. The tests measure incoming damage, guard window, on-foot speed and energy use, mana cost and recovery, cheaper rolls and arrow damage. An unearned outfit is rejected. An unknown outfit ID in either bank blocks writing. Verified Linux native, ASan/UBSan, virtual controller, offscreen image tests, ARM headless QEMU and the ARM package manifest.

Reviewed [Feather Guard](shots/feather-guard.png), [Windmere Post](shots/mailbag.png), [Glassbinder](shots/glassbinder.png) and [Stormweave](shots/stormweave.png). The outfit gallery exercises zoom, rotation, all five fronts and backs and the real journal. The 320-wide image test uses long hair and compares the clothing area pairwise. Pose bounds passed for 2,160 traveler samples and 28 villagers with a peak of 2,346 triangles across those tests. This budget applies to the sampled gameplay figures. The fitting view uses a more detailed cut.

## 0.14 Footwork and combat framing

Linux native and ASan/UBSan tests, the SDL virtual pad, offscreen graphics, QEMU ARM simulation and mixer, hard-float ELF checks and package checksums passed. Verified grounded ankle positions for 16 dodge directions and wrist and blade continuity across all 25 input timings between cuts. The forward foot remains planted through the held combo. The scripted practice rematch still takes 6.37 s. Reviewed 320 and 480 wide recordings of the woodland, watch and vault fights. The helmet and cloak tests now cover their separate regions in [the guardian frame](shots/brass.png). The [14.4 s montage](shots/footwork.mp4) uses four excerpts from the spar and hunt command routes with game audio.

[1,588-frame desktop run](../benchmarks/desktop/0.14-spar-480.csv.gz) from `CPU_LIST=0,2 SYNC_GPU=1 ROUTE=spar WIDTHS=480 ./build.sh benchmark` on Linux, unpaced NVIDIA offscreen and dummy audio. The 1,030 play intervals measured 0.183/0.370/0.404/2.078 ms median/p95/p99/worst including the GPU wait. The 23 transitions measured 0.242/0.391/0.506/0.506 ms. First frame came at 116.81 ms. Peak process RSS was 131,084 KiB and the longest save was 0.092 ms. These are desktop measurements.

GA36-MB A23 reported a running application at 22:38 UTC on 19 December. The serial preflight logged out without installing anything. Last verified on-card preview remains 0.1.

## 0.15 Sunmarks

Verified Linux native, ASan/UBSan, virtual controller, graphics, ARM simulation and mixer in QEMU, ARM ELF checks and the standalone package. The inscribe replay earns four feathers, equips Slipcut and Amber Eye, returns from title, checks a rising cut and long shot, parries under Bell Ward, buys ingredients, cooks in two places, jumps again in the air, takes a hit and uses Hearthfire. Three reloads verify both marks, the four teas, full health, 8 coins and 70 XP by the end. The move tests sample both new animations. The image check covers the paired marks at 320 wide. Added unknown IDs in both slots to the incompatible-bank tests.

[1,842-frame Linux CSV](../benchmarks/desktop/0.15-inscribe-480.csv.gz) from `CPU_LIST=0,2 SYNC_GPU=1 ROUTE=inscribe WIDTHS=480 ./build.sh benchmark` with NVIDIA offscreen, dummy audio and no pacing. Play median/p95/p99/worst measured 0.234/0.372/0.398/2.296 ms over 1,592 frames with GPU wait included. The 48 transitions measured 0.269/0.381/0.507/0.507 ms. First frame took 119.92 ms, peak process RSS was 131,220 KiB and the longest save took 0.099 ms. No 0.15 handheld measurements yet.

## 0.16 First-person equipment

Native, ASan/UBSan, virtual controller, EGL offscreen image checks, ARM headless simulation and mixer in QEMU, ELF verification and standalone packaging passed. Visor inputs use the real Settings screen after reaching the High Watch. The replay ends with the same rewards as inscribe. Reviewed the bowstring, shield back, uphill hound, guardian, skill moves and sword at the parapet. The view from the rail exposed a gap beneath the towers. Added the lower town and checked the wall route again at 320. The instrumented pose test covered 2,382 first-person views up to 2,076 triangles in the equipment batch. [Desktop recording with game audio](shots/visor.mp4).

[1,851-frame desktop CSV](../benchmarks/desktop/0.16-visor-480.csv.gz) from `CPU_LIST=0,2 SYNC_GPU=1 ROUTE=visor WIDTHS=480 ./build.sh benchmark` on Linux, unpaced NVIDIA offscreen, dummy audio. The 1,592 play intervals measured 0.190/0.362/0.393/2.281 ms median/p95/p99/worst with GPU wait. The 52 transitions measured 0.209/0.374/0.502/0.502 ms. First frame 91.27 ms, peak RSS 131,244 KiB, longest save 0.078 ms. No 0.16 handheld timings. The supervisor was still reporting an active application at 17:11 Central on December 19. The serial session ended without installing.

## 0.17 Folding cuffs

Passed the Linux suite, sanitizers, virtual controller, offscreen rendering, ARM headless and mixer runs in QEMU, ELF validation and package checks. Added 117 exchanges including a primary or quick action at each of 13 swap timings, repeated fire, rapid reversal and recovery into a parry. The field guard first cost 2,880 triangles in one sampled pose. After simplifying the backplate, cuffs and hair at game scale, 420 outfit, hairstyle, gear finish and guard combinations plus the regular pose sweeps peaked at 2,339 triangles. First-person checks sampled 2,802 poses with a 2,044 triangle peak. Reviewed field haircuts from both sides, guard, exchanges, clock and quick releases.

[Desktop spar replay](../benchmarks/desktop/0.17-spar-480.csv.gz) using `CPU_LIST=0,2 SYNC_GPU=1 ROUTE=spar WIDTHS=480 ./build.sh benchmark`. Linux NVIDIA offscreen with dummy audio and no pacing. The 1,030 play intervals measured 0.180/0.363/0.389/2.102 ms median/p95/p99/worst with GPU wait. The 23 transitions measured 0.244/0.388/0.493/0.493 ms. First frame 467.84 ms, peak RSS 131,464 KiB and longest save 0.078 ms. Hardware testing remains open.

## 0.18 The Tin Parade

Native, sanitizer, controller, offscreen 320 and ARM headless QEMU checks passed. The new parade route earns all four feathers, pauses mid-act, saves, reloads, loses, wins each act without dropping a ribbon, repeats Bolt, reloads the shield and returns a projectile for 26 damage. It finishes with 53 coins and 100 XP. A separate test takes the stairs out of a live act at all three difficulties. Checked nine earlier save versions, impossible prize combinations and protection against future formats. The pose suite sampled 1,080 opponent frames including the new Rook. Reviewed playbill, lane, fan, leap, shield, drum and map. Reduced model scale after an early capture cut off a kite wing. The new 51.0 s musical cue peaked at 13 music voices with no stolen voices or limited samples in the mixer test. [Desktop replay excerpt with sound](shots/parade.mp4).

[Desktop parade CSV](../benchmarks/desktop/0.18-parade-480.csv.gz) from `CPU_LIST=0,2 SYNC_GPU=1 ROUTE=parade WIDTHS=480 ./build.sh benchmark` on Linux, NVIDIA offscreen with GPU wait, unpaced and dummy audio. The 1,865 play intervals measured 0.179/0.341/0.385/2.204 ms median/p95/p99/worst. The 39 transitions measured 0.190/0.406/0.468/0.468 ms. First frame 91.84 ms, peak RSS 131,520 KiB, longest save 0.104 ms. The hard-float package passed its ELF and manifest checks. No 0.18 physical measurements.

## 0.19 A morning in Brindlewick

Linux, sanitizers, virtual pad, offscreen, ARM headless simulation and mixer under QEMU, hard-float ELF and package checks passed. The pose suite exercised 1,484 working and greeting poses across 14 residents. The combined villager and traveler sweep peaked at 2,319 triangles. Measured all three hammer contacts over a 288-tick cycle within 2 mm of the reference height. The mixer test checks a near, distant and inaudible strike. Reviewed the seven [hairstyles](shots/hair.png), props and gestures, including [the forge replay](shots/forge.mp4) and 320-wide first-person captures. No save change.

[Desktop adventure CSV](../benchmarks/desktop/0.19-adventure-480.csv.gz) from `CPU_LIST=0,2 SYNC_GPU=1 ROUTE=adventure WIDTHS=480 ./build.sh benchmark` on Linux with NVIDIA offscreen, GPU wait included, dummy audio and no pacing. Over 2,384 play intervals median/p95/p99/worst measured 0.195/0.392/0.455/2.242 ms. The 71 transitions measured 0.220/0.379/0.603/0.603 ms. First frame 2001.31 ms on this run, peak RSS 132,828 KiB, longest save 0.102 ms. An unpinned village recording started in 89.10 ms. The supervisor showed a running application on December 19 at 17:57 Central. Logged out without installing 0.19. Physical play and performance remain untested for this build.

## 0.20 A bell you can carry

Linux native, ASan and UBSan, SDL virtual pad, offscreen GLES, headless ARM simulation and mixer under QEMU, hard-float ELF and package checks passed. Foundry buys ingredients with the lantern reward, uses Talla's forge, switches gear and replays both attacks. It reloads with the maul, tries both views at the High Watch and earns 35 XP and eight coins near the tower. Another reload verifies 110 XP, nine coins, 11 Crafting points and the weapon. Save fixtures cover versions 1 through 10 and current invalid ownership.

Combat tests sample 35 release times, 56 guard or dodge cancels, depleted stamina, pillar cover, duplicate payout prevention and 156 weapon exchanges. The two-hand test checks hand contact, the stance at impact and the Half swing direction. The first-person check measured 2,094 triangles at peak in 3,761 poses. Another 192 poses cover four creatures turning into light. At width 320 the replay checks the release cue, hound visibility, ring, embers and stable reward position. [See the hit](shots/woods.png) or [watch the 27.6-second desktop clip](shots/maul.mp4).

[1,630-frame desktop CSV](../benchmarks/desktop/0.20-foundry-480.csv.gz) from `CPU_LIST=0,2 SYNC_GPU=1 ROUTE=foundry WIDTHS=480 ./build.sh benchmark`. Unpaced Linux NVIDIA offscreen, dummy sound. First frame took 2,173.96 ms including startup. Median, p95, p99 and maximum were 0.325 / 0.413 / 0.474 / 2.158 ms across 1,383 play frames and 0.301 / 0.441 / 0.460 / 0.460 ms across 34 transitions. Median simulation, drawing including GPU wait and swap took 0.016 / 0.301 / 0.003 ms in play. The run peaked at 133,224 KiB RSS, 51,675 triangles, 23 calls and 0.092 ms per save. These measurements include host driver costs. Hardware timing remains unverified for this build.

## 0.21 Letters from the Night

Linux native, ASan/UBSan, SDL virtual pad, offscreen rendering and ARM headless QEMU tests passed. The kite replay starts at the first traveler, walks the roads, skates on Mirror Lake and takes off with Rime. It reads the wrong letter, tries the cold hearth, delivers all three letters without repeat payouts, lights the hearth, collects all twelve feathers by stick, lands two ways and reloads four times. Ends back in the sanctuary with 169 XP. Unit tests cover all six delivery orders, a descent with undelivered mail, the ceiling, wind boundary and illegal flight records. Image checks at 320 cover rider visibility, island approaches, fire and the gold and violet wing reward. The 420-pose flight pass peaked at 4,218 triangles for mount and rider. The thirteen pieces mixed 933.07 seconds without voice stealing. The 0.21 ARM executable has SHA-256 `a381c8fc0425e39532437ff1fc98c55398c01e3a623d418e3ba7b8abf5a3a2ca`, hard float and maximum GLIBC 2.34. No 0.21 physical measurements.

[5,406-frame desktop CSV](../benchmarks/desktop/0.21-kite-480.csv.gz) from `CPU_LIST=0,2 SYNC_GPU=1 ROUTE=kite WIDTHS=480 ./build.sh benchmark`. NVIDIA offscreen, unpaced with dummy sound. First frame 117.94 ms, peak RSS 139,640 KiB, slowest save 0.097 ms. Eight landscape uploads cost 2.528 ms median and 4.782 ms worst. Flight submitted a median 25,796 triangles and six draws.

| Phase | Frames | Median ms | p95 | p99 | Worst |
| --- | ---: | ---: | ---: | ---: | ---: |
| Play | 4,361 | 0.211 | 0.320 | 0.381 | 2.795 |
| Flight subset of play | 1,923 | 0.214 | 0.237 | 0.290 | 2.218 |
| Transitions | 79 | 0.225 | 3.129 | 5.238 | 5.238 |
| Menus | 965 | 0.217 | 0.242 | 0.303 | 2.207 |

## 0.22 The Sunstring Trail

Linux, ASan/UBSan, SDL virtual pad, 320-wide offscreen image checks, QEMU ARM headless and mixer, ELF verification and packaging passed. The bow tests cover 89 release timings, 267 cancels, a 20-second hold, piercing at rank two, a post, 48 clear disk edges, all six signal orders and both aim settings. The trail replay includes short and off-disk shots, a repeat hit, two reloads, both cameras, a held trigger after a dodge and the visit to Fen. Peak travel pose 2,345 triangles and first person 2,094. The [23-second reel](shots/sunstring.mp4) cuts together five excerpts from the 3,424-frame replay.

[Desktop CSV](../benchmarks/desktop/0.22-trail-480.csv.gz) from `CPU_LIST=0,2 SYNC_GPU=1 ROUTE=trail WIDTHS=480 ./build.sh benchmark`. NVIDIA offscreen with dummy audio, unpaced, GPU completion included. First frame 117.71 ms, peak RSS 139,644 KiB and writes up to 0.098 ms. This run does not measure Tekko performance.

| Phase | Frames | Median ms | p95 ms | p99 ms | Worst ms |
|---|---:|---:|---:|---:|---:|
| Play | 3,291 | 0.246 | 0.413 | 0.443 | 2.799 |
| Transitions | 27 | 0.298 | 4.568 | 5.083 | 5.083 |
| Menus | 105 | 0.172 | 0.236 | 0.396 | 0.401 |

## 0.23 Sunwheel and footwork

The native and sanitized suites, SDL virtual controller, 320-wide offscreen checks, headless ARM QEMU run, audio tests, ARM ELF inspection and package verification passed. The spar replay wins a rematch, reaches Blades two, lands Sunwheel, studies the turn in slow motion, changes direction behind a shield and reloads. [Watch the desktop replay](shots/sunwheel.mp4). Hardware execution of this version remains unverified.

* The flat-ground gait sweep at eight speeds, 32 headings and 96 samples per boot found 7,660 ankle crossings in 49,152 samples on the previous gait. With the new stride curves there were none. The narrowest spacing was 0.234 m. Peak horizontal ankle drift in a steady support phase fell from 0.37909 m to below 0.00001 m. Slopes and sudden input changes are separate cases.
* Across 448 scripted guarded reversals, the peak one-tick horizontal ankle displacement measured 0.7161 m before easing and 0.1395 m after. The maximum toe turn was 0.1200 radians. The Sunwheel pivot radius was 0.0004 m and peak error between the tip and the damage bearing was 0.0121 radians.
* Combat checks cover 180 headings, all 44 projectile timings, a pillar, three simultaneous opponents, counter priority, low stamina and a held input. Frame checks verify visible arcs in the arena and the guide. The pose sweep includes 3,863 first-person samples at up to 2,094 triangles. The existing traveler set peaked at 2,345 triangles.

[Desktop spar CSV](../benchmarks/desktop/0.23-spar-480.csv.gz) from `CPU_LIST=0,2 SYNC_GPU=1 ROUTE=spar WIDTHS=480 ./build.sh benchmark`. NVIDIA offscreen, unpaced, dummy audio, GPU completion included. First frame 88.97 ms after SDL initialization, peak RSS 133,816 KiB and peak save 0.111 ms. This run measures the desktop driver and replay.

| Phase | Frames | Median ms | p95 | p99 | Worst |
|---|---:|---:|---:|---:|---:|
| Play | 1,104 | 0.183 | 0.387 | 0.421 | 2.045 |
| Transitions | 27 | 0.212 | 0.432 | 0.476 | 0.476 |
| Menus | 885 | 0.171 | 0.206 | 0.225 | 0.804 |

## 0.24 A Quilt of Voices

Passed native and ASan/UBSan tests, SDL virtual controller checks, NVIDIA offscreen screenshots, qemu-arm-static headless and mixer runs and package verification. The 2,648-frame quilt replay asks nine people for eleven memories, holds conversations open, checks the new coat and a different stitch, refreshes stamina at full health and reloads with 25 XP and no main quest flags. All 16,384 speaker subsets were checked against the eligibility rule. The migration suite loads versions 1–13, rejects mismatched patches and protects newer saves. The first attempt to interview Ivi was intercepted by wildlife sketching. The same route now checks the corrected priority.

The first field garment took the busiest traveler sample to 2,497 triangles. Simplified tassels, cuffs and collar brought this to 2,377 over 3,456 samples, under the unchanged 2,400 limit. The speaker run checked 16,632 poses with a peak of 2,183 triangles, 324 finger contacts, peak contact error 0.00001 m and largest finger step 0.07129 m. The 320-wide check covers expressions, gestures, fixed subtitles, stitching colors and a passing resident blocking the camera. [27 seconds of the controller run with its original game audio](shots/voices.mp4).

[Desktop CSV](../benchmarks/desktop/0.24-quilt-480.csv.gz) from `CPU_LIST=0,2 SYNC_GPU=1 ROUTE=quilt WIDTHS=480 ./build.sh benchmark` with RTX 2050, 480×360 scene, 640×480 HUD, GPU wait included, dummy audio and uncapped presentation. First frame 94.03 ms from process start, peak RSS 134,980 KiB and longest measured save 0.103 ms. All times below are in ms.

| Phase | Frames | Median | p95 | p99 | Worst |
|---|---:|---:|---:|---:|---:|
| Play | 763 | 0.365 | 0.420 | 0.484 | 2.309 |
| Transitions | 41 | 0.350 | 0.403 | 0.510 | 0.510 |
| Menus | 1,843 | 0.188 | 0.362 | 0.375 | 2.045 |

ARM hard-float package SHA-256 `9586ea1ac1ccd89af37c298eddd8c31ade09a95c14276dbb88440cfe1486bdb3`. The executable requires at most GLIBC 2.34. No 0.24 physical run. The connected handheld's installed executable still matched 0.1 and the application was active at 01:21 UTC on 20 December.

## 0.25 Starweave and staff motion

Passed the native, ASan/UBSan, virtual controller, offscreen rendering, QEMU ARM headless and mixer suites. The 1,302-frame weave route starts a character, earns four feathers, checks the rank gate, earns Magic rank two fighting Copper Bolt, opens the move guide and wins twice against Peal and Chime with a camera switch. Reloads at 70 XP and 33 coins. Tests cover three distinct targets, changing positions, the exact hit ticks, a rank change in flight, manual aim, missed shots, low mana, a perfect guard and a wall between targets. [16.1 seconds of desktop gameplay with audio](shots/starweave.mp4).

On the standing rig the largest one-tick crystal movement during Kindle fell from 1.399 to 0.663 m. At tick 13 the crystal center moved from 0.265 to 0.007 m from the projectile's starting point. The minimum head-to-shaft distance across three staff moves was 0.391 m. The hand, tip, guard hint, braid and fade have 320×240 image checks. The 4,608 first-person poses peak at 2,094 triangles. The traveler check peaks at 2,377.

[Desktop CSV](../benchmarks/desktop/0.25-weave-480.csv.gz) from `CPU_LIST=0,2 SYNC_GPU=1 ROUTE=weave WIDTHS=480 ./build.sh benchmark` on the Linux RTX 2050 with GPU wait, unpaced presentation, 480×360 scene, 640×480 text and dummy audio. First frame 91.18 ms, peak RSS 133,976 KiB, longest save 0.096 ms. Frame times in ms.

| Phase | Frames | Median | p95 | p99 | Worst |
|---|---:|---:|---:|---:|---:|
| Play | 1,027 | 0.183 | 0.389 | 0.429 | 2.085 |
| Transitions | 40 | 0.188 | 0.378 | 0.466 | 0.466 |
| Menus | 234 | 0.176 | 0.220 | 0.443 | 0.837 |

Standalone ARM hard-float package SHA-256 `5b9e32ebb6af1f5505ec95ed6dae12943e675cb4d5b1f28842a688997b359fd2`. Highest GLIBC symbol version 2.34. No physical run of this package during these tests.

## 0.26 A Light at Every Door

Passed native, ASan/UBSan, SDL virtual controller, offscreen, save interruption, migration, ARM headless and mixer QEMU tests. The [forest recording](shots/blackroot.mp4) is cut from the 3,751-frame game route. It starts unarmed, crosses two arches, pauses and abandons a ride, misses a target, catches 20 sparks, repeats the last door, visits Wick twice and continues with 34 coins and 80 XP. All four courses passed both analog and D-pad command tests on all three difficulty settings. First lighting before talking to Wick also passes. The image checks at 320 cover Wick, high spark, leaf, lit bakery and the [remembered city](shots/miniature.png). The 15 pieces mix for 1,065.18 seconds. The two new ones peak at 10 and 12 music voices, with no music voice steals or peak limiting in their individual full-volume renders.

[Desktop CSV](../benchmarks/desktop/0.26-forest-480.csv.gz) from `CPU_LIST=0,2 SYNC_GPU=1 ROUTE=forest WIDTHS=480 ./build.sh benchmark` on the RTX 2050. Unpaced, 480×360 internal, 640×480 output, offscreen, driver wait included. First frame 2,057.09 ms from startup. Values below in ms.

| Group | Median | p95 | p99 | Max |
|---|---:|---:|---:|---:|
| Play, 3,402 frames | 0.220 | 0.320 | 0.396 | 2.204 |
| Blackroot play, 2,462 frames | 0.225 | 0.262 | 0.321 | 2.204 |
| Transitions, 32 frames | 0.288 | 5.321 | 5.752 | 5.752 |
| Landscape uploads, 8 | 3.712 | 5.328 | 5.328 | 5.328 |

Peak save 0.105 ms. Median play RSS 140,808 KiB exceeds the 128 MiB target on this host. Peak 141,900 KiB. Blackroot's static mesh has 67,594 triangles and occupies 3,168 KiB. Median 33,514 submitted triangles and 18 calls, peak 55,864 and 23. The standalone hard-float ARM package passed dependency, interpreter, symbol and file checks. No physical 0.26 test. The development unit was running 0.1 at the last read-only inspection.

## 0.27 A Letter to Yesterday

[24 seconds of the route](shots/leafwing.mp4). Native, ASan/UBSan, virtual pad, offscreen, migration, damaged bank, QEMU ARM headless and mixer suites passed. The 5,856 frames include a mid-flight save above Wick with a return to clear ground, both cameras, three petals, cancel, both replies, two colors and a single 25 XP payout. The continued profile has 34 coins and 105 XP. Unit cases also cover reversed petal order, short and held jumps, Updraft, action cancels and clearance recovery. At 320 the graphics checks cover both visible halves of the mantle through foliage, both grips, launch, picture choices, reply and dyes.

[Desktop CSV](../benchmarks/desktop/0.27-glide-480.csv.gz) from `CPU_LIST=0,2 SYNC_GPU=1 ROUTE=glide WIDTHS=480 ./build.sh benchmark` on the RTX 2050, offscreen, unpaced, 480×360 to 640×480. First frame 120.53 ms from startup. Filesystem and driver cache state uncontrolled. Wait for GPU included. Durations in ms.

| Group | Median | p95 | p99 | Max |
|---|---:|---:|---:|---:|
| Play, 5,312 frames | 0.225 | 0.290 | 0.379 | 2.364 |
| Blackroot play, 4,372 frames | 0.229 | 0.270 | 0.316 | 2.364 |
| Transitions, 54 frames | 0.246 | 4.884 | 5.796 | 5.796 |
| Landscape uploads, 12 | 3.680 | 5.366 | 5.366 | 5.366 |

Peak save 0.165 ms. Peak RSS 142,388 KiB. Blackroot play reached 55,967 submitted triangles and 23 calls. Hard-float ARM package passed ELF and manifest checks. No physical 0.27 execution. The last inspection found the development unit busy in 0.1.

## 0.28 Kestrel

[Sunsteel in motion](shots/kestrel.mp4). Native, ASan/UBSan, virtual pad, offscreen graphics, QEMU ARM headless and mixer checks passed. The fencing test varies height and bearing over 72 cases. The route deals 49 damage to a hound, reloads with 100 health, 120 XP and 27 coins. The pose sweeps initially found 2,158 first-person and 2,445 field triangles. After simplifying rivets and reducing blade facets in the field, 4,649 first-person poses peaked at 2,038 against 2,100 and 3,456 field samples plus 28 action poses peaked at 2,377 against 2,400. The standalone ARM archive passed its ELF, dependency and manifest checks.

[Desktop CSV](../benchmarks/desktop/0.28-kestrel-480.csv.gz) from `CPU_LIST=0,2 SYNC_GPU=1 ROUTE=kestrel WIDTHS=480 ./build.sh benchmark` on the RTX 2050, offscreen, unpaced, 480×360 to 640×480 with GPU wait. First frame in 119.08 ms. Peak save 0.100 ms. Peak RSS 142,100 KiB. Durations in ms.

| Group | Median | p95 | p99 | Max |
|---|---:|---:|---:|---:|
| Play, 4,762 frames | 0.221 | 0.371 | 0.431 | 2.273 |
| Menu, 457 frames | 0.203 | 0.309 | 0.376 | 0.488 |
| Transitions, 54 frames | 0.322 | 4.982 | 7.263 | 7.263 |
| Landscape uploads, 10 | 3.755 | 6.799 | 6.799 | 6.799 |

## Physical 0.28

Installed 19 December (local), 20 December UTC. Standalone build [10f60d9](https://github.com/lukifer23/The-Hollow-Crown/commit/10f60d978803081923faf73a7486d509ad966c32) on the GA36-MB A23. Verified live executable SHA-256 `f29184cc9a9dca8e7fb565681c160b8f9427fe429d5beaba2669ee1c2c947d9c` and 20 files against the manifest. Internal 480×360, 640×480 presentation, KMSDRM swap 1, Mali400 GLES 2.0 Mesa 26.1.8, ALSA and the GA36 pad detected. Each supervised run used its own temporary card directory and returned to the launcher. Verified both CSV transfers by SHA-256 before compression. Timings below in ms.

| Run | Frames | Median | p95 | p99 | Worst |
|---|---:|---:|---:|---:|---:|
| [Story play](../benchmarks/tekko/0.28-adventure-480.csv.gz) | 2,384 | 18.157 | 36.206 | 36.389 | 37.440 |
| Story menu | 205 | 18.156 | 35.634 | 36.167 | 36.958 |
| Story transitions | 71 | 18.177 | 36.213 | 50.290 | 50.290 |
| [Kestrel play](../benchmarks/tekko/0.28-kestrel-480.csv.gz) | 4,762 | 18.182 | 36.255 | 36.990 | 42.908 |
| Kestrel menu | 457 | 18.204 | 36.302 | 37.043 | 39.497 |
| Kestrel transitions | 54 | 18.320 | 93.043 | 96.654 | 96.654 |
| Kestrel landscape builds and uploads | 10 | 69.561 | 90.994 | 90.994 | 90.994 |

Story first frame 2,260.69 ms, RSS peak 28,856 KiB, peak save 31.55 ms, loaded flags 12ff, 61 coins, 180 XP. Kestrel first frame 2,160.92 ms, RSS peak 30,748 KiB, peak save 13.649 ms, loaded flags 80a, 27 coins, 120 XP. Cache state uncontrolled. Slower frames cross the two-refresh budget. Two commands per frame means these replays measure real drawing on hardware but do not reproduce real-time controller input.

The optional [menu](TEKKO.md#home-menu) passed both a staged and installed supervised self-test. The selector, game command, 30 library entries including four native Doom choices, settings and power navigation passed. Only command construction was tested for other games. The process spawned after return to home matched `4e66a06be471ca57b7b0ab13e888d8a28d2c78a004e02cd61aacb3416a8928e2`. The original Lumenwild manifest still passed. Host verification checked every pixel of three home states and exercised all six selector return codes, fallback on a missing game and absent or mismatched menu files. Physical button response, panel readability, sound quality and extended play remain human checks.

## The Long Road · cache baseline

[Same 5,274 Kestrel frames](../benchmarks/desktop/0.29-cache-480.csv.gz) on the offscreen RTX 2050 with the exact saved 0.28 commands, affinity 0,2 and GPU wait at 480×360. First frame 122.27 ms. Play median/p95/p99/max 0.223/0.372/0.416/2.207 ms. Transitions 0.310/0.879/5.086/5.086 ms. After startup, two full uploads and eight hits, versus ten uploads at 0.28. Three occupied outdoor slots. Static mesh payload including interiors 10,723 KiB, terrain texture payload 4,095 KiB, peak process RSS 142,428 KiB. Map CPU and upload intervals measure preparation and submission on the context thread. The GPU wait is a separate column. Base mip levels of all five maps match their previous bytes. These are Linux results. The handheld still runs 0.28.

Native, ASan/UBSan, graphics, virtual pad, storage failure injection, QEMU ARM simulation and audio suites passed. ARM package passed the ELF and checksum checks.

## Continuous Hearthvale

0.29 [Linux Long Road](../benchmarks/desktop/0.29-longroad-480.csv.gz), NVIDIA RTX 2050 offscreen at 480×360, affinity 0,2, GPU synchronization enabled. 9,379 frames starting a new character. 1,116.8 m traveled through 45 cell boundaries. The seven inspections and the return to Brindlewick all replayed through ordinary commands, including a persisted readback. The route produced 138 page builds, 102 evictions and zero landscape changes. At most one page was uploaded per frame. Peaks were 13 visible new close pages plus the original village, 102 outer pages, 11 waiting, 36 resident slots, 188,448 bytes in one upload, 6,005 KiB of regional geometry, 2,773 KiB of regional ground textures, 67,979 triangles and 63 calls. Geometry and paint figures are buffer payloads and exclude the existing landscape slots and driver overhead.

| Measure (ms) | Median | p95 | p99 | Worst |
|---|---:|---:|---:|---:|
| Play, 8,555 frames | 0.185 | 0.232 | 0.350 | 2.291 |
| Transitions, 22 | 0.217 | 0.361 | 0.431 | 0.431 |
| Menus, 801 | 0.183 | 0.210 | 0.440 | 2.057 |
| Page CPU preparation | 0.0363 | 0.0650 | 0.0682 | 0.0709 |
| Page upload submission | 0.0227 | 0.0959 | 0.4306 | 0.4478 |

Startup to first frame 99.85 ms. Peak process RSS 142,640 KiB. Peak save 0.166 ms. No cold cache guarantee. Check vertex throughput, depth precision, stalls and physical controls on Mali-400 before using this as a handheld build. The 0.28 hardware figures above cover different scenes.

Native, ASan/UBSan, virtual pad, audio, graphics and injected storage failures passed. Tests compared 8,160 shared terrain samples, 3,657 tree and rock placements and 3,227.9 m of lane centerlines with 51 cm clearance. The maximum tested surface rise in 20 cm was 28.2 cm. RETURN starts with a real disposable 0.28 Kestrel save, then takes the traveler from the watchtower road across the old bridge to Stone V. Another process verifies the version 17 bank, upgraded blade, progress, appearance, new discovery and idempotent payout. ARM simulation and sound passed under QEMU and the package passed the ELF and manifest checks. No 0.29 physical session.

## 0.30 • Ridge and Crossing

Both routes passed under the native headless runner, ASan/UBSan and ARM QEMU, including saves and restores. The virtual controller, graphics suite, migration from 0.28, audio, injected storage failures and package checks passed. A second desktop run and focused ARM rerun checked the single save confirmation. RIDGE covers 287.9 m on the wing, peaking at 40.2 m of clearance. CROSSING earns the hart and Kestrel, turns at speed, jumps a page edge and saves on both sides. A shot crosses the boundary. The dive from the high ridge returns to a dry save with 27 coins and 178 XP.

Desktop RTX 2050, 480×360, CPU list 0,2, synchronized GPU, uncapped [CROSSING trace](../benchmarks/desktop/0.30-crossing-480.csv.gz). First frame 124.43 ms. Peak process RSS 152,208 KiB. Peak save 0.134 ms. Three remote builds, fifteen hits, one eviction. 76 terrain builds, 40 evictions, peak 36 resident pages, eleven candidates pending and 188,448 bytes uploaded per frame. Peak submitted geometry 68,220 triangles in up to 67 draws. These measurements belong to this desktop run only.

| Measure (ms) | Median | p95 | p99 | Worst |
|---|---:|---:|---:|---:|
| Play, 9,453 frames | 0.226 | 0.395 | 0.457 | 2.326 |
| Transitions, 84 | 0.308 | 0.629 | 5.625 | 5.625 |
| Menus, 506 | 0.206 | 0.341 | 0.418 | 1.007 |
| Page CPU preparation | 0.0341 | 0.0457 | 0.0680 | 0.0680 |
| Page upload submission | 0.0220 | 0.0988 | 0.3748 | 0.3748 |

## Physical 0.30

Second GA36-MB A23, ARMv7 Linux. New installation of 21f473b. The 6,731,721 byte archive had SHA-256 `7581a998f1f89d974c35ef582aa8d7bbdfad109351e91b37b471e1a6d2a5b48d`. Installed crown SHA-256 `1b603fda2e6100b790853c8571539d847d47ee7eab4fd89d4bc3e087cbfa0988`. The archive, 23 manifest entries and installed menu hashes matched. With 453,280 KiB available and 45.9 GiB free before install, appctl ran the opening 200 frames of adventure.txt using --card-test, --tekko and 480×360. Renderer reported KMSDRM, swap 1, Mali400, GLES 2.0 Mesa 26.1.8, texture limit 4096 and mediump 23. SDL opened ALSA and identified the GA36-MB Gamepad.

[Startup and opening village CSV](../benchmarks/tekko/0.30-startup-480.csv.gz). First frame at 2,632.37 ms including 475.527 ms on the initial frame. Peak RSS 35,648 KiB. Peak save 12.227 ms. 15 new pages, peak upload 188,448 bytes, no evictions. The scripted walk entered the bell investigation (flags 3, 10 XP) and returned to the home screen. Both menu checks passed including all four original Doom entries. No persistent player folder was created during verification.

| Measure (ms) | Median | p95 | p99 | Worst |
|---|---:|---:|---:|---:|
| Play, 151 frames | 36.219 | 37.141 | 39.012 | 53.135 |
| Transitions, 13 | 36.246 | 45.301 | 45.301 | 45.301 |
| Menus, 35 | 18.237 | 37.209 | 48.295 | 48.295 |
| Page preparation | 0.6848 | 1.1730 | 1.1730 | 1.1730 |
| Page upload submission | 0.8000 | 1.5940 | 1.5940 | 1.5940 |

This short launch check reached about 27.6 FPS during the village walk. It cannot establish sustained performance. Rerun the complete field and glide routes on idle hardware with the next renderer. Assess speaker and control feel by hand.

## 0.31 • Terrain visibility

The sanitized mesh checks cover both resolutions of all 256 survey pages. Every perimeter has 64 matching two-metre segments, total projected area is 1,024 m² per page and near triangle samples agree with ground queries. Peak detailed page outside Brindlewick 4,603 triangles. Peak static row 3,860. Checked 192 camera orientations. The offscreen geometry reference (`make check-visibility`) matched all 32 Long Road, seven Ridge and seven Crossing captures at 640×480. It uses the same camera and materials with frustum rejection disabled.

Desktop RTX 2050, CPU 0,2, 480×360 with GPU synchronization. Geometry columns cover play in FIELD only. Times cover all play including other landscapes. Each comparator used the same controller trace.

| Route | FIELD median triangles, prior → now | FIELD peak triangles, prior → now | Median draws, prior → now | Median / p95 / p99 / worst ms | Peak RSS KiB |
|---|---:|---:|---:|---:|---:|
| [Long Road](../benchmarks/desktop/0.31-visibility-480.csv.gz) | 38,997 → 26,874 | 67,979 → 52,012 | 47 → 40 | 0.180 / 0.231 / 0.342 / 2.155 | 143,096 |
| [Crossing](../benchmarks/desktop/0.31-visibility-crossing-480.csv.gz) | 46,765 → 34,959 | 68,220 → 53,591 | 49 → 43 | 0.225 / 0.389 / 0.452 / 2.383 | 152,300 |

The Long Road generated 138 detailed pages with 102 evictions. Page preparation median/p95 0.0421/0.0756 ms, submission 0.0222/0.0911 ms. 22 transition frames at 0.216/0.311/0.403/0.403 ms. Peak page upload 188,448 bytes. First frame 95.26 ms. Handheld benefit remains unmeasured.

## 0.31 • Endurance

`CPU_LIST=0,2 ./build.sh endurance` replays twelve complete circuits with inn visits and 24 save-and-continue pairs. That is 13,398.8 m and 507 cell crossings. The native and ASan/UBSan simulations passed. The twelve-lap headless runner also passed on ARM QEMU. The script records disposable commands and leaves a frame CSV and lap summary in a new build/endurance.* directory. Optional LAPS accepts 12–72, WIDTH sets internal width, VM_KIB caps the graphics process's address space. Linux RSS samples read only the test child's statm. Flushed rows approximate the time of each sample.

`CPU_LIST=0,2 LAPS=48 ./build.sh endurance` ran 263.7 minutes of controller play on the simulation clock, 53,594.3 m, 2,019 crossings, 96 save-and-continue pairs and 474,604 rendered frames. 5,920 page builds, 5,884 evictions, 36 slots, 6,005 KiB terrain maximum throughout. Native, sanitized simulation and desktop replay all finished with seven discoveries and 21 XP. The offscreen runs used an RTX 2050 at 480×360.

* [Normal submission](../benchmarks/desktop/0.31-endurance-480.csv.gz) went from 158,724 to 161,204 KiB peak RSS across the first and last circuit. Median and p95 CPU frame intervals went from 0.091/0.178 to 0.096/0.176 ms. This includes queueing and excludes a forced GPU wait.
* [SYNC_GPU=1](../benchmarks/desktop/0.31-endurance-sync-480.csv.gz) went from 142,920 to 169,928 KiB. Median/p95 went from 0.184/0.308 to 0.184/0.293 ms. Allocation traces located a sequence of growing allocations in NVIDIA EGL at the benchmark-only glFinish call. At frame 93,085 the driver requested 2,212,064 bytes. This mode is useful for GPU timing but exaggerates memory growth here.
* In a separate 12-lap test, [retaining and growing storage per slot](../benchmarks/desktop/0.31-grow-480.csv.gz) took up to 8,460 KiB terrain and 150,180 KiB peak RSS against [replacing evicted buffers](../benchmarks/desktop/0.31-replace-480.csv.gz) at 6,005 and 146,864 KiB. Kept the smaller implementation.

A graphics allocation probe reported 1,822–1,846 bytes unreleased in seven allocations on shutdown, in DBus and unidentified modules. The headless sanitizer runs were clean. The modest rise with ordinary submission remains under observation. These measurements do not demonstrate a long-session ceiling or Mali memory behavior.

## 0.31 • Completed quests

The letter already gave the intended one-time reward. A completed journal row could leave a destination at Fox's letterbox or an arch leading back after the player left. Completed chapters now drop outdoor route guidance. The journal shows completion and X finds the next unfinished story, with a second X to follow it.

The glide route sent both pictures, changed colors and reloaded with 105 XP. It checked that the old target vanished, selected the next open quest, checked the moss arch and continued again. The saved greenwood pattern and replacement quest persisted. Separate tests checked the old completed state across every outdoor area, alternate collection order and the check mark at 320×240. Native and ASan/UBSan simulation, storage faults, virtual pad, graphics, 46 full-submission comparisons, ARM QEMU and package checks passed.

## Physical 0.31

20 December UTC, original GA36-MB A23. KMSDRM swap 1, Mali400 GLES 2.0 Mesa 26.1.8, ALSA. [Build c34c98d](https://github.com/lukifer23/The-Hollow-Crown/commit/c34c98d) with executable SHA-256 `ae1cd37f253fb2da64967578670f6053e4c3cb76fc4eb079a37214e0af91d0fb`. The staged package passed the story and Fox delivery checks with disposable on-card saves. After comparing every saved file with its backup, promoted the game, verified the installed manifest and the unchanged selector and running menu. The installed copy completed Long Road and Kestrel. The CSV transfers were checked by SHA-256. All intervals in ms. Replay sends two 60 Hz commands per presented frame, independent of actual elapsed time. Cache state uncontrolled. Manual controls, panel and speaker quality still need a player.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [story](../benchmarks/tekko/0.31-story-480.csv.gz) play | 2,384 | 18.164 | 36.283 | 37.077 | 196.069 | 2501.02 | 34,984 | 184.305 |
| story menu | 205 | 18.168 | 36.187 | 36.317 | 48.933 |  | | |
| story transition | 71 | 18.175 | 36.371 | 150.422 | 150.422 |  | | |
| [glide](../benchmarks/tekko/0.31-glide-480.csv.gz) play | 5,312 | 18.193 | 36.276 | 37.059 | 47.434 | 2076.80 | 35,496 | 13.598 |
| glide menu | 491 | 18.218 | 36.320 | 37.001 | 37.238 |  | | |
| glide transition | 59 | 18.223 | 113.654 | 410.873 | 410.873 |  | | |
| [longroad](../benchmarks/tekko/0.31-longroad-480.csv.gz) play | 8,555 | 18.171 | 36.206 | 36.508 | 51.789 | 2469.65 | 33,904 | 30.519 |
| longroad menu | 801 | 18.168 | 36.280 | 37.092 | 38.119 |  | | |
| longroad transition | 22 | 18.229 | 36.246 | 36.257 | 36.257 |  | | |
| [kestrel](../benchmarks/tekko/0.31-kestrel-480.csv.gz) play | 4,762 | 18.191 | 36.297 | 37.090 | 52.094 | 2108.48 | 35,484 | 14.344 |
| kestrel menu | 457 | 18.209 | 36.325 | 37.122 | 48.612 |  | | |
| kestrel transition | 54 | 18.291 | 111.370 | 410.475 | 410.475 |  | | |

Story and Kestrel used byte-identical command files to [0.28](#physical-028). Kestrel's ten landscape changes now cost two builds and eight cache hits. The two initial remote transitions still took 111.370 and 137.950 ms. The slowest transition in both glide and Kestrel occurred on frame four when entering Hearthvale at creation, about 400 ms of draw time with no landscape replacement. The first story checkpoint stalled 184.305 ms of a 196.069 ms frame. Two writes in this run exceeded 100 ms. The other three runs peaked at 30.519 ms or less. Playback sometimes misses two refreshes.

The 1,116.8 m Long Road circuit returned with seven discoveries and 21 XP. 138 pages built, 102 evicted, up to 36 slots in use and 11 candidates pending. The largest page was 188,448 bytes. Maximum regional geometry 6,005 KiB, ground textures 2,773 KiB, 52,012 submitted triangles and 60 draws. Page preparation measured 0.753/1.401/1.638/1.644 ms median/p95/p99/worst, page submission 0.550/1.034/1.491/1.675 ms. These CPU counters exclude deferred GPU work. The original Fox trip reached 105 XP and reloaded its picture, reply and changed tracked quest on the device.

Two further installed runs on the same unit completed with 178 XP (crossing) and 88 XP (ridge). Each used a separate disposable profile and verified the final state after reload. Both peaked at 36 pages with at most 11 pending. Ridge built 95 and evicted 59. Crossing built 76 and evicted 40. Maximum measured CPU page submission was 1.600 and 1.939 ms respectively. Both include the slow first scene transition. All six transfers were hash checked before cleanup and sync. The launcher was idle at logout.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [crossing](../benchmarks/tekko/0.31-crossing-480.csv.gz) play | 9,453 | 18.204 | 36.292 | 37.064 | 51.001 | 2088.01 | 36,204 | 47.972 |
| crossing menu | 506 | 18.194 | 36.323 | 37.077 | 50.468 |  | | |
| crossing transition | 84 | 19.208 | 55.039 | 416.116 | 416.116 |  | | |
| [ridge](../benchmarks/tekko/0.31-ridge-480.csv.gz) play | 7,561 | 18.178 | 36.259 | 36.982 | 47.239 | 2095.18 | 35,472 | 25.668 |
| ridge menu | 332 | 18.242 | 36.321 | 36.979 | 37.109 |  | | |
| ridge transition | 43 | 18.314 | 108.519 | 406.611 | 406.611 |  | | |

## 0.32 • A day in Brindlewick

The `livingday` trace is 52,218 controller commands from a new traveler. It receives weapons at the market, uses Talla's service there and at supper, pays a starbloom to Len near Reed, follows Pip to the south lane, watches Fen cross the bridge, enters the inn, saves and continues at night, then saves and continues after dawn. It retains 30 XP, 10 coins, the blade and one elapsed sunrise. The character selection holds priority until conversation, solving the case where the closer rabbit took Len's A prompt. The patrol and village routes now meet Fen on the east bank.

The collision test sampled 15,304 movement ticks across 421.6 m of resident travel. Checked static obstacles, the bridge surface, resident separation, yielding, name and home mappings, clock wrap and resumption. Rejected twelve invalid authoring inputs. Save format 18 reads the original 0.31 circuit fixture and upgrades its alternate bank before a second process visits Pip. The earlier return test still visits the first stone from a 0.28 Kestrel profile.

`./build.sh test`, `./build.sh emulate` and `./build.sh package` passed, including ASan/UBSan simulation and poses, virtual SDL pad, image checks, storage fault injection and QEMU ARM simulation and sound. Reviewed the People page, field visits and lighting over a full day at 640×480 on Linux. This version still has weak night colour. This ARM build has no handheld result yet.

## 0.33 • Weather over Greywater

The livingday route now casts during the first shower. It landed a 42 cm trout and continued after a second sunrise with one trout and 30 XP. A separate test checked six daily forecasts including a clear day, indoor cover, snow and 128 pairs of wet and dry casts starting from the same roll. Checked the spray, bite, steering band, dusk, night lights, face and morning sky on actual 640×480 frames. All 46 visibility reference frames matched. The seven existing ground paintings matched their checksums after the new incremental survey step.

Native gameplay, audio, SDL virtual pad, ASan/UBSan, fault injection, save migrations through format 18, QEMU ARM simulation and mixer, ARM packaging and update reconstruction passed. The weather pass has no new save tags.

[Livingday CSV](../benchmarks/desktop/0.33-livingday-480.csv.gz) on Linux, RTX 2050 offscreen, 480×360, affinity 0,2, explicit GPU wait. The standalone run reached first frame in 100.05 ms. The process reported 136,200 KiB at frame zero and peaked at 142,092 KiB. 22 detailed pages, zero evictions, up to 57,890 triangles and 58 draws. A separate run while the visual suite ran started at 195,872 KiB, peaked at 200,864 KiB and reached 1.508 ms play p95. The larger footprint was present at startup. Keep overlapping workloads separate from standalone tests.

| Phase | Frames | Median / p95 / p99 / max ms |
|---|---:|---|
| Play | 25,943 | 0.406 / 0.474 / 0.518 / 2.536 |
| Menus | 300 | 0.168 / 0.386 / 0.475 / 2.121 |
| Transitions | 45 | 0.384 / 0.535 / 2.365 / 2.365 |

## 0.34 • Quest continuity

* The new secondchance controller route spent all four blooms before meeting Len. After continuing it refused and then accepted a wait with Marn, earned Reed's help, relit the flood lantern, checked the named completion banner, tried the lamp again and reloaded with 36 coins, 110 XP and four teas. The title return dismissed the banner. The storage fault tests blocked completion feedback under ENOSPC, short writes, failed fsync and denied replacement.
* The snow and kite journeys now choose the dragon post before visiting Yara. Verified the quest stays selected across the ice restart and leads to the sleeping dragon, gong and sanctuary. Glide checked first completion, both drawings, one reward and next-open tracking. Checked the journal and compass in 192 samples along the three lanes, all 256 flower progress combinations and 64 first conversations with Orrin.
* Linux gameplay, ASan/UBSan, storage injection, virtual pad, offscreen graphics, all 46 visibility comparisons, migrations, QEMU ARM gameplay and audio, ARM packaging and differential reconstruction passed. Replay checks exercise all fifteen journal entries on saves and Select outside the mounted course. Finite waypoints and a local destination are necessary. Only traversed routes test playability.
* The startup path submits both terrain materials into the small offscreen viewport before showing the title. It requests no near pages. Include this cost in time to first frame. Logs separate the horizon and village CPU submission times. They do not measure GPU execution in isolation.

## Physical 0.33

On the original GA36-MB A23, 294d128 in isolated staging ran the full livingday replay under the supervisor, using two simulation ticks per presented frame and a disposable on-card profile. The player simulation followed residents, fished, crossed sunset and returned after sunrise with 30 XP, ten coins and the catch. The device reported a verified reload on frame 26,289 of 26,289. The log below is from the actual ARM binary. [The short video](shots/brindlewick.mp4) shows selected sections of the same route rendered on desktop in 0.34.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [livingday](../benchmarks/tekko/0.33-livingday-480.csv.gz) play | 25,943 | 36.048 | 36.420 | 37.232 | 54.914 | 2161.16 | 35,656 | 16.028 |
| livingday menu | 300 | 18.166 | 36.292 | 37.146 | 37.297 |  | | |
| livingday transition | 45 | 35.974 | 36.934 | 417.637 | 417.637 |  | | |

All intervals are ms. 22 detailed terrain pages, zero evictions, peak 57,890 triangles and 58 draws. Median/p95 CPU preparation 0.761/1.398 ms, submission 0.763/1.332 ms. The first FIELD transition spent 389.90 ms in static geometry submission, out of 417.637 ms total. The 84 frames from float to landing a trout stayed below 19.2 ms. From nightStreet to midnight, 6,034 intervals had a 36.126 ms median and 36.433 ms p95. These scripted routes measure frame intervals, not human control or listening tests.

Reproduce the short desktop reel with `ROUTE=livingday ./build.sh capture`, then `python3 tools/reel.py livingday build/day.mp4 bridgePatrol,79,70 noon,44,93 riverRain,57,137 supperWalk,92,90 dusk,111,0 nightStreet,16,105 firstLight,85,89`. Each excerpt runs at its original speed and uses the recorded mix.

## Physical 0.34

Original GA36-MB A23, Panel 2, Mali-400. Native ARM build from edb8057, supervised KMSDRM/ALSA runs, two simulation ticks per rendered frame. The first two routes used the staged candidate, the next three the byte-identical installed copy. Each scripted route used disposable profiles and verified progression and rewards after reload. This covers Marn's emergency sunrise, Reed's lamp, Fox's reply after gliding, the bell and cottage, letters from Rime, and Bellwater. Physical buttons and human play still need separate checks.

Elapsed times in ms. Median and nearest-rank percentiles by CSV phase exclude the single frame zero. First frame shows startup from the application log and includes field warmup. Cache state wasn't controlled. RSS and save maxima cover the entire file.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [secondchance](../benchmarks/tekko/0.34-secondchance-480.csv.gz) play | 2,029 | 18.377 | 36.363 | 37.184 | 124.800 | 2480.57 | 32,832 | 114.771 |
| secondchance menu | 57 | 36.006 | 36.479 | 37.288 | 37.288 |  | | |
| secondchance transition | 29 | 19.019 | 45.377 | 53.689 | 53.689 |  | | |
| [glide](../benchmarks/tekko/0.34-glide-480.csv.gz) play | 5,398 | 18.191 | 36.265 | 37.054 | 49.975 | 2492.27 | 35,596 | 41.409 |
| glide menu | 490 | 18.210 | 36.307 | 37.095 | 37.323 |  | | |
| glide transition | 59 | 18.256 | 54.117 | 133.634 | 133.634 |  | | |
| [story](../benchmarks/tekko/0.34-story-480.csv.gz) play | 2,384 | 18.170 | 36.281 | 37.036 | 49.298 | 2495.70 | 32,832 | 36.531 |
| story menu | 205 | 18.176 | 36.191 | 36.274 | 46.423 |  | | |
| story transition | 71 | 18.208 | 36.336 | 51.938 | 51.938 |  | | |
| [kite](../benchmarks/tekko/0.34-kite-480.csv.gz) play | 4,360 | 18.152 | 36.182 | 36.407 | 41.349 | 2499.09 | 34,772 | 36.230 |
| kite menu | 970 | 18.146 | 36.198 | 36.307 | 37.216 |  | | |
| kite transition | 81 | 18.210 | 50.200 | 133.235 | 133.235 |  | | |
| [river](../benchmarks/tekko/0.34-river-480.csv.gz) play | 2,118 | 18.172 | 36.226 | 36.943 | 40.803 | 1061.77 | 33,964 | 35.080 |
| river menu | 430 | 18.143 | 36.167 | 36.360 | 53.112 |  | | |
| river transition | 66 | 18.256 | 53.971 | 112.023 | 112.023 |  | | |

The 0.33 livingday and 0.34 secondchance openings both submitted 51,707 triangles in 39 calls on frame 1. That frame fell from 417.637 to 28.198 ms. The work moved earlier. This run spent 197.70 ms on the horizon and 194.14 ms on village warmup before the title. Peak play time in secondchance coincided with a 114.771 ms save on frame 144. The worst glide transition was 133.634 ms on frame 950. The first uploads in regional gates still merit attention.

The checked update transferred a 1,313,580-byte delta. Both the staging and installed manifests passed. Executable SHA-256 `e595577e3094762fffc3727b33946f0eb763da6a8a3835f867a5c8942513d66f`. The previous game and verified save snapshot use the paired suffix `.pre-034`. Launcher binary and selector checks passed unchanged after the runs. Captured CSV files were verified against their on-device hashes before temporary file cleanup and sync. The launcher resumed normally.

## 0.35 · The Road That Vanished

20 December on the same Linux host. `./build.sh test` produced 307 PASS records across builds and repeated scenarios. The existing command routes, ASan/UBSan, storage failure injection, virtual controller, audio, animations and offscreen graphics passed. The separate full-geometry comparison matched 46/46 views. QEMU ARM gameplay and audio produced 108 PASS records. ARM EABI5 hard-float, highest GLIBC 2.34, package manifests, differential reconstruction and refusal on base mismatch or overwrite all passed.

* **unmarked** starts on the bell story, follows the south lane on foot, investigates the name and glass, tracks the case at the dry bridge and climbs to the survey view. It misses once, changes lenses, uses the hint, reloads after one match, sights the remaining two, returns west, checks one pass reward, rides both ways and trades with Tippet. It finishes on 37 XP, 1 coin, 1 tea and 1 bloom. It checks persistent progress again after reload.
* All six alignment orders, 16,384 evidence/flag combinations, Veil before the patrol letter and 51,840 consecutive courier ticks passed. The compiler rejects bad clue, landmark and delivery references. The first screenshots revealed trees across two sights. The revised clearings and bridge rings were reviewed at 640×480.
* Six disposable 0.34 profiles created at edb8057 were loaded from format 18, saved as 19 and reloaded in another process without the original bank. The original bank was verified unchanged before removal in the test directory. Every payload matched byte for byte. This includes seven pre-existing map entries, a completed Fox drawing and a sunrise after rain. Invalid lamp states and protected old or future tags were also exercised.

[Desktop CSV](../benchmarks/desktop/0.35-unmarked-480.csv.gz) · RTX 2050, offscreen, CPU affinity 0,2, 480×360, GPU sync in draw. First frame log 123.70 ms. Peak RSS 141,660 KiB. Peak save 0.087 ms. There were 47 cell builds and 11 evictions, at most 36 resident, 11 waiting, 52,513 submitted triangles and 64 draws. No landscape replacements. This workload measures desktop throughput.

| Phase | Frames | Median ms | p95 | p99 | Worst |
|---|---:|---:|---:|---:|---:|
| Play | 3,258 | 0.207 | 0.368 | 0.457 | 2.186 |
| Menus | 535 | 0.152 | 0.217 | 0.258 | 0.310 |
| Transitions | 48 | 0.243 | 0.547 | 0.809 | 0.809 |
| Frame zero | 1 | 0.580 | 0.580 | 0.580 | 0.580 |

## Physical 0.35

20 December · original GA36-MB A23, KMSDRM, Mali-400 and ALSA. Two simulation ticks per scripted frame, disposable storage on the handheld. The staged unmarked run earned the pass and verified the trade and saved rewards. The installed copy returned from the 1.1 km longroad walk with seven discoveries and 21 XP after reload. Neither run measures human controller play. Times in ms.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [unmarked](../benchmarks/tekko/0.35-unmarked-480.csv.gz) play | 3,258 | 18.209 | 36.291 | 37.052 | 51.610 | 2463.22 | 33,160 | 45.842 |
| unmarked menu | 535 | 18.160 | 36.119 | 36.756 | 37.091 |  | | |
| unmarked transition | 48 | 18.547 | 49.941 | 53.983 | 53.983 |  | | |
| [longroad](../benchmarks/tekko/0.35-longroad-480.csv.gz) play | 8,555 | 18.169 | 36.217 | 36.501 | 52.349 | 2475.92 | 33,152 | 35.335 |
| longroad menu | 801 | 18.190 | 36.290 | 37.061 | 37.277 |  | | |
| longroad transition | 22 | 18.328 | 41.033 | 51.216 | 51.216 |  | | |

Longroad built 138 cells and evicted 102 with a maximum of 36 resident and 11 queued. Peak cell preparation was 1.655 ms, peak upload 1.473 ms. Both routes stayed within Hearthvale throughout. The longroad median and p95 remain close to the same 9,379-frame circuit on 0.31 (18.171 and 36.206 ms). Both runs crossed single-refresh intervals frequently.

A 1,391,158-byte differential produced executable SHA-256 `167e5f8fcfaa02c1845415f479c8f5d6c94adc6ee52b8f487eaf287d0c64cd43`. The previous game and checked data snapshot are paired under `.pre-035`. Launcher, selector, installed program and both captures passed checksum verification. Staging and disposable logs were removed, storage synced and the console left at the launcher.

## 0.36 · The Forgotten Waterworks

20 December · Linux x86_64. The full native, sanitizer, input, audio, recovery and graphics run produced 321 PASS records including repeated tests. All 46 terrain comparisons matched. QEMU user-mode ARM produced 113 PASS records. Zig ARMv7 hard-float ELF inspection found SDL2, libc and libm, highest GLIBC requirement 2.34. Verified standalone manifest and differential reconstruction. Physical results are recorded separately.

* **mill** played 11,772 command ticks. Enter at the mill without any previous clue, try the sealed gate, miss a lift and a gate, ask for help, reload on the second lift, free Purl, post Nell's letter, go out and back via the falls, try the jammed wheel, clear the intake, read the register, cancel a decision, confirm Gannet, unlock the stair in both directions and harvest once. Repeated inspection and reload left two blooms and 94 XP.
* **school** played 16,174 ticks. Start behind the falls. Run the intake first. Leave the otter behind, return to rescue her, send the letter three times without a repeat reward, choose Osier, exit via the pump, follow the road across Hearthvale and catch a trout by the school. One trout and 84 XP after restart. Both graphics replays used isolated saves. Inspected room maps, dialogue, pump eyes, helm, Purl and water changes at 640×480. Added a visible hatch and close cameras after the initial pass.
* The C simulation independently reached the same 27 legal boat states as the content compiler. Following the hint from each reached the post. Tested invalid gates, lifts, jammed wheel, changing a pending decision, full pack, next dawn and reachability of 127 interaction sites. An unmodified 0.35 test traveler from 5dea3dc retained all payload bytes on upgrade to format 20, then used Vico's counter in a new process without claiming a second pass. Added malformed and future-field bank cases.
* [Desktop mill CSV](../benchmarks/desktop/0.36-mill-480.csv.gz) · RTX 2050 offscreen, 480×360, affinity 0,2, GPU wait included in draw. First frame logged at 97.22 ms. Peak RSS 143,204 KiB. Peak save 0.097 ms. 86 builds, 50 evictions, peaks of 36 resident, 11 waiting, 52,312 triangles and 63 draws. The four rooms needed no regional replacements.

| Phase | Frames | Median ms | p95 | p99 | Worst |
|---|---:|---:|---:|---:|---:|
| Play | 4,797 | 0.180 | 0.234 | 0.283 | 2.059 |
| Menus | 1,000 | 0.126 | 0.257 | 0.268 | 2.182 |
| Transitions | 88 | 0.182 | 0.501 | 0.591 | 0.591 |
| Frame zero | 1 | 0.539 | 0.539 | 0.539 | 0.539 |

## Physical 0.36

20 December · original GA36-MB A23. KMSDRM, Mali-400, ALSA. Two simulation ticks per scripted frame and disposable storage. The staged mill route irrigated Gannet with 94 XP and two blooms on reload. The installed school route restored Osier and reloaded with 84 XP and one fish. These are scripted routes on hardware. Human stick and button comfort still needs review. Times in ms.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [mill](../benchmarks/tekko/0.36-mill-480.csv.gz) play | 4,797 | 18.148 | 36.113 | 36.299 | 47.219 | 2524.10 | 33,000 | 38.725 |
| mill menu | 1,000 | 18.147 | 36.243 | 36.370 | 44.935 |  | | |
| mill transition | 88 | 18.179 | 50.775 | 53.189 | 53.189 |  | | |
| [school](../benchmarks/tekko/0.36-school-480.csv.gz) play | 7,398 | 18.156 | 36.165 | 36.357 | 44.508 | 2511.02 | 33,308 | 36.795 |
| school menu | 643 | 18.138 | 18.290 | 19.162 | 39.724 |  | | |
| school transition | 45 | 18.191 | 44.614 | 50.098 | 50.098 |  | | |

School crossed the valley after the dungeon, building 128 cells and evicting 92. Peak 36 resident and 11 queued, 1.725 ms peak preparation and 1.291 ms peak upload. Both routes reached 52,312 triangles and 63 draws and used the existing field texture throughout. The school start included 196.00 ms for the horizon and 192.83 ms for the village.

A 1,727,221-byte differential yielded executable SHA-256 `557197419af1f7d6d422d13cf4d1d423d0e7270bb9878cf60c01ba797fc8f5cd`. Previous game and checked save snapshot paired under `.pre-036`. The live selector, launcher, program, manifest and both captures passed verification. Removed staging and disposable logs, synced storage, confirmed the idle launcher and closed the serial session.

## 0.37 · Finding the way

20 December · native Linux and ASan/UBSan, storage faults, pad, audio and graphics passed (330 PASS records across the initial combined run including repeats). The separate expanded graphics run passed all 30 records, including a guided trip to Blackroot and a check that the new stair hint leaves the rank visible. All 46 visibility frames matched. Format 20 remains unchanged. The pre-expansion profiles, all migration checks and future-version protection still pass.

* 552 directed plans between all pairs of valley discoveries. Sampled each segment against live scenery at 49 cm clearance, including both directions at the dry bridge and falls. The early single search exhausted 12,288 nodes twice on the way to Osier. The final two-leg planner peaked at 1,598 nodes in this set.
* 132 steering tests. Real fixed steps following the needle reached the four underground rooms' targets, all 24 valley points and back with alternate runs on Rowan, every local map pin and the ten People targets. Maximum search 2,040 nodes. This checks specific approaches, not arbitrary start positions.
* **postmark** used 11,710 ticks from a new traveler at Brindlewick. The command pilot chose the last quest, followed the needle to Wick and the tree, carried all four lights, returned, launched at the edge of each lily, reloaded after each glide, delivered the green picture and resumed after a title return. X twice picked the bell quest. The needle took the player west through both arches to Orrin. Checked 105 XP, 34 coins, 3 petals, 4 stars, green stitch and a finished journal. Also covered arriving at Fox with all 16 window patterns and six school-first sequences with Veil.
* [Desktop postmark CSV](../benchmarks/desktop/0.37-postmark-480.csv.gz) · Linux RTX 2050 offscreen, 480×360, affinity 0,2, explicit GPU wait included. First frame logged at 124.52 ms. Peak 151,644 KiB, peak save 0.168 ms. Two landscape uploads at 4.523 ms median, 5.258 ms maximum. Cached 19 terrain pages with 11 waiting at peak. Maximum 54,748 triangles and 56 draws. Times in ms.

| Phase | Frames | Median | p95 | p99 | Worst |
|---|---:|---:|---:|---:|---:|
| Play | 5,406 | 0.225 | 0.285 | 0.386 | 2.216 |
| Menus | 390 | 0.235 | 0.326 | 0.372 | 0.454 |
| Transitions | 58 | 0.271 | 0.555 | 5.830 | 5.830 |
| Frame zero | 1 | 0.509 | 0.509 | 0.509 | 0.509 |

QEMU user-mode ARM completed 117 PASS records. ELF32 ARM hard-float EABI5, SDL2, libm and libc. Highest required symbol version GLIBC 2.34. The standalone package passed its manifest and local delta reconstruction checks. No results from physical play are inferred from emulation.

## Physical 0.37

20 December · original GA36-MB A23 via goodluckOS supervisor, KMSDRM, Mali-400 and ALSA. Isolated test profiles, two fixed steps per frame. These are on-device command replays. Neither runs a real profile or tests the physical buttons. The staged postmark run verified the green drawing, 34 coins and 105 XP on reload. After promotion, the installed longroad run returned to Brindlewick and verified 21 XP on reload. Times in ms.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [postmark](../benchmarks/tekko/0.37-postmark-480.csv.gz) play | 5,406 | 18.171 | 36.245 | 36.916 | 44.793 | 2524.14 | 35,700 | 33.352 |
| postmark menu | 390 | 18.191 | 36.309 | 37.153 | 37.280 |  | | |
| postmark transition | 58 | 18.302 | 53.823 | 136.815 | 136.815 |  | | |
| [longroad](../benchmarks/tekko/0.37-longroad-480.csv.gz) play | 8,555 | 18.175 | 36.207 | 36.373 | 50.768 | 2523.44 | 33,240 | 16.252 |
| longroad menu | 801 | 18.200 | 36.285 | 37.060 | 37.635 |  | | |
| longroad transition | 22 | 18.322 | 36.336 | 53.279 | 53.279 |  | | |

Postmark built two landscape maps with twelve hits. The two uploads had a 60.335 ms median and 72.831 ms maximum. First scenery submission also took about 49 ms per new landscape. This is a visible hitch at the gates. Peak 54,748 triangles and 56 draws. Longroad had no landscape replacements and prepared 138 cells with 102 evictions. Peak 36 resident, 11 pending. Maximum 1.712 ms cell preparation and 1.458 ms cell upload. Peak 52,012 triangles, 61 draws. Both runs missed refreshes even in play. Median pacing alone hides that cost.

A 1,833,928-byte differential produced executable SHA-256 `8fc40ae950dae32b4d95a3be7b8a85df25ddabdc188e192b106e3ce431188d77`. Checked the manifest, both captured CSVs, installed executable, selector and launcher. Preserved 0.36 and a verified save copy alongside the originals under `.pre-037`. Cleared this run's staging and logs, synced storage, checked the idle launcher and released serial.

## 0.38 · Seven Sails for Nell

20 December · 350 PASS records in the combined Linux run including repeats. Native and ASan/UBSan, filesystem failure injection, SDL virtual controller, generated register, audio and graphics passed. All 46 visibility frames matched full submission. QEMU user-mode ARM passed 125 records. ELF32 ARM hard-float, SDL2, libc and libm, maximum GLIBC 2.34. The standalone build passed its manifest and reconstruction from 0.37. CPU tests and emulation do not measure handheld performance.

* Tested all 65,536 register values. Simulated every one of the 2,187 full patterns through first launch, seven notes and two visits to Veil. Checked 1,024 combinations of materials, depleted sources and starbloom availability for Marn. Protected future tags, partial fleets, false acknowledgements and missing Veil history. The two Waterworks outcomes and green letter captured by cf72036 read in format 20, wrote identical gameplay fields under 21 and continued in a fresh process with only the new bank.
* **homestead** uses 21,502 controller ticks from a new profile. Irrigate Gannet, gather supplies, back out, reload, launch the boats, check the bank during playback, change the design for free, return to Veil twice, befriend Reed, follow the bell through both wings and the vault, feed Reed and play the personalized string at home. Verified the exact seven folds, one rabbit heart, festival fabric, 71 coins and 339 XP after reload. The hunt route caught a bench taking priority over Fen near the east bank. Moved the bench closer to the bridge. Both routes now pass.
* Reviewed in-game images at 640×480. The original page covered the hull. Raised the framing and added a 320×240 render test for the three sails, hull clearance and all seven cottage boats. The local H.264 recording has 13,421 frames at 30 Hz with 447.37 s of in-engine audio. Reviewed nine samples. `ROUTE=homestead ./build.sh capture` adds neutral controller time at reading prompts. The film is a command replay, including menu visits and restarts. The benchmark does not include the extra reading time.

Linux offscreen, RTX 2050, CPU affinity 0,2. Synchronous GPU wait included. Times in ms. 99 cells prepared, 63 evictions, peak 36 resident and 11 pending, 0.084 ms peak preparation and 0.361 ms peak cell upload. No outdoor landscape replacements. Peak 54,556 triangles and 63 draws.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [homestead](../benchmarks/desktop/0.38-homestead-480.csv.gz) play | 8,946 | 0.204 | 0.420 | 0.498 | 2.289 | 126.78 | 144,096 | 0.105 |
| homestead menu | 1,631 | 0.137 | 0.266 | 0.341 | 2.281 |  | | |
| homestead transition | 173 | 0.226 | 0.487 | 0.631 | 0.714 |  | | |

## Physical 0.38

20 December · GA36-MB A23 development unit, KMSDRM, Mali-400 and ALSA. Supervisor launched the staged homestead journey and then the installed secondchance recovery route. Both used isolated disposable profiles with two fixed steps per frame and verified the saved ending. These are physical runs with recorded commands. The buttons, speaker and panel still need human review. Times in ms.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [homestead](../benchmarks/tekko/0.38-homestead-480.csv.gz) play | 8,946 | 18.176 | 36.271 | 37.037 | 45.485 | 2523.64 | 33,292 | 41.445 |
| homestead menu | 1,631 | 18.149 | 36.232 | 36.363 | 37.233 |  | | |
| homestead transition | 173 | 18.254 | 48.676 | 53.669 | 53.872 |  | | |
| [secondchance](../benchmarks/tekko/0.38-secondchance-480.csv.gz) play | 2,029 | 18.368 | 36.355 | 37.140 | 50.693 | 2490.81 | 33,116 | 15.652 |
| secondchance menu | 57 | 36.070 | 36.405 | 37.046 | 37.046 |  | | |
| secondchance transition | 29 | 19.365 | 41.136 | 53.912 | 53.912 |  | | |

Homestead retained the seven specific sails, Reed's first heart, festival decor, 71 coins and 339 XP. Secondchance finished with the lamp lit, 36 coins and 110 XP on reload. Peak homestead geometry 54,556 triangles and 63 draws. It prepared 99 cells with 63 evictions. Peak 36 resident, 11 pending, 1.590 ms preparation and 1.309 ms upload. No arch crossings on either route. First-run setup included 196.42 ms for the horizon and 193.08 ms for the village.

The 1,999,039-byte update reconstructed executable SHA-256 `e88a757c56ed7aaa481cd40948c2c93105676283c1e76f16aa97ba391a7d4bc6`. Verified the manifest and CSVs. Kept the 0.37 game and a checked save snapshot at the paired `.pre-038` paths. Checked the installed binary, unchanged selector and live launcher, cleared the temporary transfer and test logs, synced and closed serial at the idle menu.

## 0.39 · The long way home

20 December · 358 PASS records including repeats across Linux native, ASan/UBSan, virtual controller, storage faults, content, audio and graphical checks. 127 in ARM user-mode QEMU. The 32 longroad, seven crossing and seven ridge views still match full submission. The ARM package passed the ELF checks with maximum GLIBC 2.34, manifest verification and reconstruction against 0.38. Save format remains 21.

* **detour** takes 9,630 ticks. Pick Len's quest and start looking for Reed. Turn away from both gates, travel to Windmere and the Spine, return through Brindlewick, visit Bellwater and Blackroot and return by the needle. Stop to talk to all four hosts. With restarts along the way, light the lantern, switch to the bell story, view the completed lamp map and reload with 70 XP and 28 coins. The test checks both state and the five destination seals. Reviewed at 640×480.
* Collected the three petals east to west, sent both colors and opened the finished Fox map while following each of the other 16 eligible stories, with and without a pin on the Oldest Tree. Received 25 XP once. Passing discoveries leave open quests alone. A deliberate new choice takes a checkpoint. Pins still belong to their local chart.
* Linux offscreen, RTX 2050, CPU affinity 0,2 and GPU wait included. The first run includes the full 1.312 s to first frame. No pacing. The 0.37 postmark trace still crosses at frames 433 and 1,072, now with buffers ready at 302 and 956. The four detour regions finished at least 101 frames ahead. Four complete builds, two evictions and two discarded partial jobs. Both runs used at most six pieces and 131,072 bytes per frame with zero fallback and no arch upload on a crossing. Peak arch CPU prep 0.408 ms, peak upload submission 0.551 ms. Up to 14,202 KiB of reserved landscape and interior buffers plus 5,461 KiB of original terrain textures, separate from streamed Hearthvale. These times exclude handheld testing. A cold Continue can still do synchronous work.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [postmark](../benchmarks/desktop/0.39-postmark-480.csv.gz) play | 5,406 | 0.234 | 0.342 | 0.436 | 2.339 | 1312.06 | 149,788 | 0.105 |
| postmark menu | 390 | 0.253 | 0.375 | 0.423 | 0.458 |  | | |
| postmark transition | 58 | 0.283 | 0.588 | 1.163 | 1.163 |  | | |
| [detour](../benchmarks/desktop/0.39-detour-480.csv.gz) play | 4,695 | 0.244 | 0.436 | 0.497 | 2.281 | 98.97 | 150,836 | 0.084 |
| detour menu | 77 | 0.227 | 0.307 | 0.417 | 0.417 |  | | |
| detour transition | 42 | 0.315 | 0.493 | 1.079 | 1.079 |  | | |

## Physical 0.39

20 December · Original GA36-MB A23, Mali400 ES 2.0 Mesa 26.1.8, KMSDRM and ALSA. The idle console reported 451,900 KiB available and 45.8 G free. Ran **postmark** in staging and **detour** from the verified installation with separate disposable profiles. Both passed the in-game checks after reload. The old game and a verified snapshot of the existing save directory remain under the paired `.pre-039` names. Verified the transferred data, installed manifest, live launcher and CSVs. Left the supervisor at the home screen. No manual controller play or real character was involved.

The 0.39 build eeea0c6 kept the same postmark trace and crossing indices used in 0.37. On the original GA36-MB A23 it reached its first frame in 2,744.80 ms, including 186.47 ms priming the extra arch materials. The earlier 0.37 run reached it in about 2,524 ms. Keeping all five original mip chains resident and reserving two remote geometry buffers raised reported play RSS from a peak of 35,700 to 35,828 KiB. Process RSS does not capture every driver allocation.

| First outward crossing | Frame | 0.37 ms | 0.39 ms | 0.37 arch bytes | 0.39 arch bytes |
|---|---:|---:|---:|---:|---:|
| Bellwater | 433 | 114.485 | 21.526 | 2,671,562 | 0 |
| Blackroot | 1,072 | 136.815 | 18.910 | 3,948,506 | 0 |

Returned through Bellwater in 18.264 ms and Brindlewick in 18.134 ms. The two builds finished on approach at frames 302 and 956. Across 58 uploads, worst combined scenery preparation and upload was 9.604 ms. Longest individual CPU section 3.376 ms and upload call 7.678 ms. The biggest remaining postmark transition (52.574 ms) was at frame 3,874. The whole-route play p95 remains near two refreshes.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [postmark](../benchmarks/tekko/0.39-postmark-480.csv.gz) play | 5,406 | 18.172 | 36.251 | 36.976 | 37.435 | 2744.80 | 35,828 | 33.339 |
| postmark menu | 390 | 18.202 | 36.316 | 37.093 | 37.172 |  | | |
| postmark transition | 58 | 18.889 | 50.653 | 52.574 | 52.574 |  | | |
| [detour](../benchmarks/tekko/0.39-detour-480.csv.gz) play | 4,695 | 18.220 | 36.297 | 37.066 | 52.471 | 2757.61 | 35,976 | 30.002 |
| detour menu | 77 | 18.243 | 36.258 | 36.852 | 36.852 |  | | |
| detour transition | 42 | 19.216 | 44.806 | 53.260 | 53.260 |  | | |

All eight detour crossings measured between 18.229 and 22.450 ms with zero arch upload. Four complete builds, two evictions, two partial jobs discarded, no synchronous fallback. The frame after returning from Windmere took 52.471 ms, including 42.884 ms in swap with no scenery or cell upload. This is a residual presentation spike. These measurements cover the command runs at 480×360. Check cold remote loads and longer play separately.

## 0.40 · Tor's Window

20 December · Native Linux, ASan/UBSan, SDL virtual pad, storage failures, content files and offscreen GLES passed. The final desktop suite printed 387 PASS lines including three checks of embedded asset contents. ARMv7 user-mode QEMU printed 140 including the linked-asset checks. These counts include repeats. The 46 longroad, crossing and ridge views matched the renderer with culling disabled.

* **naturalist** starts on the original bell story. Find geese near Gannet Farm and make a lamp. Reload, climb to the ibex, cross to Willowwood and bring the owl back to Ivi. Imitate three calls and hear three replies. Cancel and change the design at the window. After another reload expect three hillside sketches, five Crafting, 36 XP, the owl design and no changes to the four original pages or the chosen story. Both Ivi reward orders, all 64 sketch and lamp combinations, and a completed field guide across a gate have independent coverage.
* All 256 cells agree with the reference habitat search. All 16,128 sampled guide queries match a full scan. Peak 10 animals in 14 slots. Each new home ran through a world day including both owls' flights. 672 standard poses and 384 flying or feeding poses passed. The 320-wide run checks rendered animals, the outdoor prompt, lamp choice and gable.
* Format 22 reads older records. For the three format 21 fixtures, migration preserved the original bank and every previous payload byte. A second process read the new bank, browsed the new pages and continued. Storage tests include short write, ENOSPC, failed sync and rename, bad CRC and future schema.
* ARM QEMU caught a crash on the first new calls. Zig 0.14.1 reused old assembly data with only 938,222 of the 1,008,724 required audio bytes. Comparison with the archived 0.39 package also found older valley, fields and chart textures. The new cross build passes a content key and checks all 17 packed assets, 14,719,740 bytes, against the final linked program. The stale object fails the check. The corrected mixer played 1,065.18 s in 0.595 CPU seconds on Linux and 14.832 CPU seconds in QEMU. Neither result measures the A23.
* Two concurrent generators reproduced all six comparison files. On Linux a second `./build.sh` waited for the first before reusing compiler outputs. Use `ROUTE=naturalist ./build.sh capture` to recreate the 7,190-frame, 239.67 s recording. It has ordinary controller waits on reading pages, two in-game restarts and no cuts. Reviewed 20 frames plus named guide and sketch captures.
* Linux RTX 2050, unpaced offscreen, CPU list 0,2 with GPU wait. The time table uses the ordinary 10,720-tick trace without the extra reading time. Values in milliseconds except where marked.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [naturalist](../benchmarks/desktop/0.40-naturalist-480.csv.gz) play | 5,280 | 0.212 | 0.441 | 0.473 | 2.420 | 128.06 | 147,348 | 0.079 |
| naturalist menu | 36 | 0.180 | 0.449 | 1.146 | 1.146 |  | | |
| naturalist transition | 43 | 0.259 | 0.482 | 0.592 | 0.592 |  | | |

## Physical 0.40

20 December · Original GA36-MB A23, build 047747a. The idle launcher and 0.39 package matched, with 450,804 KiB available and 45.7 GiB free. A 3,544,843-byte update reconstructed the game at SHA-256 `5889d7603c9115e833b400000eccac915b29ca9d15df2b96c88ed011cfd70978`. Naturalist passed before installation. Preserved the previous game and a verified save snapshot as the `.pre-040` pair. Detour passed from the live installation. Both were supervised replays with temporary profiles, including save and reload. Verified the package, unchanged launcher and active home program again, removed checked test files, synced and closed serial. These runs do not test the physical buttons or judge the speaker sound.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [naturalist](../benchmarks/tekko/0.40-naturalist-480.csv.gz) play | 5,280 | 18.223 | 36.319 | 37.099 | 49.234 | 2742.44 | 36,108 | 32.843 |
| naturalist menu | 36 | 18.180 | 36.345 | 54.195 | 54.195 |  | | |
| naturalist transition | 43 | 18.245 | 38.869 | 55.448 | 55.448 |  | | |
| [detour](../benchmarks/tekko/0.40-detour-480.csv.gz) play | 4,695 | 18.214 | 36.308 | 37.123 | 51.276 | 2756.64 | 35,860 | 41.077 |
| detour menu | 77 | 18.260 | 37.008 | 44.038 | 44.038 |  | | |
| detour transition | 42 | 19.250 | 46.668 | 53.536 | 53.536 |  | | |

The first frame is separate. Naturalist prepared 83 cells and evicted 47. Maximum residency 36, peak queue 11, peak preparation 1.703 ms and upload 1.457 ms. Detour needed no fallback after two canceled approaches. Across its eight changes of landscape, frames took 18.191–20.379 ms with zero arch upload. Frame 2,435 just after the Windmere return took 51.276 ms. A 41.077 ms save occurred on a different transition at frame 1,271. Times in milliseconds, including presentation waits.

## 0.41 · Two Fires

20 December · The new **odyssey** route uses ordinary inputs from the title through all 18 stories on one traveler. Its first version caught a false “All quests complete” at 15. With every visible story done, follow the two loose pages to the old road and the mill. Only the final **X** after the boats returns to play with that message. The route saves and continues at each handoff, leaves Fox with green ink before seeing Orrin, meets Wick before Rime, recovers the crown after both, and returns to Ivi last among the original stories. It reads the carving twice and ends with Gannet water, all the lanterns on the towpath, both fires, 1,149 XP and 191 coins.

* The 65,428 ticks include 32,714 rendered command pairs. Offscreen playback at 320×240 with the 640×480 interface compared the two loose pages, both fire shapes, the boat, Fox's envelope and the changed reading. Separate unit fixtures cover all six orders at the actual handoffs, both colors, repeat visits, no double rewards and no rerouting on inspection. A saved rider gets a dismount hint by a sketch subject.
* No format change. Reading never adds evidence or spends an item. The test covers one complete journey. Other story orders still need playtesting. In particular the independent mill, school and homestead routes still exercise the alternate channel and entrance orders.
* Native Linux, ASan/UBSan, injected storage failures, audio, virtual controller, content and offscreen GLES passed. 396 PASS lines. The ARMv7 hard-float QEMU suite printed 143. Both counts include repeated records. The 46 visibility reference frames agreed. The linked programs passed the 17-asset check. The 0.41 tarball SHA-256 is `484570586d750589a35baf2c11f2cb9731f8b7809f1843d3f0b8d802988bbdad`.

HP Linux, RTX 2050, cores 0 and 2, offscreen GLES at 480×360 with a GPU wait. Times in milliseconds. First frame shown separately.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [odyssey](../benchmarks/desktop/0.41-odyssey-480.csv.gz) play | 28,249 | 0.250 | 0.440 | 0.511 | 2.454 | 126.49 | 152,868 | 0.175 |
| odyssey menu | 3,978 | 0.199 | 0.320 | 0.396 | 2.309 |  | | |
| odyssey transition | 486 | 0.275 | 0.489 | 0.568 | 1.090 |  | | |

## Physical 0.41

20 December · Original GA36-MB A23, build 1590755. The 2,580,343-byte update reconstructed the preview at executable SHA-256 `c5aced3c339cc0140b63c7be84e898e5e715dbd36a076fc4a280c8dbe681d5e0`. Postmark passed before installation. Kept 0.40 and a verified save snapshot as the `.pre-041` pair. Odyssey passed from the live installation with 191 coins, 1,149 XP and the saved story checks after reload. Both runs used isolated profiles and the supervisor. Verified the installed game, launcher and active home program, synced, removed checked temporary files and closed serial. Physical buttons and sound still need human testing.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [postmark](../benchmarks/tekko/0.41-postmark-480.csv.gz) play | 5,406 | 18.173 | 36.241 | 36.891 | 47.400 | 2745.32 | 35,848 | 35.853 |
| postmark menu | 390 | 18.200 | 36.282 | 37.142 | 37.226 |  | | |
| postmark transition | 58 | 18.287 | 53.591 | 53.841 | 53.841 |  | | |
| [odyssey](../benchmarks/tekko/0.41-odyssey-480.csv.gz) play | 28,249 | 18.192 | 36.292 | 37.058 | 59.739 | 2757.35 | 36,172 | 41.434 |
| odyssey menu | 3,978 | 18.164 | 36.258 | 36.992 | 38.181 |  | | |
| odyssey transition | 486 | 18.301 | 50.953 | 54.044 | 54.438 |  | | |

Times in ms including display waits. First frame separate. The 32,714 Odyssey frames took about 736 seconds on this unit. The replay advances two simulation ticks per frame. An ordinary play session uses the elapsed clock. Of the 28,249 play frames, 20 took over 40 ms. The worst, frame 12,935, spent 34.025 ms drawing and 24.951 ms presenting with no save or terrain upload. Odyssey built 108 terrain cells, evicted 72 and held at most 36. Peak preparation and upload were 1.413 and 1.900 ms. It used 645 gate pieces with no fallback. These measurements describe one run per route.

## 0.42 · Blue Twine

20 December · The new **visitors** route follows the player from the title through five conversations and a coat fitting. The same character visits Pip, Vico and Orla, returns through the arch, finds Eda in Willowwood and catches Jory on the way to school. The route reads a survey clue via Eda twice, earns it once, changes the glass colors, waits until dusk, reloads at the school, rests to dawn and returns to Pip. Final checks include both school and wagon, one sunrise, Patchwork, 31 XP, Eda's day and Jory's night. The bell remains tracked.

* The 13,656 controller ticks include 6,828 rendered pairs. [The clip](shots/blueTwine.mp4) shows one continuous stretch of the walk. The full local recording is 345.6 seconds with game audio and extra reading time in menus and conversations. Reviewed 20 frames. A branch can still fill the view on the way up from Glass Ford. Moved the twine clear of a boulder.
* This route exposed a disappearing talk prompt during the turn to Jory, the mill replacing a pinned visit's objective, and a clue hidden behind Eda's interaction. The first screenshot review caught a renderer filter hiding both people. Added 320×240 image checks for both portraits, Jory by the steps, the place prompt, the gift, its color change and the People page.
* 42,310 moving steps covered 1,093.2 m in one day. The live needle steered 24 walks per new resident across the day, with and without Rowan. All 96 origin/voice combinations found a local destination in the pin test. Checked each return ferry and both family orders. The new profile fixtures came from six disposable runs on 1590755. The first upgrade leaves the old bank intact. After removal of the **test** source bank, a fresh process reads the new bank and checks progress. Bad high bits in version 22 are rejected.
* A first desktop test job ended with signal 15 during graphics playback. The independent repeat completed. Native Linux including ASan/UBSan, storage failure injection, audio, control simulation and graphics printed 430 PASS lines. ARMv7 hard-float QEMU printed 159. These include repeated records. All 46 visibility frames matched the reference. Both ARM executables matched 17 embedded assets. Package SHA-256 `e01f6574847850d4e11820f65326f7804d63b9506cffac0c1d35c5a80f429b94`.

HP Linux, RTX 2050 offscreen, cores 0 and 2 with GPU wait at 480×360. Unpaced. QEMU was running other tests concurrently. Times in ms. Visitors built 75 terrain cells, evicted 39 and reached 36 resident. Peak queue 11, peak cell work 0.130 ms, peak cell upload 0.647 ms. No fallback in 129 pieces at the arches.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [visitors](../benchmarks/desktop/0.42-visitors-480.csv.gz) play | 5,984 | 0.210 | 0.358 | 0.438 | 2.428 | 100.39 | 150,328 | 0.090 |
| visitors menu | 747 | 0.199 | 0.338 | 0.455 | 2.118 |  | | |
| visitors transition | 96 | 0.277 | 0.483 | 0.730 | 0.730 |  | | |
| [odyssey](../benchmarks/desktop/0.42-odyssey-480.csv.gz) play | 28,249 | 0.254 | 0.451 | 0.535 | 2.343 | 102.89 | 153,004 | 0.214 |
| odyssey menu | 3,978 | 0.202 | 0.327 | 0.413 | 2.345 |  | | |
| odyssey transition | 486 | 0.282 | 0.497 | 0.575 | 1.262 |  | | |

## Physical 0.42

20 December · Original GA36-MB A23, build 0629dd5. Preflight found 452,244 KiB available and 45.7 GiB free. A 2,812,887-byte update reconstructed the game at executable SHA-256 `0c165e899266673b1bdcddb17dbfde51601df601736e48452e8bb7879fc0667a`. Visitors completed on the staged build before installation. It prepared 75 terrain pages and evicted 39, with at most 36 resident and 6,869 KiB of terrain. Peak submitted geometry was 55,213 triangles and peak calls were 62. Quilt and Postmark passed on the installed build, including Fox's saved rewards. All three replays used supervised launches and disposable profiles. Kept the 0.41 game and verified save snapshot at the two `.pre-042` paths. Rechecked the game, home executable and launcher, cleaned temporary runs, synced and closed serial. Human controls, audio and play remain to be checked.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [visitors](../benchmarks/tekko/0.42-visitors-480.csv.gz) play | 5,984 | 18.255 | 36.323 | 37.075 | 40.078 | 2771.84 | 36,088 | 16.407 |
| visitors menu | 747 | 18.332 | 36.389 | 37.108 | 42.539 |  | | |
| visitors transition | 96 | 19.282 | 49.017 | 53.204 | 53.204 |  | | |
| [quilt](../benchmarks/tekko/0.42-quilt-480.csv.gz) play | 763 | 36.133 | 36.472 | 37.208 | 37.400 | 2757.39 | 35,888 | 37.894 |
| quilt menu | 1,844 | 18.296 | 36.377 | 37.175 | 47.111 |  | | |
| quilt transition | 41 | 36.061 | 36.391 | 46.940 | 46.940 |  | | |
| [postmark](../benchmarks/tekko/0.42-postmark-480.csv.gz) play | 5,406 | 18.175 | 36.234 | 36.545 | 43.029 | 2752.24 | 35,800 | 17.514 |
| postmark menu | 390 | 18.190 | 36.317 | 37.120 | 53.951 |  | | |
| postmark transition | 58 | 18.307 | 52.841 | 58.619 | 58.619 |  | | |

## 0.43 · Under the Boughs

20 December · The 0.42 HUD said “Find Jory by the river” while he walked to school. The new guide uses his live activity. At 20:00 he is still on his way back from the barge. His scheduled arrival is 20:13. Simulated 144 reloads at six walkers' scheduled positions, then checked talk availability and departure speed. In all cases the player kept the original position and clock and the resident started walking again.

The Visitors trace matches 0.42 byte for byte. Added four distance-based views to the marker file. Reviewed [the path to the wagon](shots/willowShade.png) and [the walk to school](shots/riverbound.png) at 640×480 with both 320 and 480 internal widths. Checked the cloak and location captions on the 320 run. No exhausted tree ranges on Visitors, Crossing or Postmark. Visitors used the new shader on 4,424 of 6,828 frames. The peak was 7 masked calls and 700 masked triangles within a total peak of 67 calls and 55,315 triangles. Peak terrain residency rose from 6,869 to 7,087 KiB. The largest individual triangle count for coverage was in the Windmere orchard during Crossing at 2,916 triangles. A dither pattern can be visible on the nearest trunks. High glides still remove whole obstructing trees.

Desktop HP RTX 2050, SDL offscreen with GPU synchronization, CPUs 0 and 2, unpaced. Times in ms. The table omits the first presentation interval from the phase counts. First frame includes initialization following SDL startup. Peak RSS covers the whole run.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [visitors](../benchmarks/desktop/0.43-visitors-480.csv.gz) play | 5,984 | 0.217 | 0.364 | 0.438 | 2.148 | 129.43 | 150,172 | 0.090 |
| visitors menu | 747 | 0.202 | 0.344 | 0.469 | 0.757 |  | | |
| visitors transition | 96 | 0.281 | 0.497 | 0.682 | 0.682 |  | | |
| [crossing](../benchmarks/desktop/0.43-crossing-480.csv.gz) play | 9,453 | 0.236 | 0.407 | 0.470 | 2.279 | 99.89 | 151,596 | 0.116 |
| crossing menu | 506 | 0.203 | 0.343 | 0.435 | 0.477 |  | | |
| crossing transition | 84 | 0.313 | 0.501 | 2.279 | 2.279 |  | | |
| [postmark](../benchmarks/desktop/0.43-postmark-480.csv.gz) play | 5,406 | 0.231 | 0.298 | 0.400 | 2.221 | 99.22 | 150,424 | 0.105 |
| postmark menu | 390 | 0.234 | 0.326 | 0.394 | 0.510 |  | | |
| postmark transition | 58 | 0.276 | 0.703 | 1.438 | 1.438 |  | | |

Native Linux tests including ASan, UBSan, storage faults, audio, graphics and simulated input printed 433 PASS lines. ARM headless and sound tests under QEMU printed 160. Counts include repeated records. All 46 reference visibility frames matched. ARM package SHA-256 `59cf91c4513ce4b4954daa650dfcc6022e258d72c196dddaab066b8645971e02`. Format 23 unchanged.

## Physical 0.43.1

20 December · Original GA36-MB A23, 480×360. Preflight found 450,192 KiB available and 45.7 GiB free. Used the same 6,828-frame Visitors input in three supervised runs. The initial 0.43 preview passed its gameplay checks but missed more refreshes, so it stayed in staging. Replayed the installed 0.42 as a control. The revised 0.43.1 restricts the ordered mask to crowns on the edge of the sightline. Its executable SHA-256 is `d036e955e85e9df2e7b9e847e9e676d9e70c2c0520f1be8a20b306d64a038546`. Linux graphics and visibility tests also passed on the isolated 0.43.1 source.

| Visitors play · 5,984 frames | Mean ms | Over 27 ms | Frames with tree mask, all phases | Most masked calls | Most masked triangles |
|---|---:|---:|---:|---:|---:|
| Installed 0.42 | 24.43 | 34.66% | n/a | n/a | n/a |
| Staged 0.43 | 28.16 | 53.46% | 4,424 | 7 | 700 |
| Staged 0.43.1 | 25.09 | 38.32% | 1,414 | 3 | 252 |

The median and upper percentiles recovered. The mean still costs 0.66 ms above the control. No tree fallback occurred. The fixed run prepared 75 terrain pages, evicted 39 and held at most 36 at a time. Terrain peaked at 7,087 KiB, geometry at 55,315 triangles and calls at 62. Its longest transition included 66.519 ms of saving. Each row below separates ordinary play, menus and transitions. Times are milliseconds and peak memory and save values cover the whole run.


| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [0.42 Visitors](../benchmarks/tekko/0.42-visitors-recheck-480.csv.gz) play | 5,984 | 18.249 | 36.335 | 37.123 | 55.650 | 2753.18 | 35,888 | 12.590 |
| visitors-recheck menu | 747 | 18.329 | 36.385 | 37.180 | 45.914 |  | | |
| visitors-recheck transition | 96 | 19.195 | 44.752 | 53.773 | 53.773 |  | | |
| [0.43 Visitors](../benchmarks/tekko/0.43-visitors-480.csv.gz) play | 5,984 | 35.931 | 36.978 | 54.271 | 72.430 | 2948.48 | 37,436 | 11.994 |
| visitors menu | 747 | 18.321 | 36.387 | 37.149 | 42.899 |  | | |
| visitors transition | 96 | 23.598 | 50.593 | 53.374 | 53.374 |  | | |
| [0.43.1 Visitors](../benchmarks/tekko/0.43.1-visitors-480.csv.gz) play | 5,984 | 18.270 | 36.348 | 37.142 | 40.585 | 2774.54 | 35,812 | 66.519 |
| visitors menu | 747 | 18.304 | 36.366 | 37.217 | 72.140 |  | | |
| visitors transition | 96 | 19.204 | 51.534 | 75.161 | 75.161 |  | | |
| [0.43.1 Postmark](../benchmarks/tekko/0.43.1-postmark-480.csv.gz) play | 5,406 | 18.176 | 36.258 | 36.958 | 51.923 | 2754.59 | 36,116 | 34.783 |
| postmark menu | 390 | 18.194 | 36.293 | 37.109 | 37.178 |  | | |
| postmark transition | 58 | 18.648 | 53.533 | 54.606 | 54.606 |  | | |

The standard staging file for 0.43 was 2,721,639 bytes. For 0.43.1 the new option reused all 30 recordings and transferred 574,808 bytes. Local reconstruction also failed safely with a wrong executable, a missing or corrupt recording and existing output. The 0.42 game and verified save copy remain in the two `.pre-0431` locations. Postmark on installed 0.43.1 sent the green drawing and reloaded it with 34 coins and 105 XP. All four runs used disposable profiles. Verified the live app manifest, launcher script and running menu, removed the test files, synced and closed USB. These measurements used scripted controls. Hand feel and speaker balance still need a person.

## 0.44 · The Eighth Window

20 December · Linux desktop. The native run including sanitizers produced 463 PASS records. QEMU ARM user mode produced 174. Records include repeated tests and migrations in fresh processes. The combined driver exited on a signal after printing the final package hash. A separate `./build.sh package` returned zero, verified every file and found ARM hard float with highest GLIBC requirement 2.34. Executable SHA-256 `a6398276c6c7d02d90bc1a81306b2f925e6edbb77af0055caa88cc2ab12c95ab`. The three reference routes matched full geometry at 46 frames.

* Lark started before the bell story. Walked to the school, followed the task to the boat and back, tried an incorrect turn, saved partial rings, recovered, lit the window and stored tea before earning a home. Returned to Orrin with 36 XP. The school cannot grant a second reward. All 512 starts reach the light within twelve suggested turns. The closed cupboard, packing both ways and the eight discovery orders on the journal shelf are covered.
* Odyssey ran 70,984 input ticks. The same traveler began with Fox and the second fire, reached the original 18th ending with 1,149 XP, learned about the school from a loose page, found the hull before the slate and worked from the outside ring in. Reloaded with all 19 stories, both fires, 191 coins and 1,185 XP. Both routes ran with rendered controls at 320 and 480. The journal and save keep the underlying quest ID as earlier hidden pages become visible.
* The format 24 reader exercised prior versions 1–23. Six real v23 fixtures from 0629dd5 cover Blue Twine, the two water choices, the road, Fox and the earlier complete book. Checked invalid tags, rotations before both marks, an unconnected but lit window and incorrect place flags. Storage tests included ENOSPC, short writes, failed sync, failed rename, damaged CRC and newer versions.
* At 640×480 reviewed the [brass rubbing](shots/keelPrint.png), [classroom](shots/inClass.png) and [new roof light](shots/schoolAfter.png). Corrected the upper beam, camera framing, dry hull clue and the wait prompt. The revised check measures each of the two actions independently. Reviewed 21 points in a continuous 7,382-frame replay with mixer audio, 246.07 seconds including reading pauses in menus. The [37.8 second excerpt](shots/eighthWindow.mp4) starts on the way back to the round window. Reproduce the full recording with `ROUTE=lark ./build.sh capture`.

Desktop 480×360, two host CPUs (0,2), offscreen and synchronized GPU completion. Milliseconds per frame with peak KiB and peak save latency across all phases. Lark peaked at 54,377 triangles and 68 draw calls. These are host timings.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [lark](../benchmarks/desktop/0.44-lark-480.csv.gz) play | 5,569 | 0.203 | 0.340 | 0.448 | 2.185 | 130.37 | 147,968 | 0.108 |
| lark menu | 420 | 0.112 | 0.246 | 0.280 | 2.139 |  | | |
| lark transition | 42 | 0.239 | 0.522 | 0.597 | 0.597 |  | | |
| [odyssey](../benchmarks/desktop/0.44-odyssey-480.csv.gz) play | 30,924 | 0.253 | 0.445 | 0.523 | 2.433 | 101.68 | 154,904 | 0.127 |
| odyssey menu | 4,064 | 0.203 | 0.326 | 0.395 | 2.414 |  | | |
| odyssey transition | 503 | 0.281 | 0.496 | 0.586 | 2.807 |  | | |
| [visitors](../benchmarks/desktop/0.44-visitors-480.csv.gz) play | 5,984 | 0.212 | 0.361 | 0.434 | 2.155 | 102.80 | 150,936 | 0.097 |
| visitors menu | 747 | 0.201 | 0.337 | 0.456 | 0.817 |  | | |
| visitors transition | 96 | 0.279 | 0.487 | 0.569 | 0.569 |  | | |

## 0.45 · Finding your way

20 December · Linux. `./build.sh test` produced 467 PASS records including sanitizers and graphics. `./build.sh emulate` produced 176 under QEMU ARM. These totals include repeated routes, save migrations and runs in new processes. All 46 visibility frames matched full geometry. The hard-float package and all files passed verification. The executable SHA-256 is `d42dfbef47976ecba4f7d60ac3241bf9b22d7029bdaf24b68bc5b7ae81a681ae`. Reconstruction from 0.43.1 reused 28 unchanged command traces. The save writer stays at 24, with migrations from 1–23 and the storage fault tests.

* The Postmark replay sends the green picture, opens the list from the reply, steps away, reads the same reply and reloads. It tests two completed pages, a named pin on the map of a completed story, the return through two arches and the list near Orrin. XP remains 105 and coins 34. Glide covers both pictures.
* Lark opens a list with one new discovery and three earlier IDs hidden. The 71,032-tick Odyssey follows one character through [all nineteen stories](shots/completeList.png), checks the empty filters and reloads with both fires, 1,185 XP and 191 coins. At save requests and journal opens the controller tests compare preview distances with actual destinations on a copy of the game outside the mail course.
* Checked 64 arrivals at Orrin, 256 combinations of lamp progress, supplies and picked flowers, and four orders of resolving the patrol threats. Orrin remembers the unclaimed cottage, Len asks for the next missing part and Fen remembers the open chest. Reviewed Fox’s reply, the letterbox, the list reached from each caller, the checks at the end, the pinned lamp, the early school page and the nearby destinations at 640×480.

Desktop with GPU sync and CPUs 0 and 2. Times in ms. First frame separate. The Linux driver and memory footprint differ from the console.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [postmark](../benchmarks/desktop/0.45-postmark-480.csv.gz) play | 5,406 | 0.230 | 0.314 | 0.401 | 2.469 | 131.49 | 150,436 | 0.197 |
| postmark menu | 394 | 0.249 | 0.327 | 0.391 | 0.447 |  | | |
| postmark transition | 74 | 0.281 | 0.556 | 1.035 | 1.035 |  | | |
| [lark](../benchmarks/desktop/0.45-lark-480.csv.gz) play | 5,569 | 0.199 | 0.337 | 0.449 | 2.223 | 102.49 | 148,016 | 0.099 |
| lark menu | 422 | 0.110 | 0.247 | 0.269 | 2.062 |  | | |
| lark transition | 44 | 0.244 | 0.522 | 0.597 | 0.597 |  | | |
| [odyssey](../benchmarks/desktop/0.45-odyssey-480.csv.gz) play | 30,924 | 0.252 | 0.443 | 0.520 | 2.442 | 100.12 | 154,844 | 0.172 |
| odyssey menu | 4,070 | 0.202 | 0.324 | 0.398 | 2.221 |  | | |
| odyssey transition | 521 | 0.276 | 0.480 | 0.584 | 1.014 |  | | |

## Physical 0.45

20 December · original GA36-MB A23, armv7l, 450,628 KiB available at preflight. 1faa6eb ran through the supervisor with disposable data. The idle launcher and preview matched the expected checksums before staging. Reconstructed the package from the installed files and 1,394,051 transferred bytes. Ran Postmark from staging. Preserved the previous game and a verified snapshot of its saves under their respective `.pre-045` names. Verified the live game, launch script and home executable again after Odyssey. Launcher active, staging removed, sync finished, serial port released.

* Postmark took 127.34 s of sampled frames. The first reply, repeat visit, pin, list and trip to the bell left the green wings, 105 XP and 34 coins on Continue. 4,390 of 5,406 play samples were below 27 ms. None exceeded 45 ms.
* The installed Odyssey ran 35,516 frames, 806.41 s of samples. Verified all nineteen stories, both fires, the crown, Fox’s green wings, the Gannet branch, seven lamps and the lit window after reload. Final 191 coins and 1,185 XP. Terrain built 162 cells and evicted 126. Peak 36 resident, 10 near and 11 pending. No fallback on 645 arch pieces or 3,022 tree cutaway frames. 22,845 play samples (73.9%) were below 27 ms and 30 exceeded 45 ms. The longest play frame was 66.2 ms. Sustained one-refresh play still needs work.
* Times below are milliseconds. First frame includes startup and is separate from play. This is an input replay on physical hardware. Manual controls, speaker balance, suspend and longer battery play still need a person at the panel.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [postmark](../benchmarks/tekko/0.45-postmark-480.csv.gz) play | 5,406 | 18.175 | 36.259 | 36.993 | 41.722 | 2802.40 | 36,372 | 20.359 |
| postmark menu | 394 | 18.197 | 36.290 | 37.128 | 37.174 |  | | |
| postmark transition | 74 | 18.405 | 54.156 | 58.624 | 58.624 |  | | |
| [odyssey](../benchmarks/tekko/0.45-odyssey-480.csv.gz) play | 30,924 | 18.197 | 36.301 | 37.076 | 66.200 | 2799.43 | 36,000 | 59.658 |
| odyssey menu | 4,070 | 18.164 | 36.257 | 36.945 | 52.132 |  | | |
| odyssey transition | 521 | 18.296 | 51.537 | 54.315 | 55.204 |  | | |

## 0.46 · The Twelfth Ring

20 December · Linux x86-64. `./build.sh test` produced 486 PASS records including sanitizer runs, storage failure injection, virtual pad, sound, presentation and gameplay. `./build.sh emulate` produced 184 PASS records with QEMU ARM user mode. The standalone ARMv7 hard-float package and update from 0.45 passed host verification. After fixing the actor count, reran graphics, the full-geometry comparison and both measurements below. All 53 reference frames matched, including seven on the south road.

* Wedding walked from a new profile to the reeds and waited for Mallow. The 119.96 m road to the hawk and 104.27 m road to the tree share a bend. The replay resumes at a waiting hart and midway round the beech. It checks the three-flower autosave and the return to Jory for 49 total XP with no bell progress. The [pink route](shots/sunhartMap.png) shows the new timetable.
* Odyssey finds the tree first, rides with Rowan, resumes on the road and circles the other way at night. All 20 stories, 1,234 XP, 191 coins, the wreath and the original ending survived a restart. The [night view](shots/fullCircle.png) and the cottage door check the visible gifts at 320×240. The journal can reveal its last five stories in different orders. Tests cover 16 combinations of river, school and wedding progress.
* The format 25 run covers prior versions 1–24. Three disposable v24 fixtures from 1faa6eb preserve Fox, the school and the previous complete journal. Additional checks cover both lanes, every last unopened bud, rejection of an inconsistent ring, gliding over unopened flowers and fourteen full simulated days with different departure phases.
* `ROUTE=wedding ./build.sh capture` recorded 6,860 frames with mixer audio, 3 min 49 s including reading time. Reviewed the approach, waiting point, map tube, vow, circle and family reply. The camera now hides the hart when she would pass through the view of the traveler. The full recording stays local.

Desktop offscreen, CPU list 0,2, GPU synchronization enabled. Times in ms. RSS is process peak in KiB. The first frame includes startup. These are desktop timings.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [wedding](../benchmarks/desktop/0.46-wedding-480.csv.gz) play | 5,872 | 0.208 | 0.272 | 0.317 | 2.197 | 110.83 | 148,196 | 0.097 |
| wedding menu | 3 | 0.225 | 0.228 | 0.228 | 0.228 |  | | |
| wedding transition | 24 | 0.286 | 0.526 | 0.562 | 0.562 |  | | |
| [odyssey](../benchmarks/desktop/0.46-odyssey-480.csv.gz) play | 36,488 | 0.261 | 0.436 | 0.513 | 2.476 | 99.95 | 155,028 | 0.148 |
| odyssey menu | 4,086 | 0.201 | 0.323 | 0.389 | 2.166 |  | | |
| odyssey transition | 546 | 0.279 | 0.496 | 0.584 | 1.175 |  | | |

## 0.47 · Across the Valley

20 December · Linux x86-64. `./build.sh test` produced 486 PASS records including sanitizers, storage faults, graphics, virtual controller and audio. The first ARM run was interrupted during testing. A fresh `./build.sh emulate` completed with 184 PASS records. The package passed the hard-float and shared library checks. All 32 command files match 0.46. The verified update from that build takes 610,057 bytes. No changes to player progress, format 25 or the survey.

* Checked all 256 pages with all 16 close-neighbor masks, including paired edges, winding and complete coverage. The densest combined patch uses 6,254 of 8,000 triangles. `make check-visibility` matched all 53 samples against full geometry **at the same level of detail**. Reviewed the separate [glide](shots/aboveGreywater.png), roof, skyline and road views for tree silhouettes. Distant branches and hill shading intentionally differ from 0.46.
* Compared the same 20,758 Hearthvale play frames of Odyssey with 0.46. Mean triangles went from 34,928 to 29,909 (−14.4%), calls from 42.1 to 36.3. The 7,341 frames that used to submit 40,000 triangles or more dropped by 17.0% on average. The wedding walk dropped from 27,199 to 24,399 triangles on average. Synchronized desktop times were similar.
* Horizon buffers went from 2,497 KiB to 1,385 KiB. The CPU holds the bounded plans and index scratch. Odyssey peaked at 49,320 index bytes in one play frame, 300,192 bytes for a patch, 36 cached patches and 6,517 KiB of terrain geometry. Preparation peaked at 0.156 ms and patch submission at 0.509 ms. Pixel visibility and upload checks cover static scenery. Alpha effects, actors and the UI still have their own costs.

Desktop offscreen, RTX 2050, CPU list 0,2, GPU synchronization enabled. Milliseconds except for process high water in KiB. Each replay checks the result after reloading.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [wedding](../benchmarks/desktop/0.47-wedding-480.csv.gz) play | 5,872 | 0.206 | 0.265 | 0.332 | 2.107 | 116.44 | 148,988 | 0.117 |
| wedding menu | 3 | 0.219 | 0.220 | 0.220 | 0.220 |  | | |
| wedding transition | 24 | 0.285 | 0.561 | 0.588 | 0.588 |  | | |
| [postmark](../benchmarks/desktop/0.47-postmark-480.csv.gz) play | 5,406 | 0.226 | 0.291 | 0.387 | 2.231 | 103.01 | 151,040 | 0.116 |
| postmark menu | 394 | 0.237 | 0.321 | 0.392 | 0.431 |  | | |
| postmark transition | 74 | 0.265 | 0.495 | 1.036 | 1.036 |  | | |
| [odyssey](../benchmarks/desktop/0.47-odyssey-480.csv.gz) play | 36,488 | 0.266 | 0.433 | 0.515 | 2.537 | 102.42 | 156,368 | 0.207 |
| odyssey menu | 4,086 | 0.201 | 0.330 | 0.398 | 2.235 |  | | |
| odyssey transition | 546 | 0.286 | 0.508 | 0.608 | 1.116 |  | | |


[Endurance laps](../benchmarks/desktop/0.47-endurance-480.csv.gz) on CPUs 0,2 with ordinary unsynchronized submission covered 66 simulation minutes, 118,786 frames, 12 circuits and 176 saves. Each later lap built and evicted 123 cells. The cache stayed at 36. First and last play p95 were 0.190 and 0.197 ms. Median sampled live RSS rose from 163,128 KiB on the first lap to 166,096 on lap ten and stayed there through lap twelve. These samples contain desktop driver costs. They do not establish a handheld memory ceiling.

## Physical 0.46

20 December · original GA36-MB A23. 451,308 KiB available at preflight. The supervisor started each test on the idle unit with disposable data at 480×360. The unchanged launcher returned after each run. Verified the package and matched the installed executable to 2862cf4, with 0.45 and a verified copy of the player's data at `.pre-046`. The second handheld was untouched.

* Staged Wedding ran 5,900 frames. The ring, Jory's gift, 49 XP and unstarted bell quest survived a restart. The run prepared 99 cells and evicted 63. The most expensive build took 1.983 ms and the slowest upload took 1.346 ms of CPU time.
* Installed Postmark ran 5,875 frames, including Wick, Fox's reply, the quest list, a separate map pin, both arches back to town and a reload with 105 XP and 34 coins. Peak material switch time was 4.296 ms. No gate fallback.
* These are the baseline routes for 0.47. Times are milliseconds, with startup, menus and transitions separate. Controller commands come from recordings. Handheld buttons and subjective pacing still need human feedback.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [wedding](../benchmarks/tekko/0.46-wedding-480.csv.gz) play | 5,872 | 18.178 | 36.196 | 36.944 | 42.788 | 2779.69 | 36,288 | 14.140 |
| wedding menu | 3 | 18.450 | 36.188 | 36.188 | 36.188 |  | | |
| wedding transition | 24 | 33.399 | 48.398 | 51.073 | 51.073 |  | | |
| [postmark](../benchmarks/tekko/0.46-postmark-480.csv.gz) play | 5,406 | 18.175 | 36.256 | 36.987 | 47.031 | 2732.86 | 36,100 | 17.834 |
| postmark menu | 394 | 18.202 | 36.289 | 37.074 | 37.141 |  | | |
| postmark transition | 74 | 18.300 | 47.328 | 52.889 | 52.889 |  | | |

## 0.48 · The Letter Fox Kept

20 December · Linux x86_64. `./build.sh test` produced 505 PASS records including sanitizers, storage failures and graphics. ARMv7 QEMU produced 193. The visibility pass compared 53 frames with full geometry. All 39 packaged traces ran in separate desktop processes and verified the saved result after 222,470 frames in total. This includes the village, lamp, market, hunt, score, ride and wild routes that had lacked a packaged reload check. The 0.47 to 0.48 package update reused 31 identical traces and passed local reconstruction and overwrite protection.

* Read versions 1–25 and wrote 26. Retried the last four format 25 journeys from 306fd28 including both picture colors and the twenty-story Odyssey. Those saves only record the last color sent. Older overwritten replies cannot be recovered. A first delivery, a new wing color, the original words and a single XP award now survive another restart.
* Checked either wing of the tower first, the reminders from Una and Pip, both landings, Veil's thread and the early nest. Reviewed the [single record](shots/oneRecord.png), the [reply after recoloring](shots/roseLetter.png), Fox's letterbox and the return pin at 640×480. The comparison for hints now checks the journal lettering. The stream continues to move behind the translucent page.
* These runs used the HP RTX 2050, offscreen SDL, CPUs 0 and 2, GPU synchronization and disposable storage. Times are milliseconds. Handheld measurements are listed separately.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [score](../benchmarks/desktop/0.48-score-480.csv.gz) play | 1,476 | 0.266 | 0.462 | 0.563 | 2.030 | 125.34 | 147,392 | 0.172 |
| score menu | 347 | 0.197 | 0.248 | 0.431 | 1.016 |  | | |
| score transition | 41 | 0.317 | 0.498 | 0.552 | 0.552 |  | | |
| [glide](../benchmarks/desktop/0.48-glide-480.csv.gz) play | 5,398 | 0.232 | 0.311 | 0.433 | 2.206 | 104.08 | 151,036 | 0.114 |
| glide menu | 495 | 0.206 | 0.261 | 0.331 | 0.479 |  | | |
| glide transition | 63 | 0.252 | 0.512 | 0.965 | 0.965 |  | | |
| [river](../benchmarks/desktop/0.48-river-480.csv.gz) play | 2,118 | 0.236 | 0.401 | 0.459 | 2.103 | 108.87 | 147,616 | 0.080 |
| river menu | 430 | 0.195 | 0.283 | 0.412 | 0.994 |  | | |
| river transition | 66 | 0.271 | 0.453 | 0.550 | 0.550 |  | | |

## Physical 0.47

20 December · original GA36-MB A23. The console had 451,228 KiB available at the idle launcher. Matched 0.46's routes, internal size and unit. Wedding verified in staging, then Postmark verified on the installed build. The supervisor launched both with isolated profiles. Package, live binary, menu, backup and downloaded measurements passed checksums. Wall times in milliseconds. No physical button or human comfort test.

* Comparing only FIELD gameplay, the same 5,872 Wedding frames averaged 27,200 → 24,399 triangles and 39.7 → 33.0 draws. Mean frame interval went from 21.105 to 19.906 ms. Frames over 27 ms fell from 960 to 572. The run prepared 99 cells, evicted 63 and held at most 36. The longest cell preparation was 2.488 ms and the longest cell upload was 2.586 ms.
* The 739 Postmark FIELD frames averaged 35,888 → 29,330 triangles and 48.1 → 42.4 draws. Mean interval went from 26.459 to 24.051 ms. Frames over 27 ms fell from 338 to 241. Neither run needed a tree or arch fallback.
* Both routes still missed refreshes. A single pair of measurements cannot isolate driver and scheduling variability. The main reduction was in presentation time. Median CPU submission in FIELD increased slightly on both routes. The geometry estimate rose 559 KiB. Monitor the 40.207 ms peak save on Postmark.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [wedding](../benchmarks/tekko/0.47-wedding-480.csv.gz) play | 5,872 | 18.158 | 36.154 | 36.358 | 41.087 | 2781.72 | 36,432 | 17.585 |
| wedding menu | 3 | 18.222 | 36.079 | 36.079 | 36.079 |  | | |
| wedding transition | 24 | 30.166 | 44.899 | 50.667 | 50.667 |  | | |
| [postmark](../benchmarks/tekko/0.47-postmark-480.csv.gz) play | 5,406 | 18.171 | 36.242 | 36.815 | 46.836 | 2778.60 | 36,364 | 40.207 |
| postmark menu | 394 | 18.194 | 36.348 | 37.123 | 37.762 |  | | |
| postmark transition | 74 | 18.264 | 36.446 | 50.304 | 50.304 |  | | |

## 0.49 · A Hill of Pink Sheep

20 December · Linux x86_64. `./build.sh test` produced 533 PASS records, including sanitizer runs, failure injection, rendering and audio. All 40 packaged traces ran in fresh desktop processes with a final read from disposable storage, 229,143 frames in total. Visibility matched full geometry on 60 frames. ARMv7 QEMU produced 206 PASS records. The cross-build passed ELF, package and checksum checks.

* Imported versions 1–26 and wrote 27. The four new migration fixtures are isolated Glide, Naturalist, Wedding and Odyssey journeys generated by the headless build of 317dc7f. Checked the two requests at Len in both orders, repeated conversations and each payout. Followed a driven sheep through a partial save without calling it. Checked a day of routes for separation and clearance. The turnout after Marn's wake-up reconstructs from time alone.
* Pasture took 4,876 frames. The traveler led one ewe first, another two together and went back for the morning climb. Odyssey brought all three in together on Rowan and finished with 21 stories complete and 1,272 XP in 42,918 frames. Reviewed [the hill](shots/hillView.png), [the blanket](shots/freshBlanket.png), [turnout](shots/turnout.png) and [breakfast](shots/breakfast.png).
* The first recording showed the traveler crossing a decorative west rail. Shifted its end away from the walking line and recorded the full journey again. The local capture has 5,626 frames at 30 Hz, 640×480, 187.53 s including reading pauses, with game audio. The off-road fences still lack collision. The roof camera check keeps the lens clear of the eaves, though looking directly away from a close wall can temporarily hide the rider.
* HP RTX 2050, offscreen SDL, CPUs 0 and 2, synchronized GPU, separate runs. Intervals and save costs in ms. A competing capture during an earlier pair of runs raised play p95 to 1.352 ms and 1.040 ms respectively.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [pasture](../benchmarks/desktop/0.49-pasture-480.csv.gz) play | 4,845 | 0.259 | 0.425 | 0.475 | 2.429 | 128.22 | 147,288 | 0.150 |
| pasture menu | 5 | 0.286 | 0.459 | 0.459 | 0.459 |  | | |
| pasture transition | 25 | 0.325 | 0.564 | 0.578 | 0.578 |  | | |
| [odyssey](../benchmarks/desktop/0.49-odyssey-480.csv.gz) play | 38,268 | 0.270 | 0.442 | 0.523 | 2.335 | 101.43 | 156,164 | 0.197 |
| odyssey menu | 4,089 | 0.201 | 0.330 | 0.409 | 2.178 |  | | |
| odyssey transition | 560 | 0.290 | 0.519 | 0.588 | 1.041 |  | | |

## Physical 0.49

20 December · original GA36-MB A23. The idle launcher reported 450,628 KiB available. Applied a verified 1,603,742-byte update from 0.47, including the 0.48 fixes. Glide verified the initial pink reply after changing the Leafwing to green and reloading. The regular save directory was copied, synchronized and checked file by file before the switch. The previous game and data snapshot carry the suffix `.pre-049`. The installed executable, package manifest and existing launcher passed the final checks.

* Used stock supervision, 480×360, isolated profiles and the packaged controller commands. Pasture finished with 38 XP, Len’s blanket and the turnout on day two. Score verified both records and the melody at 65 XP. River took the glass ferry before iron and kept the crown and Glassbinder coat at 125 XP. These are physical replay measurements. A player has yet to evaluate these controls on the panel.
* Pasture held at most 36 near cache entries. Built 37, evicted one. Peak preparation was 1.784 ms, upload 2.014 ms. Of 4,845 play frames, 1,272 exceeded 27 ms. Above the barn, frames 3,663 through 4,201 held 43,702 triangles. 270 of those 539 frames missed one refresh. This is a repeatable place to measure the cost of views across the barley.
* Intervals, cold first frame and save times in ms. Each CSV is a checksum-verified copy from the console.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [glide](../benchmarks/tekko/0.49-glide-480.csv.gz) play | 5,398 | 18.189 | 36.257 | 36.974 | 37.370 | 2775.35 | 36,176 | 34.108 |
| glide menu | 495 | 18.204 | 36.294 | 37.032 | 37.299 |  | | |
| glide transition | 63 | 18.253 | 37.192 | 49.007 | 49.007 |  | | |
| [pasture](../benchmarks/tekko/0.49-pasture-480.csv.gz) play | 4,845 | 18.211 | 36.254 | 36.997 | 47.035 | 2805.41 | 36,240 | 34.202 |
| pasture menu | 5 | 35.112 | 35.199 | 35.199 | 35.199 |  | | |
| pasture transition | 25 | 19.373 | 36.207 | 37.083 | 37.083 |  | | |
| [score](../benchmarks/tekko/0.49-score-480.csv.gz) play | 1,476 | 18.198 | 36.228 | 37.032 | 51.676 | 2768.46 | 36,000 | 16.940 |
| score menu | 347 | 18.233 | 36.345 | 37.063 | 37.109 |  | | |
| score transition | 41 | 18.302 | 36.188 | 37.813 | 37.813 |  | | |
| [river](../benchmarks/tekko/0.49-river-480.csv.gz) play | 2,118 | 18.167 | 36.159 | 36.446 | 45.621 | 2783.13 | 36,168 | 32.879 |
| river menu | 430 | 18.143 | 36.021 | 36.262 | 37.115 |  | | |
| river transition | 66 | 18.319 | 36.957 | 49.601 | 49.601 |  | | |

## 0.50 · Over the Rails

20 December · Linux x86_64. `./build.sh test` produced 543 PASS records including sanitizers, failure injection, image checks and audio. 210 on the ARMv7 QEMU run. The cross-built ELF and standalone package passed inspection including all 41 traces. Those traces ran for 232,291 frames through separate desktop application processes with a disposable readback for each. 67 selected views matched full geometry.

* The 3,136-frame Hedges route starts a new character, earns Rowan on the post road and rides out to the field. Save over a rail, reload, clear it both ways, ride up to the windmill and reload there. Reviewed the [crossing](shots/aboveRail.png). Tested 32 combinations of running, jumping, stopping, riding, direction and landing over posts or spans. Checked ground, camera, projectile and old position recovery at all 33 spans. The farm openings preserve the cart road and the route through the barley.
* Checked a repeat ride with a map pin or an unfinished errand, starting and cancelling the run, hints through a resumed clock, the apple reached next, and the need to dismount at Fox’s lilies. Odyssey completes all 21 stories in 42,928 frames. Save format 27 continues to load earlier formats. Save recovery gives a mounted traveler the full 49 cm radius.
* An aborted crossing can return the traveler to their last safe footing. Test the partial stick feel on a real controller. Sheep stay on the hill side of the new rails. The bounds leave space for existing format 27 clover positions.
* Measurements in ms on the HP RTX 2050 with CPUs 0 and 2, offscreen SDL and GPU synchronization. These are separate from the A23 results.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [hedges](../benchmarks/desktop/0.50-hedges-480.csv.gz) play | 2,961 | 0.264 | 0.418 | 0.474 | 2.284 | 106.36 | 149,700 | 0.101 |
| hedges menu | 146 | 0.231 | 0.302 | 1.016 | 2.111 |  | | |
| hedges transition | 28 | 0.298 | 0.572 | 0.592 | 0.592 |  | | |
| [longroad](../benchmarks/desktop/0.50-longroad-480.csv.gz) play | 8,628 | 0.196 | 0.258 | 0.361 | 2.320 | 102.47 | 148,792 | 0.100 |
| longroad menu | 801 | 0.189 | 0.225 | 0.419 | 2.166 |  | | |
| longroad transition | 22 | 0.226 | 0.410 | 0.439 | 0.439 |  | | |
| [odyssey](../benchmarks/desktop/0.50-odyssey-480.csv.gz) play | 38,278 | 0.269 | 0.440 | 0.522 | 2.408 | 99.76 | 155,632 | 0.181 |
| odyssey menu | 4,089 | 0.200 | 0.328 | 0.404 | 2.293 |  | | |
| odyssey transition | 560 | 0.291 | 0.519 | 0.584 | 1.042 |  | | |

## Physical 0.50

20 December · Original GA36-MB A23 at the idle launcher. Verified the 0.49 executable, manifest, selector and home process, then transferred a 1,500,896 byte update and verified the reassembled 0.50 package from 74a58b2. The staged Hedges trace used the post run, saved in the middle of a mounted rail crossing and jumped both ways. Kept the old game and a verified save directory under matching `.pre-050` names. Rechecked the live hashes and ran Pasture from the installed directory. Both supervisor launches used disposable profiles and a 480×360 scene. These are automatic controller traces with real drawing, storage and presentation. Both passed reward readback and returned to the existing home menu. Times are in ms.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [hedges](../benchmarks/tekko/0.50-hedges-480.csv.gz) play | 2,961 | 18.248 | 36.273 | 37.019 | 41.574 | 2801.25 | 35,992 | 15.540 |
| hedges menu | 146 | 18.221 | 36.209 | 36.278 | 36.320 |  | | |
| hedges transition | 28 | 20.374 | 37.839 | 51.015 | 51.015 |  | | |
| [pasture](../benchmarks/tekko/0.50-pasture-480.csv.gz) play | 4,845 | 18.208 | 36.256 | 37.013 | 42.824 | 2748.68 | 36,452 | 26.172 |
| pasture menu | 5 | 18.387 | 36.250 | 36.250 | 36.250 |  | | |
| pasture transition | 25 | 22.703 | 37.067 | 40.075 | 40.075 |  | | |

The Hedges horizon and village warmups took 196.78 and 192.19 ms. Pasture took 195.70 and 191.38 ms. Pasture had 1,268 play frames over 27 ms. In frames 3,663–4,201 looking at the barn, 270 of 539 frames exceeded 27 ms. This view submitted 43,446 triangles in 37 calls with a mean frame time of 27.225 ms. Keep the trace and camera for the next comparison. A hands-on pass for jump timing and button feel remains open.

## 0.51 · The Clock Remembers

20 December · Linux x86_64 and QEMU ARM. `./build.sh test` produced 552 PASS records including ASan, UBSan, failure injection and GLES checks. 213 through ARM emulation. All 42 desktop replays read back the expected progress in separate processes across 235,512 frames. ARMv7 package and manifest passed inspection. The physical comparison is pending.

* `beforebell` takes the archive before the river. No weapons, no meeting with Orrin. Check the [warning](shots/clockWarn.png), two saved notes, then get the cuff, stop the hound and return. Cinder goes to the belfry. The first conversation with Orrin pays the reward, a second keeps the amount unchanged. Reload inside the cottage with 61 coins and 180 XP. Also tested 18 combinations of clock note, order and equipment and an older victory without a weapon.
* Screened 1,529 boxes. Checked rays to all top corners against both meshes. Checked all 256 pages, 16 neighbor masks, paired seams and each plot's bounds. 74 frames matched a full scenery submission and 23 farm and valley pictures also matched 0.50 on the same host. The same Pasture controller trace submitted a mean of 25,853 triangles in 39.9 calls during play, previously 31,596 in 33.9 calls. The barn view submitted 36,512 triangles in 54 calls. See [0.50](#physical-050) for the corresponding handheld baseline.
* Linux offscreen 480×360 with GPU sync on the HP RTX 2050, CPUs 0 and 2. QEMU tests were running separately during these measurements. Pasture's first frame took 2.064 seconds. The two following launches took about 0.11 seconds. Startup includes SDL and driver initialization. All table timings in ms.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [pasture](../benchmarks/desktop/0.51-pasture-480.csv.gz) play | 4,845 | 0.274 | 0.442 | 0.575 | 2.296 | 2063.99 | 148,068 | 0.115 |
| pasture menu | 5 | 0.286 | 0.621 | 0.621 | 0.621 |  | | |
| pasture transition | 25 | 0.389 | 0.625 | 0.690 | 0.690 |  | | |
| [beforebell](../benchmarks/desktop/0.51-beforebell-480.csv.gz) play | 3,044 | 0.264 | 0.518 | 0.655 | 2.554 | 110.49 | 147,364 | 0.094 |
| beforebell menu | 112 | 0.222 | 0.511 | 0.546 | 0.564 |  | | |
| beforebell transition | 64 | 0.229 | 0.469 | 0.619 | 0.619 |  | | |
| [longroad](../benchmarks/desktop/0.51-longroad-480.csv.gz) play | 8,628 | 0.208 | 0.308 | 0.379 | 2.337 | 107.39 | 148,928 | 0.096 |
| longroad menu | 801 | 0.200 | 0.290 | 0.527 | 2.030 |  | | |
| longroad transition | 22 | 0.269 | 0.355 | 0.466 | 0.466 |  | | |

## Physical 0.51

20 December. Original GA36-MB A23, supervisor, 480×360 internal with native UI. The staged [f19d483](https://github.com/lukifer23/The-Hollow-Crown/commit/f19d4835cf876fe81ccc019dc79fa2f124c1cb8c) package passed the unarmed Cradle Hall route through a reload in the cottage. Its executable SHA-256 is `28962450c71aa7737408f53b5780fade347b1ef5d823e9c158486e19b9624fa7`. Copied and compared the 0.50 save directory, retained the old app as well and verified the live manifest and existing launcher. Pasture and Long Road ran from the installed path. All three used disposable on-card profiles and replay commands. Times below are milliseconds. This measures replay and storage behavior. Physical button feel still needs player feedback.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [beforebell](../benchmarks/tekko/0.51-beforebell-480.csv.gz) play | 3,044 | 18.194 | 36.250 | 37.021 | 52.051 | 2778.43 | 36,384 | 25.766 |
| beforebell menu | 112 | 18.177 | 36.187 | 36.371 | 36.965 |  | | |
| beforebell transition | 64 | 18.201 | 36.272 | 47.279 | 47.279 |  | | |
| [pasture](../benchmarks/tekko/0.51-pasture-480.csv.gz) play | 4,845 | 18.188 | 36.203 | 36.967 | 52.986 | 2803.02 | 36,432 | 42.026 |
| pasture menu | 5 | 18.251 | 18.478 | 18.478 | 18.478 |  | | |
| pasture transition | 25 | 35.910 | 38.505 | 52.284 | 52.284 |  | | |
| [longroad](../benchmarks/tekko/0.51-longroad-480.csv.gz) play | 8,628 | 18.152 | 36.115 | 36.277 | 48.096 | 2827.37 | 36,440 | 17.962 |
| longroad menu | 801 | 18.153 | 36.225 | 36.383 | 38.016 |  | | |
| longroad transition | 22 | 18.216 | 36.175 | 36.420 | 36.420 |  | | |

The Pasture rows line up across the two physical runs by frame, phase, area and actor triangle count. In frames 3,663–4,201 inclusive (539 play frames) the view over the barn went from 43,446 triangles / 37 calls to 36,512 / 54. Mean frame interval came to 27.225 ms and 27.224 ms respectively. Both had 270 frames above 27 ms. Mean CPU-side draw time increased from 7.417 to 7.598 ms. Fewer triangles produced no measurable benefit to cadence in that view.

Over all 4,845 play frames, 1,268 intervals exceeded 27 ms in [0.50](#physical-050) and 972 in 0.51. The mean fell from 22.886 to 21.782 ms. The worst rose from 42.824 to 52.986 ms at frame 2,448, including a 35.776 ms swap and no page upload or save. Keep the broader culling change for now. This is one pair of runs. Repeat on the same route when changing the renderer.

## 0.52 · The Bellcut

20 December. Linux x86_64, offscreen SDL2. `./build.sh test` produced 574 PASS records including ASan, UBSan, storage faults and image tests. The ARMv7 headless and mixer suites under QEMU produced 222 PASS records. All 43 rendered replays verified the saved outcome over 244,898 frames. `make check-visibility` compared 89 samples with full static submission, including 15 in Bellcut. The wedding map follows the player 69 pixels south at the tree. The same 111 × 117 pixel test now checks the translated trail at its original threshold. The ARM compiler caught a missing stdlib declaration in the chart. With it, the desktop loadable code and data are byte-identical after excluding the build ID.

* The CPU walk checked 4,071 m of connecting roads at intervals up to 20 cm, with a largest sampled rise of 28.2 cm. All 10,200 common edge samples matched. Every directed pair of the 30 places had a plan, peaking at 7,574 nodes in a leg. Ten off-road returns include both a rider and a walker on five steep shelves. A separate five-metre sample around the cut found a route for 13,846 mounted start and destination pairs.
* The `bellcut` replay starts without equipment or a quest conversation. Measured by summing horizontal movement during play, 18,772 ticks took the traveler 1,439.64 m through 62 cell boundaries, with 819.80 m south of the sheet join. The ground reached 69.90 m. The final bank has six observations, 18 XP and no bell flags. The [capture notes](FIELD_NOTES.md#the-bellcut-camera-study) include both the sledge and the map.
* The streaming counters recorded 172 patch preparations, 136 evictions and a maximum of 36 retained. Peak upload 202,464 bytes. CPU preparation median / p95 / p99 / worst came to 0.0576 / 0.103 / 0.1073 / 0.1096 ms. Upload calls took 0.0248 / 0.0947 / 0.3695 / 0.4375 ms. No complete landscape replacement. The four format 27 fixtures from f19d483 migrated with their payloads byte-identical and no new observations.

RTX 2050, CPU affinity 0 and 2, synchronized GPU, no display pacing. Frame and save times are in ms. QEMU was also running a headless suite. These figures describe the laptop.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [bellcut](../benchmarks/desktop/0.52-bellcut-480.csv.gz) play | 8,625 | 0.198 | 0.320 | 0.456 | 2.248 | 131.75 | 154,032 | 0.102 |
| bellcut menu | 731 | 0.159 | 0.186 | 0.424 | 0.882 |  | | |
| bellcut transition | 29 | 0.250 | 0.538 | 0.544 | 0.544 |  | | |
| [longroad](../benchmarks/desktop/0.52-longroad-480.csv.gz) play | 8,628 | 0.205 | 0.296 | 0.373 | 2.172 | 116.22 | 154,536 | 0.096 |
| longroad menu | 801 | 0.195 | 0.231 | 0.499 | 2.177 |  | | |
| longroad transition | 22 | 0.256 | 0.323 | 0.472 | 0.472 |  | | |
| [pasture](../benchmarks/desktop/0.52-pasture-480.csv.gz) play | 4,845 | 0.271 | 0.431 | 0.477 | 2.293 | 109.04 | 152,420 | 0.162 |
| pasture menu | 5 | 0.290 | 0.462 | 0.462 | 0.462 |  | | |
| pasture transition | 25 | 0.332 | 0.495 | 0.710 | 0.710 |  | | |

## Physical 0.52

20 December. Original GA36-MB A23, supervisor, 480×360 internal, native interface. The staged [943eed3](https://github.com/lukifer23/The-Hollow-Crown/commit/943eed3) build ran Bellcut through the first journey, save, reload and six sightings. After comparing the save snapshot and retaining the 0.51 application, verified the installed manifest and existing menu hashes. Long Road and Pasture ran from the installed path. All three command replays used disposable on-card profiles and passed the checks after reload. Executable SHA-256 `caab6d5ff84ccd9d3a9a626d0c039b8bc7cec2f91ee86b5975c85890cb0af863`. Times in ms. The first rendered frame is separate from play, menus and transitions.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [bellcut](../benchmarks/tekko/0.52-bellcut-480.csv.gz) play | 8,625 | 18.148 | 36.052 | 36.264 | 54.897 | 2836.07 | 38,184 | 17.290 |
| bellcut menu | 731 | 18.141 | 36.190 | 36.306 | 38.019 |  | | |
| bellcut transition | 29 | 18.217 | 44.095 | 44.579 | 44.579 |  | | |
| [longroad](../benchmarks/tekko/0.52-longroad-480.csv.gz) play | 8,628 | 18.154 | 36.135 | 36.291 | 61.546 | 2829.18 | 36,944 | 28.835 |
| longroad menu | 801 | 18.155 | 36.242 | 36.964 | 38.357 |  | | |
| longroad transition | 22 | 18.325 | 36.072 | 36.253 | 36.253 |  | | |
| [pasture](../benchmarks/tekko/0.52-pasture-480.csv.gz) play | 4,845 | 18.215 | 36.221 | 36.958 | 62.132 | 2833.64 | 36,936 | 51.908 |
| pasture menu | 5 | 18.131 | 18.385 | 18.385 | 18.385 |  | | |
| pasture transition | 25 | 32.854 | 37.021 | 49.576 | 49.576 |  | | |

* Bellcut prepared 172 patches, evicted 136 and kept at most 36. Largest upload 202,464 bytes. CPU preparation median / p95 / p99 / worst came to 1.043 / 1.776 / 2.086 / 2.829 ms. Upload calls took 0.512 / 1.035 / 1.703 / 1.865 ms. No whole landscape changes. Of 8,625 play frames, 512 exceeded 27 ms.
* Both northern traces align with [0.51](#physical-051) by play frame, area, actors, actor triangles and near triangles. Long Road went from 687 to 770 frames above 27 ms, with mean interval 19.584 to 19.759 ms. Mean horizon triangles rose from 7,629 to 8,360. Pasture went from 972 to 1,187 frames above 27 ms, mean interval 21.782 to 22.590 ms. Mean horizon triangles rose from 9,027 to 11,109. The view over the barn still submitted 36,512 triangles in 54 calls with 269 of 539 frames over 27 ms. Inspect the distant southern geometry elsewhere on this route.
* All three routes had one early play frame over 50 ms in the draw alone (Bellcut 54, Long Road 159, Pasture 41). No save or cell preparation on these frames. Pasture frame 1,072 included a 51.908 ms save. Keep that observation separate from the cost of drawing. This is one run per route. Button feel, sound and long thermal behavior still need player testing.

## 0.53 · Story so far

20 December. 579 PASS records from the Linux suite including ASan, UBSan, storage fault injection and graphics. All 43 rendered traces checked the final save, 244,917 frames total. The 89 full-geometry samples matched. The twoRivers test uses independent disposable slots, both flows, the same string of seven sails and returns before and after Jory and the eighth window. The return journey derives the Blackroot page from the original 0.28 bank, with the old road appearing after the next save.

* Inspected the [new traveler](shots/firstPage.png), Pause, the [Gannet memory](shots/waterCard.png), the other eight prints and the quest list at 640×480. Moved an incorrect Y prompt from Fox's reply to Pause and added a rendered assertion for each screen. The nine picture regions must match the offline atlas in reading order even with the world set to 320×240. All 21 stories still finish with 1,272 XP and 191 coins.
* Capturing all of Odyssey exceeded the former 96-image limit. The desktop program now takes 384 requests, sorts them once and visits the next target only. The full gallery ran with 214 views. A subsequent Pause marker brings the trace to 215.
* To investigate the early [0.52 stalls](#physical-052), recorded the first nonempty southern ground submission in a temporary instrumented desktop build. It fell on Bellcut frame 54, Long Road 159 and Pasture 41. All three correspond to the long physical draws. Warm the material during initial loading and measure the same frames on the A23.

RTX 2050, offscreen SDL2, affinity 0 and 2, synchronized GPU, no display pacing, QEMU suite running concurrently. Times in ms. Desktop memory includes the graphics driver.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [odyssey](../benchmarks/desktop/0.53-odyssey-480.csv.gz) play | 38,278 | 0.273 | 0.451 | 0.535 | 2.632 | 106.97 | 162,520 | 0.192 |
| odyssey menu | 4,100 | 0.203 | 0.329 | 0.404 | 2.325 |  | | |
| odyssey transition | 568 | 0.295 | 0.536 | 0.624 | 2.259 |  | | |

ARMv7 hard-float package verified. QEMU produced 224 PASS records including both channels after reload. The full archive SHA-256 is `0f2bb75e78769a0bb1c645977fecc72a12cd917c0495c4298f057cac7ca6ca11`. The update from 0.52 reconstructed the package with 42 unchanged traces and rejected a wrong base. Physical validation here ends at [0.52](#physical-052).

## 0.53.1 · Across the divide

20 December. Linux release and sanitizer suite with graphics, mesh, input, audio and storage faults, 579 PASS records. The independent ray test now checks nine points across each box top. 4,975 boxes screened, 9,193 kept. All 98 captures matched an unculled build, including 24 on the Bellcut route. All 43 rendered traces checked the result from disk after 244,917 frames.

* On desktop the field log read `mask 3` during offscreen loading. The first southern horizon in the actual game still appears at frames 41, 54 and 159 on Pasture, Bellcut and Long Road respectively. Both player and gameplay page slots stay in place.
* A/B submission counts below use the same traces and Linux GLES host, before and after the tighter ridge floors. Pairs match by play frame, area and actor triangles. Over the barley barn (Pasture 3,663–4,201) 36,512 triangles in 54 calls fell to 35,272 in 51. These are geometry counts. They cannot predict the A23 timings.
* A trial carrying partially hidden rays across multiple ridges saved another 76–114 triangles on average. Kept the simpler single-line test with twice the horizontal resolution, the same 41,728 bytes of heights and thirteen lines per direction.

| Route | Mean triangles before | After | Mean calls before | After |
|---|---:|---:|---:|---:|
| Pasture | 27,935 | 27,300 | 42.57 | 42.15 |
| Bellcut | 18,928 | 18,449 | 36.89 | 36.66 |
| Long Road | 21,165 | 20,643 | 39.35 | 39.10 |

QEMU ARM suite, 224 PASS records. Verified ARMv7 hard-float package and the 1,951,967-byte staged update built against 0.52, including all 42 unchanged controller files. Full archive SHA-256 `cd9104049f4040d007d1934b63197675835945129d21c8abac205ad2c69979e6`.

## Physical 0.53.1

20 December, original GA36-MB A23. Idle launcher, 449,860 KiB available, 45.4 GiB free on the player card, 62.9 MiB free on tmpfs. Verified the live 0.52 package, launcher, staged transfer and reconstructed files. Pasture ran from staging. Kept 0.52 and compared each file in the player data snapshot before installing 264d5b4. Long Road and Bellcut ran from the new application. All tests use disposable card profiles, controller traces at two ticks per frame and the real SDL/KMSDRM display. Times in ms.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [pasture](../benchmarks/tekko/0.53.1-pasture-480.csv.gz) play | 4,845 | 18.206 | 36.213 | 36.979 | 58.973 | 2919.53 | 38,112 | 15.897 |
| pasture menu | 5 | 18.356 | 36.250 | 36.250 | 36.250 |  | | |
| pasture transition | 25 | 30.611 | 36.321 | 49.283 | 49.283 |  | | |
| [longroad](../benchmarks/tekko/0.53.1-longroad-480.csv.gz) play | 8,628 | 18.152 | 36.127 | 36.290 | 37.731 | 2937.81 | 38,048 | 40.959 |
| longroad menu | 801 | 18.156 | 36.261 | 37.033 | 37.648 |  | | |
| longroad transition | 22 | 18.226 | 36.278 | 52.808 | 52.808 |  | | |
| [bellcut](../benchmarks/tekko/0.53.1-bellcut-480.csv.gz) play | 8,625 | 18.148 | 35.948 | 36.232 | 37.213 | 2930.29 | 37,884 | 28.692 |
| bellcut menu | 731 | 18.141 | 36.104 | 36.385 | 37.587 |  | | |
| bellcut transition | 29 | 18.225 | 45.670 | 46.334 | 46.334 |  | | |

* Loading submitted both ground paintings before the menu (`mask 3`). The extra survey took 55.72 / 57.35 / 59.63 ms for Pasture / Long Road / Bellcut. The first southern horizon remained at the [same frames as 0.52](#physical-052). On Pasture frame 41, draw fell from 53.603 to 6.440 ms. On Long Road frame 159, 60.188 to 6.072 ms. On Bellcut frame 54, 53.437 to 6.377 ms. The new frame intervals were 18.113 / 18.166 / 18.113 ms.
* The same 539 frames at the barn still missed a refresh 269 times. Mean interval 27.191 to 27.190 ms despite 1,240 fewer submitted triangles and three fewer calls. Across Pasture the count over 27 ms fell from 1,187 to 1,130, with mean interval 22.590 to 22.377 ms. Across Long Road it fell from 770 to 733 and mean interval 19.759 to 19.682 ms. A single pair of runs gives limited evidence on steady-state speed.
* Pasture frame 2 took 58.973 ms, including 57.076 ms in draw without a save. The slow draw breakdown put 26.95 ms in the final interface portion. This is a separate first-play cost, also visible to a lesser extent on 0.52. Keep testing the first play and menu frames independently. Long Road had one 40.959 ms save.
* Bellcut went from 512 to 476 play frames over 27 ms, with mean interval 19.217 to 19.139 ms. The near cache loaded 172 patches, dropped 136 and topped out at 36. Play frames across the three pairs match on index, actors, actor triangles and area. Each test verified final state after reload. Retrieved and hashed the CSVs, verified the live manifest and unchanged menu, removed test files, synced and returned the handheld to the launcher. No manual controller result is inferred.

## 0.54 · A Place at the Table

20 December on the development laptop. No installation or test run of this build on a handheld. Measurements below use SDL offscreen, NVIDIA RTX 2050, 480×360 internal, 640×480 UI, CPUs 0 and 2 and GPU sync. Linux tests ran on the same host. Milliseconds. The desktop driver and its allocations don't represent the A23.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [social](../benchmarks/desktop/0.54-social-480.csv.gz) play | 1,807 | 0.307 | 0.479 | 0.563 | 2.180 | 113.32 | 152,136 | 0.116 |
| social menu | 783 | 0.208 | 0.255 | 0.429 | 2.283 |  | | |
| social transition | 81 | 0.314 | 0.506 | 0.715 | 0.715 |  | | |
| [odyssey](../benchmarks/desktop/0.54-odyssey-480.csv.gz) play | 38,934 | 0.278 | 0.464 | 0.553 | 2.457 | 108.78 | 162,568 | 0.206 |
| odyssey menu | 4,572 | 0.210 | 0.341 | 0.422 | 2.270 |  | | |
| odyssey transition | 642 | 0.301 | 0.532 | 0.604 | 0.759 |  | | |


* `./build.sh test` produced 617 PASS lines across native, sanitizer, mixer, graphics, input, content, history and storage checks. These include repeated suites. 44 full application replays verified 248,791 frames. 98 views matched the uncropped terrain pass. The animated breakfast measured 5,166 peak geometric triangles over 420 seated poses, with three separately printed faces.
* `social` begins with an empty slot, reads the two tower records, learns Una's song, asks Marn first, tries both cancellations, stamps a duck and shares another meal. Ends with 83 XP, zero coins, an unarmed traveler and both stories finished. `odyssey` approaches through Pip after the original 21 stories, stamps the door and visits home. 44,149 frames, 22 complete entries, 1,290 XP, 191 coins, Fox's green wings, both fires, Gannet and the engraved band. Both routes re-read the choice from storage at confirmation.
* Six disposable format 28 banks from c3db0b4 migrated with identical bytes from offset 16 through the final field. The reader unit checked 44, 25 and 24 available answers on three historical travelers with different witnesses and both water choices, plus 22 alternating writes each across slots one and two. Preserved slot zero. Fault injection now carries a pending conversation. Unknown domains, topics, owners, future stamps and a full bank of unknown pairs protected the good peer.
* During review the needle pointed through Pip while Pip studied the bell. Added a two-sided check and a foot and saddle regression. Moved the camera clear of the restored lantern, tightened reach from the inn door, and raised the [cottage gift](shots/littleDoor.png) above existing plants. Reviewed [the apology](shots/apology.png), [the two marks](shots/twoMarks.png) and frames from a continuous 5,492-frame recording with game audio and extra dialogue reading time.
* QEMU ARM produced 241 PASS lines. The verified ARMv7 hard-float archive has SHA256 `eea900026a3805695018410d5b7b1cdcfd8e19b5577ca08b9fcc68301d88ce67`. The 1,461,923-byte update reconstructed the package from 0.53.1, reused 42 unchanged replays and refused a mismatched base and an existing destination.

## 0.55 · When the Wire Sang

20 December. Linux x86_64, SDL2 offscreen, NVIDIA RTX 2050, `CPU_LIST=0,2 SYNC_GPU=1 WIDTHS=480`. This is unpaced desktop work with a GPU synchronization point. All times are milliseconds. QEMU was exercising a separate ARM process during these runs.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [line](../benchmarks/desktop/0.55-line-480.csv.gz) play | 5,925 | 0.185 | 0.256 | 0.369 | 2.252 | 134.56 | 155,156 | 0.097 |
| line menu | 418 | 0.125 | 0.176 | 0.471 | 1.997 |  | | |
| line transition | 42 | 0.202 | 0.528 | 0.570 | 0.570 |  | | |
| [odyssey](../benchmarks/desktop/0.55-odyssey-480.csv.gz) play | 45,059 | 0.272 | 0.453 | 0.548 | 2.448 | 107.13 | 163,072 | 0.187 |
| odyssey menu | 4,979 | 0.206 | 0.335 | 0.413 | 2.490 |  | | |
| odyssey transition | 689 | 0.299 | 0.538 | 0.626 | 0.674 |  | | |


* `line` recorded 138 detailed cell preparations and 102 evictions. Maxima were 36 resident, 11 pending, one built per frame, 0.1172 ms CPU preparation and 0.4709 ms upload. Peak submission was 42,163 triangles. The largest draw count was 55. The 6,386 frames include a reversal, an airborne restart, the full crossing, the letter, a return and a final westbound trip.
* `./build.sh test` produced 633 PASS lines, including Linux ASan and UBSan, storage failures, UI, audio and content checks. All six station orders, all 27 pane settings, both brake solutions, both directions, 2,001 clearance samples and the conversations with Pip, Talla and Vico were checked. The two original format 29 fixtures from 0b82507 (door in Odyssey, duck in Social) round-tripped every payload byte. Invalid combinations fail validation. Newer fields protect both banks.
* `./build.sh check-visibility` compared 98 existing views to full geometry. The 45 SDL2 replays used 261,756 frames and verified each final bank. Odyssey reached 23 completed stories, 1,327 XP and 191 coins after the Leafwing launch and landing. The west brake can be solved second. An attempted return to the departure station earns no letter.
* Reviewed 640×480 captures, adjusted the pipe camera so all seven mouths clear the text, moved lamps off the path of the rollers, and checked all three painted and all four unlit mouths. Corrected the initial visual test which had sampled the next dark pipe instead of the lit one. The continuous four-minute recording contains the menu, actual commands, extra reading time on the paused pages and the game's mixer.
* QEMU ARM produced 248 PASS lines. ARMv7 hard-float ELF inspection, 19 packed asset checks and all package checksums passed. The full archive SHA256 is `e86087c8b6b363eb21d2c2d488cdcec0583ceb1359dba04099cd886c45dabf09`. A 1,684,977-byte update from 0.53.1 reproduced the package, kept 42 unchanged replays and rejected a mismatched base. The original Tekko is with its player on 0.53.1. No 0.55 device performance or installation is claimed.

## 0.56 · The Salt Reach

Native Linux x86_64, offscreen SDL2 on RTX 2050 with GPU synchronization, affinity 0 and 2, uncapped, no physical panel wait. All times are milliseconds. Run one graphics job at a time. When the visibility renderer shared the GPU, Saltwake play p95 rose to 1.308 ms. The data below are from the isolated rerun.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [saltwake](../benchmarks/desktop/0.56-saltwake-480.csv.gz) play | 8,698 | 0.194 | 0.357 | 0.692 | 2.480 | 111.93 | 155,468 | 0.109 |
| saltwake menu | 959 | 0.171 | 0.197 | 0.414 | 2.102 |  | | |
| saltwake transition | 37 | 0.231 | 0.699 | 2.380 | 2.380 |  | | |
| [line](../benchmarks/desktop/0.56-line-480.csv.gz) play | 5,925 | 0.195 | 0.269 | 0.374 | 2.181 | 110.27 | 155,624 | 0.095 |
| line menu | 418 | 0.141 | 0.186 | 0.475 | 2.008 |  | | |
| line transition | 42 | 0.216 | 0.513 | 0.573 | 0.573 |  | | |

* `saltwake` covers 9,695 frames from a fresh departure. At most 36 close patches and 24 distant rows were resident. There were 191 close preparations, 155 evictions, 11 row uploads and 8 row evictions. Peak requested work left at the end of a frame was 11 detail cells and 8 rows. Maximum per frame across both queues was one upload, including the swaps between the coast and title. The largest row transferred 66,288 bytes. Maximum row CPU and upload times were 0.0525 and 0.0369 ms. Maximum detail CPU and upload times were 0.1442 and 2.1979 ms. Terrain geometry peaked at 5,385 KiB, survey paint at 4,138 KiB, submissions at 42,163 triangles and 55 calls.
* `./build.sh test` returned 641 PASS records across desktop simulation, ASan, UBSan, content, input, audio, migration, interrupted writes and GLES checks. The 384 pages pass every edge mask. The largest near page contained 6,254 triangles and the largest distant row 2,068. All 1,482 directed pairs of landmarks pass with riding clearance. Largest search used 8,195 of 12,288 nodes. The 5,210.2 m of lanes were checked at intervals of 20 cm or less.
* 46 desktop SDL2 controller replays, 271,456 frames. The final banks reloaded correctly. Compared 112 views against the full geometry reference, including 14 from Saltwake. A real 0.55 test executable protected both 0.56 banks from `saltwake`, and separately a checksum-valid test record with empty discovery bits on the new sheet. SHA256 of each bank stayed unchanged.
* Reviewed the pass, causeway, eastern streets, loft, Daymark, headland and all three chart positions at 640×480. Split the tower's overlapping bands, moved grates forward, added distant window shapes and used the solid house walls for occlusion. The southern basin could use more vegetation along the water, and the chart needs a clearer means of finding one's own routes.
* ARMv7 hard-float build and 20 embedded asset checks passed. QEMU produced 250 PASS records. All package checksums passed. Standalone archive SHA256 `de350cc0356cf340b6edfa8ac319631d1a01f00114eb05fa275ccdece91c0356`. No physical measurements or device installation for 0.56 during the playtest.

## 0.57 · The Way Home

Linux x86_64, RTX 2050, SDL2 offscreen with GPU synchronization, CPUs 0 and 2, no frame cap. These measure work without a panel wait. Times are milliseconds. Reproduce with `CPU_LIST=0,2 ROUTE=flags SYNC_GPU=1 WIDTHS=480 ./build.sh benchmark`.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [flags](../benchmarks/desktop/0.57-flags-480.csv.gz) play | 6,390 | 0.207 | 0.330 | 0.439 | 2.287 | 162.59 | 161,112 | 0.137 |
| flags menu | 646 | 0.350 | 0.494 | 0.685 | 1.497 |  | | |
| flags transition | 32 | 0.386 | 0.913 | 0.946 | 0.946 |  | | |
| [saltwake](../benchmarks/desktop/0.57-saltwake-480.csv.gz) play | 8,698 | 0.193 | 0.352 | 0.700 | 2.420 | 115.76 | 161,804 | 0.106 |
| saltwake menu | 959 | 0.171 | 0.205 | 0.511 | 2.193 |  | | |
| saltwake transition | 37 | 0.225 | 0.714 | 0.718 | 0.718 |  | | |


* Tested all 47 SDL controller traces for 278,525 frames, including fresh reads of the final banks. Compared 118 frames with the full-geometry renderer, six on the new walk. `./build.sh test` printed 661 PASS records including the Linux simulation, sanitizers, failure injection, migrations, gamepad, audio, graphics and data checks.
* On `flags` a new traveler chose a spot beside the loft, saved, resumed, followed the HUD around the sealed gate to Saltwake, canceled an erasure, made and moved a second flag, then returned to the bell and recovered Orrin's objective. Inspected the screenshots and frames from a 7,069-frame, 235.63 s recording. `flagarch` took a detour through Windmere. A simulated held stick was required to return to center before changing the selected flag. The button sequence and dead zones still need a human controller pass.
* We found 13 missing results in an initial 4,096 plans on the one-way search. Reversing the search after failure resolved the sample. `make check-map` sampled 2,048 reachable nodes, including trips to the bell, in 65,536 directed journeys. All planned segments passed a 0.49 m mounted clearance check. The largest plan had 109 of 128 possible bends. A search reached the 12,288-node limit. This checks the geography. It does not simulate every rider, wandering resident, edge case or possible coordinate.
* The return trip hit 36 resident details and 24 scenery rows, with 212 detail builds, 176 evictions, 19 row uploads and 16 row evictions. At most one page or row uploaded per frame. Maxima were 11 details and 8 rows pending, 5,512 KiB of terrain geometry, 43,754 triangles and 56 draw calls.
* A 0.56 west-pass fixture at 27 XP retained its original payload after migration. After a restart all four slots filled and the test rejected overlapping placements and exercised cancel and replace. The actual 9530fa5 reader protected both new flag banks and SHA256 checks confirmed that neither changed.
* QEMU returned 258 PASS records. The hard-float ARM executable and 20 embedded assets passed inspection. The package checksum is `f37d2c3a5f4ac1265b082825263862c713150bac3f7faa8703a169539298f76d`. Reconstructed and verified the update from 0.53.1 with 41 shared controller traces.

## Physical 0.57

20 December, original GA36-MB A23. Checked the idle supervisor, space, card files, live launcher and staged manifest. Ran `flags` from staging, then kept the old 0.53.1 application and a verified snapshot of its data. Ran `saltwake` and `line` from installed 6ef62a4. Disposable card profiles, two ticks per frame, SDL/KMSDRM, internal 480×360 and native HUD. Times in ms.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [flags](../benchmarks/tekko/0.57-flags-480.csv.gz) play | 6,390 | 18.154 | 36.161 | 36.327 | 41.908 | 3049.25 | 41,248 | 13.679 |
| flags menu | 646 | 35.228 | 36.350 | 37.244 | 38.472 |  | | |
| flags transition | 32 | 20.884 | 48.788 | 50.198 | 50.198 |  | | |
| [saltwake](../benchmarks/tekko/0.57-saltwake-480.csv.gz) play | 8,698 | 18.139 | 18.912 | 21.996 | 37.058 | 3018.39 | 41,064 | 22.180 |
| saltwake menu | 959 | 18.143 | 36.114 | 36.301 | 37.695 |  | | |
| saltwake transition | 37 | 18.214 | 34.112 | 36.200 | 36.200 |  | | |
| [line](../benchmarks/tekko/0.57-line-480.csv.gz) play | 5,925 | 18.142 | 19.086 | 36.350 | 38.457 | 3067.48 | 40,912 | 13.215 |
| line menu | 418 | 18.151 | 36.212 | 36.391 | 37.600 |  | | |
| line transition | 42 | 18.327 | 36.340 | 37.113 | 37.113 |  | | |

All three routes verified progression after reload. The second and third surveys first appeared on frames 54 and 572 of Saltwake and Line. Field warmup touched all three sheets before first swap. Median play is close to one refresh. The waypoint walk still spends time at half refresh, especially on menus. The slowest transition took 50.20 ms. Peak RSS was 40.3 MiB. Saltwake built 191 close pages and evicted 155, keeping at most 36. Worst measured page preparation and upload there took 2.46 and 1.93 ms.

Verified the live game and unchanged menu again after the three clean returns. Copied each trace back by checksum, removed the temporary transfer and trace files, synced the card, confirmed the launcher and closed the connection. This run does not establish manual control feel, battery life or behavior on other units.

## 0.58 · A Light to Follow

Linux x86_64, RTX 2050, SDL offscreen at 480×360, GPU sync, CPUs 0 and 2. No frame cap or physical display wait. Measured in ms, with the separate ARM simulation also running. Reproduce with `CPU_LIST=0,2 ROUTE=tern SYNC_GPU=1 WIDTHS=480 ./build.sh benchmark`. Replace tern with flags for the second route.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [tern](../benchmarks/desktop/0.58-tern-480.csv.gz) play | 4,946 | 0.208 | 0.317 | 0.501 | 2.321 | 141.62 | 161,292 | 0.120 |
| tern menu | 418 | 0.203 | 0.293 | 0.576 | 0.968 |  | | |
| tern transition | 57 | 0.259 | 0.542 | 0.653 | 0.653 |  | | |
| [flags](../benchmarks/desktop/0.58-flags-480.csv.gz) play | 6,390 | 0.211 | 0.328 | 0.436 | 2.290 | 116.73 | 162,280 | 0.161 |
| flags menu | 646 | 0.346 | 0.387 | 0.576 | 1.058 |  | | |
| flags transition | 32 | 0.371 | 0.738 | 0.809 | 0.809 |  | | |

* The full Linux run printed 694 PASS records across gameplay, ASan and UBSan, storage failures, content, virtual pad, audio and images. The lamp journey appeared in both the fresh `tern` run (28 XP, no coins) and Odyssey (24 stories, 1,355 XP, 191 coins). Verified all three interrupted calls, 96 arrival times for tea and 24 departures each for the roost, all three posts and both moving residents. Walked 50,989 scheduled steps covering 1,336.1 m. Checked 262,144 possible sets of Quilt voices.
* Verified 48 SDL controller replays covering 287,847 frames. Compared 130 captures against full scenery, including 12 on the lamp road. The first comparison found a changing spot on Bess's apron. Replaced an unavailable player dye and added checks of initialized palette entries to the desktop model path. Reviewed frames from a 7,852-frame Linux controller recording with audio, reading pauses and Continue. A separate continuation of Odyssey used the bell shortcut to walk back to the loom after tea. Installed a rack for the cups and checked the three loom views again.
* The walk to tea used at most 36 close pages and 24 distant rows. It built 130 pages and 11 rows, evicted 94 and 8 respectively and never submitted more than one new page or row in a frame. Peak submission was 42,163 triangles and 55 calls. The highest individual page upload took 0.375 ms. These are desktop figures.
* Migrated two 0.57 records created with 6ef62a4, including a flag at (45, −592) and an Odyssey with 23 stories. Verified older bank protection in the archived 0.57 executable against a new lamp save. The handheld still runs [0.57](#physical-057).
* ARMv7 hard-float QEMU gameplay, storage migration and audio returned 272 PASS records. The package build verified all 20 embedded assets (19,881,040 bytes). The highest GLIBC requirement is 2.34. Verified the manifest and a 2,155,714-byte reconstruction from 0.57 with 45 unchanged controller traces. Standalone SHA256 `f7342986fd3e22bb40259915fb4ade345ebf28d7596211c29e74424172ef1f9f`. Linux graphics and all 48 replays also passed after the last cup rack change.

## 0.59 · A Room of Your Own

Linux x86_64, RTX 2050, SDL offscreen, GPU sync, CPUs 0 and 2. No frame cap or display wait. Times in ms. The ARM simulation was running separately. Use `CPU_LIST=0,2 ROUTE=decorator SYNC_GPU=1 WIDTHS=480 ./build.sh benchmark` and repeat with `tern`.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [decorator](../benchmarks/desktop/0.59-decorator-480.csv.gz) play | 5,817 | 0.288 | 0.503 | 0.589 | 2.389 | 139.49 | 162,008 | 0.118 |
| decorator menu | 1,343 | 0.205 | 0.351 | 0.460 | 0.522 |  | | |
| decorator transition | 206 | 0.281 | 0.519 | 0.693 | 2.269 |  | | |
| [tern](../benchmarks/desktop/0.59-tern-480.csv.gz) play | 4,946 | 0.208 | 0.322 | 0.493 | 2.361 | 118.20 | 161,716 | 0.106 |
| tern menu | 418 | 0.203 | 0.293 | 0.515 | 1.026 |  | | |
| tern transition | 57 | 0.257 | 0.561 | 0.600 | 0.600 |  | | |


* The Linux test run printed 719 PASS records. Verified gameplay, ASan and UBSan, interrupted and failed writes, rejected layouts, combined bag and pantry payment, 50 repeated changes, a late gift, 14 individual pieces and the four possible reading seats. The seat tests include reach to the exit, bed, pantry and loom. The 0.58 home from fba63ee retained all 24 stories and gifts before and after the first move. The archived 0.58 simulation refused newer records and left the disposable banks unchanged.
* Verified 49 SDL replays with 299,056 frames. `decorator` takes 7,367 frames from creation through both companions, the chair, Pip's drawing and Orrin's ending. `odyssey` takes 58,468 frames, including a walk home from Saltwake. After all 24 stories, 45 coins spent on materials, four recipes, five tales and 11 displayed pieces, the traveler had 146 coins and 1,355 XP. The first preview recording included 11,837 video frames with audio and reading pauses. Reviewed representative frames from the trip.
* The first graphics check exceeded the 15,000 KiB scenery budget. Reusing whole vertices cut static room geometry from 4,664,112 to 3,554,886 bytes including indices. Compared every corner in 14 indoor meshes, including the Kite Sea, and the 65,535-entry limit. All 117 sampled offscreen views were pixel-identical to the original unindexed build. Verified 130 frames against full scenery. Checked 512 moving wing folds and 1,080 companion poses with closed seams and contact at the cushions.
* On `decorator` the peak resident static geometry estimate was 13,943 KiB. The 781 cottage frames peaked at 39,570 triangles and 34 draws. The whole trip peaked at 48,198 triangles and 57 calls. The streaming system built 26 close pages and one distant row, at most one of either per frame. Peak single page upload time was 0.348 ms. Desktop process memory includes the graphics stack.

* QEMU ARMv7 hard-float simulation and audio printed 280 PASS records. Verified 20 embedded assets (19,881,040 bytes) and a maximum GLIBC requirement of 2.34. A first packaging run conflicted with another trace generation. Rebuilt separately and compared the packaged executable and new command trace byte for byte with the build before creating the transfer. The final standalone SHA256 is `788ea15ea6835df536d048f22ab32c84dd584eda537aad25bab7a5cbaf37a16a`. Verified reconstruction from 0.57 with 45 reused command traces and a 2,304,076-byte update.

## Physical 0.59

20 December. Original GA36-MB A23, build 100452e. Confirmed an idle launcher, free space, memory, identity and checksums first. Ran the complete cottage trip from a separate verified stage. Kept the old 0.57 application and a checked copy of the save directory. Ran the lamp road and map checks from the installed game. Each run used its own disposable card profile, two ticks per frame, KMSDRM and the 640×480 HUD. Times in ms. First frame is measured from launch and can include warm caches.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [decorator](../benchmarks/tekko/0.59-decorator-480.csv.gz) play | 5,817 | 18.206 | 36.275 | 37.076 | 54.545 | 3037.58 | 41,536 | 31.554 |
| decorator menu | 1,343 | 18.165 | 36.272 | 37.038 | 37.279 |  | | |
| decorator transition | 206 | 18.247 | 36.248 | 37.294 | 50.823 |  | | |
| [tern](../benchmarks/tekko/0.59-tern-480.csv.gz) play | 4,946 | 18.141 | 18.445 | 36.105 | 40.245 | 3047.55 | 41,684 | 35.743 |
| tern menu | 418 | 18.158 | 36.199 | 36.318 | 37.298 |  | | |
| tern transition | 57 | 18.199 | 36.166 | 50.594 | 50.594 |  | | |
| [flags](../benchmarks/tekko/0.59-flags-480.csv.gz) play | 6,390 | 18.156 | 36.151 | 36.322 | 46.933 | 1588.09 | 42,012 | 29.194 |
| flags menu | 646 | 35.215 | 36.391 | 37.275 | 52.697 |  | | |
| flags transition | 32 | 22.727 | 36.230 | 39.364 | 39.364 |  | | |


The three replays verified progress and rewards after reload. All three reported survey mask 7. The cottage trip covered seven areas, including 781 cottage frames. Its slowest play frame was outdoors at frame 5,394 with 47,958 triangles, 36 calls and 33.838 ms in swap. No save ran on that frame. The lamp walk built 130 near pages and evicted 94. The flag walk built 212 and evicted 176. Both stayed within 36 slots. Maximum flag page preparation and upload took 2.206 and 1.813 ms.

The same 6,390-frame flag walk on [0.57](#physical-057) had a play p95 of 36.161 ms. The busiest views and the map still spend time at half refresh. The 0.59 trip peaked at 42,012 KiB. These tests use recorded controls. Manual button feel, battery life and other units need separate checks.

Verified every returned CSV by checksum, the installed game and the unchanged launcher. Removed temporary transfers and measurements, synced the card, checked the launcher was back and closed the host session. For the recording fix, ran two competing trace generators with the archived 0.59 runner and compared all 49 packaged recordings byte for byte.

## 0.60 A House with Legs

20 December. Offscreen Linux on the RTX 2050, CPUs 0 and 2, GPU synchronization enabled, isolated temporary saves. Durations in milliseconds. The ARM simulation ran separately under QEMU on this host. These host figures do not predict handheld frame times.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [kettle](../benchmarks/desktop/0.60-kettle-480.csv.gz) play | 10,581 | 0.221 | 0.372 | 0.503 | 2.530 | 310.69 | 161,652 | 0.114 |
| kettle menu | 602 | 0.210 | 0.234 | 0.282 | 0.518 |  | | |
| kettle transition | 66 | 0.251 | 0.751 | 1.293 | 1.293 |  | | |
| [odyssey](../benchmarks/desktop/0.60-odyssey-480.csv.gz) play | 55,386 | 0.281 | 0.468 | 0.560 | 2.669 | 114.60 | 166,784 | 0.206 |
| odyssey menu | 6,669 | 0.210 | 0.341 | 0.432 | 2.297 |  | | |
| odyssey transition | 888 | 0.309 | 0.563 | 0.643 | 1.125 |  | | |


* The full test run printed 736 PASS records, including native and sanitized gameplay, failure injection, eight sketches, 67 topics, the 18 valid trade states and all 64 pot shapes. A 0.59 traveler saved beneath the new kiln moved 2.83 m to safety and could still follow the original flag. Tested the old 0.59 executable on copies of a 160-byte coastal profile and the 848-byte Odyssey profile. It refused to write either. All four bank checksums matched afterward.
* The 50 SDL controller routes verified 314,790 frames. `kettle` takes 11,250 frames, from a new slot through the drawing, kiln, three exchanges and Ivi's picture. It ends with 56 XP before meeting Orrin. Reviewed frames from the 7 min 22 s `ROUTE=kettle ./build.sh capture` recording with reading pauses. The 62,944-frame Odyssey took the tracks first after tea, earned the Plum lamp, visited Kit and Bess, checked all 25 stories and read all five tales. It ended with 1,399 XP and 146 coins.
* A fixed camera clearance hid the golden bird at Willowwood School. The corrected arm uses ground lift at the lens and checks intervening ridges. Kept the school roof assertion and added a steep-bank check beside the wreck. All 140 selected views in 11 routes matched full scenery. On the kettle route the peak was 43,653 triangles and 51 calls. Prepared 248 near pages and 19 rows, evicting 212 and 16 respectively. At most one preparation per frame.
* The hard-float ARMv7 package matched 20 embedded assets (19,904,914 bytes) and required at most GLIBC 2.34. Verified reconstruction from 0.59, 46 unchanged traces, rejection of an incorrect base and protection against overwrites. Game SHA-256 `edcaef41acf2fbd28eabef381cfae1e0bec26bd22d0b3b086cefc3030c6647c5`.
* The QEMU run printed 79 PASS records through the end of the playable ARM routes before that command was terminated during the long unit run. Repeated the remaining groups independently. The two Waterworks outcomes, flag detour and migrations printed 135 further PASS records. The unit run completed in 6 min 17 s and printed 72. That covers the same suite in parts, with 286 records in total.

## Physical 0.60

20 December. Original GA36-MB A23, c9d6cef. Identified the idle unit and checked storage, memory, supervisor and game hashes. Verified the delta against the full ARM package. Ran `kettle` from a separate stage. It earned 56 XP, left bell progress clear and verified the family, lamp and rewards after reload. Kept 0.59 and a verified copy of its data under `.pre-060`. Ran the other three routes from the installed game for a baseline before the character work. All four passed their reload checks. The menu hashes still matched when the launcher returned. Each run used its own disposable card profile, KMSDRM, two simulation ticks per frame and native 640×480 UI. Timings in ms. Startup includes warm caches.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [kettle](../benchmarks/tekko/0.60-kettle-480.csv.gz) play | 10,581 | 18.152 | 36.117 | 36.286 | 37.268 | 3080.69 | 41,368 | 15.769 |
| kettle menu | 602 | 18.143 | 19.014 | 36.270 | 37.148 |  | | |
| kettle transition | 66 | 18.197 | 36.158 | 56.747 | 56.747 |  | | |
| [village](../benchmarks/tekko/0.60-village-480.csv.gz) play | 1,426 | 18.323 | 36.345 | 37.109 | 42.867 | 3011.69 | 41,500 | 41.291 |
| village menu | 265 | 18.148 | 36.240 | 36.369 | 37.277 |  | | |
| village transition | 60 | 19.280 | 36.312 | 49.241 | 49.241 |  | | |
| [spar](../benchmarks/tekko/0.60-spar-480.csv.gz) play | 1,104 | 18.152 | 36.183 | 36.439 | 42.782 | 3223.03 | 41,604 | 18.535 |
| spar menu | 978 | 18.135 | 18.264 | 19.257 | 37.128 |  | | |
| spar transition | 27 | 18.240 | 39.356 | 47.131 | 47.131 |  | | |
| [ride](../benchmarks/tekko/0.60-ride-480.csv.gz) play | 2,374 | 18.288 | 36.284 | 37.086 | 48.928 | 1599.90 | 41,744 | 17.151 |
| ride menu | 47 | 18.174 | 36.212 | 36.342 | 36.342 |  | | |
| ride transition | 27 | 19.738 | 36.236 | 37.962 | 37.962 |  | | |

The shore run spent 10,581 frames in play. Its worst gameplay interval was 37.268 ms. The 56.747 ms outlier was a transition. Riding reached 57,133 submitted triangles, 51 calls and 41,744 KiB RSS at their respective peaks. Use the original CSV frames for matched comparisons. A p95 near 36 ms reflects occasional two-refresh intervals, not a locked 55 FPS. These are command replays. Physical button feel still needs human play.

## 0.61 · A coat of your own

* `./build.sh test` produced 748 PASS lines, including 285 apiece from the native and sanitized gameplay suites. The disposable banks cover formats 1–29, unknown tags, interrupted writes and availability of a sign before and after meeting its companion. The original v1 fixture already hatched Cinder. It keeps a valid hatchling sign on rewrite. The same sign with the pre-hatch state is refused. Both final 25-story banks measured 856 bytes.
* Played all 50 desktop controller traces through a fresh save and reload, 314,954 frames. 140 frames on eleven routes matched full geometry. Odyssey tried both entrances to the wardrobe and canceled a change of outfit. It kept Old Bell through a restart with 146 coins, 1,399 XP, five stories read and twelve pieces displayed. Simulated input including virtual pad checks.
* Captured 331 matched frames across 28 groups with `tools/castbook.py`. Compared the village film with the archived 0.60 executable on the left, 1,752 paired frames in 58.4 seconds with audio. The first pass lost part of the bright rim on Pip's right lens. The finished design has a strap, hinges and turned brass rims. The pantry could take priority from the best first-person view of the mirror. The route now tests choosing either from the same spot.
* The support test sampled 52,035 straight steps of simulation across eight walking residents. The largest planted shift in one tick was 0.00081 m. This excludes starts and turns. The 21,384 gestures peaked at 2,209 triangles per speaker. Measured peaks for the creator, field and first person were 4,429, 2,382 and 2,056. These numbers count only the sampled poses.

| At the mirror | Len's crook |
|---|---|
| ![Braids, eyes, scarf and fastenings before and after](shots/braids-pair.png) | ![Len in the lane, 0.60 left and 0.61 right](shots/len-pair.png) |

Desktop timing on Linux, RTX 2050, sync after draw, CPUs 0 and 2. QEMU was also running. Times in ms. Wall time on the console is recorded separately.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [village](../benchmarks/desktop/0.61-village-480.csv.gz) play | 1,426 | 0.304 | 0.421 | 0.482 | 2.192 | 458.50 | 161,564 | 0.112 |
| village menu | 265 | 0.166 | 0.304 | 0.349 | 0.405 |  | | |
| village transition | 60 | 0.322 | 0.431 | 0.834 | 0.834 |  | | |
| [spar](../benchmarks/desktop/0.61-spar-480.csv.gz) play | 1,104 | 0.203 | 0.454 | 0.491 | 2.363 | 114.38 | 161,568 | 0.098 |
| spar menu | 978 | 0.181 | 0.230 | 0.259 | 0.655 |  | | |
| spar transition | 27 | 0.256 | 0.517 | 0.629 | 0.629 |  | | |
| [ride](../benchmarks/desktop/0.61-ride-480.csv.gz) play | 2,374 | 0.282 | 0.451 | 0.509 | 2.326 | 111.60 | 161,392 | 0.094 |
| ride menu | 47 | 0.196 | 0.466 | 0.488 | 0.488 |  | | |
| ride transition | 27 | 0.313 | 0.643 | 0.959 | 0.959 |  | | |

The complete 0.61 hard-float ARM simulation, migration and sound run under QEMU returned 289 PASS records.

## Physical 0.61

20 December · Original GA36-MB A23. Matched the launcher and live 0.60 build first. The assembled 0.61 executable has SHA-256 `7b491a5d00497fd1e98d2f927b546dd045231ec7370f4b645ec3c552629606c1`. Verified the village journey in staging, copied and compared the save snapshot, preserved the prior app and ran Spar from the installed folder. Both reloaded their disposable card profiles. Verified the new manifest and launcher after play, removed staging files, synced and closed serial. No player bank was exercised. The wardrobe and complete story run were tested on desktop.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [village](../benchmarks/tekko/0.61-village-480.csv.gz) play | 1,426 | 18.294 | 36.339 | 37.119 | 40.944 | 3009.29 | 41,732 | 40.226 |
| village menu | 265 | 18.153 | 36.217 | 36.335 | 37.096 |  | | |
| village transition | 60 | 18.313 | 36.421 | 49.126 | 49.126 |  | | |
| [spar](../benchmarks/tekko/0.61-spar-480.csv.gz) play | 1,104 | 18.157 | 36.185 | 36.317 | 46.838 | 3018.33 | 41,344 | 13.101 |
| spar menu | 978 | 18.138 | 18.343 | 20.325 | 36.293 |  | | |
| spar transition | 27 | 18.235 | 37.079 | 45.507 | 45.507 |  | | |

Average gameplay rates in the village and sparring ring were 39.66 and 49.67 fps, against 39.70 and 49.59 on 0.60. Peak gameplay submissions were 44,007 and 42,797 triangles, up 145 and 81 with the same peak of 60 and 51 calls. The timing difference is small enough to treat these as comparable single runs.

## 0.61.1 · What did the bird carry?

* `./build.sh test` printed 748 PASS records. Lark reads the slate first. Odyssey rubs the brass before entering the classroom and checks the recap even when the paper boats are already home. Wedding walks to the locked tower first. Kettle tries all 64 pot shapes. No new persistent fields.
* Played all 50 desktop controller traces with disposable data and reload checks, 316,168 frames in total. Eleven scenes matched full geometry across 140 sampled frames. Checked recognizable shapes, colors and the clue text together at 640×480, including the 320×240 internal mode. The two teeth and the hole in the ring of the key survive at that size.
* Recorded the 0.61 and 0.61.1 [school trip](shots/drawing-pair.png) side by side with `CROWN_BEFORE=build/archive/crown061 ROUTE=lark bash tools/record.sh` using a local copy of the previous binary. 7,469 paired video frames at 30 Hz, 4 min 9 s with audio. Both inputs ended with the school award and a usable cupboard. The local video stays out of source control.
* ARMv7 hard-float package verified 20 assets (20,195,218 bytes), maximum GLIBC requirement 2.34. A test update reconstructed the package from 0.61 and reused 48 unchanged traces. Tested base mismatch and existing destination protection. The complete QEMU run (gameplay, migration and audio) printed 289 PASS records. No handheld run of this revision.

## 0.62 · Four feet off the ground

* `./build.sh test` printed 753 PASS records including gameplay, migration, ASan/UBSan, storage faults and poses. The stone hound lands once in nine cases across three difficulties. A guard or dodge avoids damage. An unguarded traveler finishes with 94, 87 or 81 HP. A parry extends recovery without a second leap.
* 35,400 supported poses across seven speeds, twelve headings and two sizes. Maximum support drift 0.000010 m, grade error 0.000003 m, joint gap 0.000008 m. Eight mounted FIELD runs measured 2,108 supports including 727 consecutive moving contacts, 214 replants, 290 airborne and 226 settled ticks. The largest error from a held position was 0.000004 m. A released hoof can still dip 0.0255 m into the slope.
* All 50 disposable graphical replays passed with 316,168 frames and reload checks. Eleven scenes matched full geometry over 140 sampled frames. Reviewed the [gallop](shots/gallop14-pair.png), [fawn](shots/fawnbook-pair.png) and [pounce](shots/ford106-pair.png) against 0.61.1. The local 1 min 22 s side-by-side recording uses 2,449 frames at 30 Hz with audio, `CROWN_BEFORE=build/archive/crown0611 ROUTE=ride bash tools/record.sh`.
* The ARMv7 hard-float build matches all 20 packed assets (20,195,218 bytes), highest GLIBC requirement 2.34. Reconstructed the new package locally from the 0.61 base, with 48 reused traces. Wrong base and destination collision checks passed. ARM simulation, audio and migration under QEMU printed 290 PASS records. No physical 0.62 results yet.

Desktop, 480×360, RTX 2050, GPU sync enabled, CPUs 0 and 2. Times in ms. The ARM simulation was also running during this sample. Use these traces to check submissions and find expensive views ahead of handheld runs.

| Route | Play frames | Median | p95 | p99 | Worst | Transition median / p95 / p99 / worst | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---|---:|---:|
| [ride](../benchmarks/desktop/0.62-ride-480.csv.gz) | 2,374 | 0.284 | 0.472 | 0.583 | 2.374 | 0.336 / 0.767 / 1.084 / 1.084 | 162,032 | 0.111 |
| [parade](../benchmarks/desktop/0.62-parade-480.csv.gz) | 1,865 | 0.200 | 0.438 | 0.491 | 2.337 | 0.207 / 0.511 / 0.636 / 0.636 | 161,940 | 0.110 |
| [pasture](../benchmarks/desktop/0.62-pasture-480.csv.gz) | 4,845 | 0.283 | 0.448 | 0.508 | 2.192 | 0.391 / 0.588 / 0.811 / 0.811 | 161,976 | 0.108 |

Against the same 0.61.1 inputs, average actor geometry increased by 41, 24 and 22 triangles per gameplay frame respectively. Peak whole-scene submissions went from 57,151 to 57,151, 42,797 to 42,797 and 43,758 to 43,806 triangles. Peak calls stayed at 51, 50 and 62.

## 0.63 · The shell that sings

* `./build.sh test` printed 757 PASS records including sanitizer, migrations, storage faults, graphics, sound and input. The nest checks cover the guard, a rest that survives a restart, a nickname, either length of song, the chart before Una, XP and the frozen clock. The choices produce different text and different company.
* The wing rig passed 26,880 hinge checks with a maximum gap of 0.0000057 m. Hover and swift flight spanned 15.01 and 12.23 m with strokes of 7.54 and 2.13 m. The flight pose set peaked at 4,680 rider and dragon triangles. 1,952 companion poses covered walking, banking, landing, refolding and takeoff. The settled bellwing's feet cleared the floor by 0.00387 m.
* The post on the [old entrance](shots/blockedView-pair.png) could fill the camera after turning on the spot. The new arch has a maximum measured radius of 3.995 m. Reviewed the [archive](shots/keepersLog-pair.png), [Reed](shots/reedTag-pair.png) and lake under paired inputs. The local `kite-compare.mp4` pairs the two builds for 5,412 frames at 30 Hz with sound. All 50 replays passed, totaling 316,168 frames with restart verification. Eleven routes matched full geometry at 140 samples.
* The ARM build matched 20 packed assets (20,195,218 bytes) and requires up to GLIBC 2.34. Verified a local reconstruction from 0.61 including 48 reused command traces, bad base and overwrite checks. The ARM simulation, audio and migrations produced 291 PASS records in QEMU.

Desktop RTX 2050 at 480×360, CPUs 0 and 2 with GPU sync. The release checks were running alongside these samples. Times in ms.

| Route | Play frames | Median | p95 | p99 | Worst | Transition median / p95 / p99 / worst | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---|---:|---:|
| [kite](../benchmarks/desktop/0.63-kite-480.csv.gz) | 4,360 | 0.233 | 1.339 | 1.408 | 2.170 | 0.248 / 1.293 / 1.329 / 1.329 | 162,064 | 0.115 |
| [score](../benchmarks/desktop/0.63-score-480.csv.gz) | 1,476 | 0.468 | 1.279 | 1.462 | 2.184 | 0.495 / 1.245 / 1.338 / 1.338 | 162,224 | 0.149 |
| [adventure](../benchmarks/desktop/0.63-adventure-480.csv.gz) | 2,384 | 0.315 | 1.393 | 1.544 | 2.133 | 0.386 / 1.446 / 2.313 / 2.313 | 162,380 | 0.130 |

The kite route averaged 4,867 actor triangles per gameplay frame compared with 4,812 on 0.61.1. Both reached 57,151 total triangles and 39 calls. The record hunt reached 44,759 triangles and 57 calls, the tower adventure 46,661 and 45.

## Physical 0.63

20 December · Third GA36-MB A23. This unit had the three-game launcher and no Crown application or user data. The full 0.63 game (SHA-256 `ccdb560440ef22463a602fb824dcf3483a6d6bc6e1c31f5cdcb65d59c42c6925` for the executable) passed all 54 file checks. Ran the bell story in staging and the chimes adventure after promotion, each with the supervisor, 480×360, 640×480 HUD and a disposable card profile. Both verified their rewards after reload. The first reached 180 XP and 61 coins. The second reached 65 XP. Times in ms.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [story](../benchmarks/tekko/0.63-story-480.csv.gz) play | 2,384 | 18.170 | 36.236 | 36.991 | 69.094 | 3289.43 | 44,120 | 62.441 |
| story menu | 205 | 18.165 | 36.239 | 36.501 | 37.629 |  | | |
| story transition | 71 | 18.195 | 36.275 | 41.118 | 41.118 |  | | |
| [score](../benchmarks/tekko/0.63-score-480.csv.gz) play | 1,476 | 18.213 | 36.264 | 37.007 | 50.609 | 3061.15 | 42,232 | 14.953 |
| score menu | 347 | 18.259 | 36.292 | 36.999 | 37.132 |  | | |
| score transition | 41 | 18.324 | 36.238 | 40.081 | 40.081 |  | | |

Gameplay averaged 46.58 fps on story and 43.67 on score. Both traces include frames that missed half refresh. The slowest story frame (1625) included a 62.441 ms save. On score, frame 1015 had 17.404 ms of drawing and 32.330 ms in swap. The first landscape warmups took 218.64 / 197.87 / 106.02 ms for horizon, village and surveys on story, then 196.24 / 192.39 / 106.00 ms on score. Each run built 25 terrain cells. The slowest cell uploads were 2.153 and 1.948 ms. This is a different device and workload from the 0.61 comparisons.

The supervised menu self-check passed before and after activation, including selecting the new tile and resolving all four native Doom commands. Verified the running menu, fallback files, standalone manifest, Lumenwild manifest, Barrelwing executable and cartridge checksums. The ordinary save directory was still absent. Removed only our temporary files, synchronized and closed the port. These are scripted on-device checks. They do not exercise physical buttons, free play, Rowan's new legs or Rime's new flight poses.

## 0.63.1 · Muddy paws at the door

* The complete native and sanitizer run printed 763 PASS records. Coverage includes interrupted and failed writes, the supported migrations and the connected Odyssey. One extra test visits the empty egg with Cinder still on watch and waits for exactly one bell. Decorator opens the room directly after the long ending, previews storage of Reed’s basket, cancels, visits the west window and returns to the reading chair.
* Across twelve grades and headings the sunhart test recorded 35,400 planted samples. Worst drift was 0.010 mm, stifle separation 0.008 mm. The mounted FIELD test held 727 hoof ticks across 290 airborne ticks and 226 settling ticks with 0.004 mm worst anchor error. Reed and the meadow hare use the same tested pose. 10,968 planted paw ticks showed 0.004 mm worst drift on planar grades. These are rig measurements. Actual terrain can vary between the animal’s center and a foot.
* Compared 520 paired frames across ten groups from the same controller inputs. Reviewed selected 640×480 frames and samples from an 81.6 s side-by-side ride recording (2,449 frames with game sound, kept locally). The old overhead preview showed stripes through the rug diamonds. Rebuilt the cloth geometry and repeated the pose suite, cottage and inn captures and 50 SDL replays with 316,185 frames and reload checks.
* All 140 selected visibility frames matched full geometry. The ARM hard-float build passed ELF and package checks. QEMU printed 293 PASS records with disposable profiles. The updated carpet was included in the final ARM package. Physical performance and gamepad feel on 0.63.1 await a free console.
* See the [room plan](shots/roomMap.png), [Reed listening](shots/reedListening-pair.png) and [Rowan at a walk](shots/rowanHock-pair.png). In both pairs 0.63 is on the left.

Desktop offscreen at 480×360, UI at 640×480, GPU synchronization on, CPU affinity 0 and 2. Times in milliseconds. ARM emulation ran separately alongside these traces. These are development samples on the HP, with no handheld performance claim.

| Play route | Frames | Median | p95 | p99 | Worst | Transition median / worst | Peak save | Peak KiB |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [Ride](../benchmarks/desktop/0.63.1-ride-480.csv.gz) | 2,374 | 0.286 | 0.475 | 0.573 | 2.269 | 0.320 / 0.969 | 0.155 | 162,292 |
| [Lamp](../benchmarks/desktop/0.63.1-lamp-480.csv.gz) | 817 | 0.437 | 0.527 | 0.604 | 0.830 | 0.366 / 1.039 | 0.085 | 162,060 |
| [Decorator](../benchmarks/desktop/0.63.1-decorator-480.csv.gz) | 5,817 | 0.298 | 0.520 | 0.601 | 2.399 | 0.278 / 2.099 | 0.109 | 162,208 |

## Trace the road · 0.64

20 December 2026. With the same 2,048 sampled landings and 65,536 directed walks on the HP, every version passed the mounted line and endpoint checks. Each plan was timed with process CPU time around `previewTrail`. Peak search counts measure occupied nodes, whose meaning changes from individual metre steps to regional entrances. Times below are microseconds. They include neither drawing nor following the path.

| Planner | Added trail data, bytes | Peak nodes | Most bends | Mean walk, m | Median μs | p95 | p99 | Max |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 0.63.1 | 0 | 12,288 | 109 | 381.97 | 228 | 887 | 1,248 | 2,492 |
| 32 m, crossings every 14 m or less | 527,735 | 2,246 | 80 | 366.59 | 229 | 572 | 672 | 1,344 |
| 48 m, 18 m | 377,767 | 1,537 | 78 | 367.99 | 256 | 575 | 668 | 995 |
| **32 m, 18 m** | 404,429 | 1,839 | 85 | 367.03 | 219 | 556 | 668 | 1,134 |

The chosen bake connects all 246,319 reachable points to 3,175 entrances and 32,516 connections. Compared with the first row, 60,483 trips were shorter and 2,694 longer. Four grew by more than 10 m, with a maximum increase of 11.6 m. These are walkable suggestions. The planner does not promise a shortest path. [Run the survey](BUILD.md) with `MAP_REPORT` set to a new filename.

* 768 PASS records in the native and sanitizer run, including storage failure injection. A different route to Eda's visit exposed a snag at the blue cord boulder. Tested the fix against the original visit, both directions past the rock on foot and mounted, and a direct push into it.
* ARM hard-float ELF and the standalone package passed their checks. QEMU produced 295 PASS records with disposable profiles, including the connected Odyssey and the new rock regression.
* 50 offscreen SDL replays covered 315,695 frames with completion and reload checks. All 140 visibility frames matched full submission. Reviewed the [outbound route](shots/trailOut.png), [Bellcut](shots/trailCut.png), [coast](shots/trailEnd.png) and [return](shots/trailBack.png) in the flags replay.

Synchronized desktop offscreen runs at 480×360 with a 640×480 interface, CPU affinity 0 and 2. Milliseconds. Other builds were active. No physical Tekko measurements for this revision.

| Play route | Frames | Median | p95 | p99 | Worst | Transition median / worst | Peak save | Peak KiB |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [Flags](../benchmarks/desktop/0.64-flags-480.csv.gz) | 6,247 | 0.229 | 0.385 | 0.495 | 2.707 | 0.510 / 1.269 | 0.129 | 161,656 |
| [Visitors](../benchmarks/desktop/0.64-visitors-480.csv.gz) | 5,903 | 0.232 | 0.412 | 0.490 | 2.478 | 0.318 / 1.039 | 0.176 | 164,620 |

## The Laurel Stair · 0.65

20 December · HP Linux x86_64, NVIDIA RTX 2050. The four sheets occupy 448 pages with 14,280 matched boundary samples. The lane test walked 6,136.6 m at 20 cm intervals. Largest sampled rise 0.282 m. Habitat checks used 448 windows and 32,256 comparisons against the reference search. Peak 10 of 14 wildlife slots.

* `./build.sh test` produced 781 PASS lines, including old formats, storage faults, ASan and UBSan. Reject an eastern landing or flag without the new stamp, redundant empty records, unavailable answers and inconsistent household knowledge. The conversation test checked 73 questions and 146 answers for fit. Both orders of the cold cup story worked.
* `make check-map` reached the destination in 98,304 sampled directed walks, including 32,768 across the pass. Maximum 2,801 search entries and 91 bends. Longest sampled plan 1,102.016 m. The offline graph has 276,999 walkable points, 3,578 gateways and 35,270 verified connections with 438,680 direction bytes. Shared local tiles consume another 318,604 bytes.
* 51 SDL command replays, 335,761 frames. `watch` set a flag in the court before leaving Brindlewick. Reached it from the west, left through the small arch, read all eight discoveries, earned 24 XP and returned with no bell quest flags. Fen, Una, Vico and Bess answered six questions. Asked Bess again after reloading. The route returned to Orrin without starting his story.
* Reviewed native 640×480 captures with 320 and 480 internal widths. Adjusted the table framing, map labels and banner depth, matched the grooves, crown and door to the text. The graphics test counts the five cup rims and checks the interrupted sun at 320. Compared 169 frames in twelve routes, including 29 from the pass, against uncropped geometry with the same LOD. No pixel differences. Peak near mesh 6,254 of 8,000 triangles. Distant row peak 2,169.
* `ROUTE=watch ./build.sh capture` recorded 22,736 H.264 frames with AAC sound in 757.87 s of game time. Includes save checks and quiet reading time on the same input stream. Reviewed twelve samples from the windmill through the walk home after dark. The [pictures and directions](TRAVELERS_GUIDE.md#two-roads-to-the-last-watch) come from that route. The full movie stays local.

Unpaced SDL offscreen, 480×360, CPU list 0,2 and GPU completion included in draw. Recorded during a background video encode. Milliseconds, process memory in KiB. Peak save measures isolated desktop writes. These are development-host measurements.

| Route | Play frames | Median | p95 | p99 | Worst | Transition p95 / worst | Peak save | Peak RSS |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [Watch](../benchmarks/desktop/0.65-watch-480.csv.gz) | 18,414 | 0.234 | 0.461 | 0.607 | 2.484 | 0.829 / 2.256 | 0.210 | 163,056 |
| [Flags](../benchmarks/desktop/0.65-flags-480.csv.gz) | 6,247 | 0.216 | 0.402 | 0.522 | 2.480 | 0.991 / 1.194 | 0.149 | 162,976 |
| [Bellcut](../benchmarks/desktop/0.65-bellcut-480.csv.gz) | 8,625 | 0.229 | 0.461 | 0.598 | 2.634 | 0.635 / 0.803 | 0.144 | 163,304 |

Watch built 343 detailed cells and replaced 307. Peak 36 near and 24 scenery slots. Ground paint 4,138 KiB, terrain geometry up to 5,731 KiB. Largest near submission 250,512 bytes. Watch peaked at 45,520 triangles and 63 calls. Both Watch and Flags changed the shared paint once. Arrival back at the village bell leaves the coast resident. Bellcut triggered both directions, 22 strips and 1,398,100 bytes total. Largest strip 65,536 bytes, slowest 0.0306 ms. No frame prepared a strip alongside a cell or a scenery row. Validate driver stalls and temperature on the console separately.

The 0.65 Cortex-A7 hard-float build uses EABI5, `/lib/ld-linux-armhf.so.3`, SDL2, libm and libc. QEMU ARM returned 299 PASS records, including the east pass, old saves and journey home. All 55 standalone payload checks passed. Reconstructing the update from 0.64 reused 50 identical replays and verified the new manifest, wrong-base refusal and overwrite protection. This run did not touch a console. Physical results for the new road are outstanding.

## 0.66 · The Shadow Shepherd

* `./build.sh test` returned 809 PASS lines across the gameplay, graphics, storage and sanitizer runs. The 0.65 fixture retained its four conversation histories, eight pass discoveries and eastern pin on the way to the kid and back through a bank reload. The two 872-byte Odyssey banks hold the pottery and rescue records together. Confirmed a 1,344-byte writer bound with all current pairs and domains present.
* Ran 52 SDL replays covering 345,384 frames. The 4,309-frame `sail` starts from the molt, loses the loop, braces, frees the kid and crosses the saddle twice with no bell flags. The 68,210-frame Odyssey finds the drum first on Rowan, receives Len's gift, arranges it at home and reads the family story. Final count 26 adventures, six books, 1,439 XP and 146 coins.
* Compared 198 frames across 13 routes against full geometry at matched detail. All agreed. Reviewed 640×480 captures of the warning, shadow, rescue, both roads from the air, atlas, inset, carved wings and return to Len. `ROUTE=sail ./build.sh capture` recorded a continuous 5,209-frame, 173.63-second replay with reading pauses and audio. See [the route in pictures](TRAVELERS_GUIDE.md#the-shadow-shepherd). The full recording stays local.

Unpaced 480×360 offscreen on the development host, CPU list 0,2, GPU completion in draw. ARM emulation active in the background. Times in milliseconds, memory in KiB.

| Route | Play frames | Median | p95 | p99 | Worst | Transition p95 / worst | Peak save | Peak RSS |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [Sail](../benchmarks/desktop/0.66-sail-480.csv.gz) | 3,158 | 0.245 | 0.338 | 0.482 | 2.164 | 0.570 / 2.172 | 0.102 | 162,672 |
| [Watch](../benchmarks/desktop/0.66-watch-480.csv.gz) | 18,414 | 0.220 | 0.409 | 0.517 | 2.446 | 0.717 / 2.235 | 0.183 | 163,060 |

The replay logger groups the new scripted flights under `menu`. Excluding transitions, the kid's rescue at frames 3045–3256 measured 0.169 / 0.215 / 0.243 / 0.277 ms median, p95, p99 and worst. The climb at 3532–3860 measured 0.194 / 0.260 / 0.332 / 0.664 ms. The return at 3895–4223 measured 0.208 / 0.260 / 0.313 / 2.190 ms. Both directions kept the 36-slot limit. Sail prepared 104 cells, evicted 68 and peaked at 40,999 triangles and 63 calls. Its slowest cell upload was 1.229 ms. Watch still prepared 343 cells and evicted 307 on the longer walk.

QEMU ARM returned 310 PASS records. The Cortex-A7 hard-float build uses EABI5, `/lib/ld-linux-armhf.so.3`, SDL2, libm and libc. All 56 standalone payload checks passed. Reconstructing from 0.61 used 39 unchanged replays. A different base and existing output were rejected. Both package runs had identical payload manifests.

## Physical 0.66

The original goodluckOS GA36-MB A23 reported 506,092 KiB total and 453,504 KiB available before transfer. Confirmed the idle supervisor, 0.61 application manifest and menu hashes. Reassembled the standalone game in an isolated directory. Ran the 4,309-frame rescue there and verified 43 XP after reloading from temporary card storage. Copied and compared the production data, preserved the previous game and switched to the new verified application. The home menu and selector hashes stayed the same. See [installation and rollback](TEKKO.md#home-menu).

Hardware replays at 480×360, native interface, times in ms and process high-water mark in KiB. These commands exercise game input and rendering on the device. Check physical stick feel separately.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [sail](../benchmarks/tekko/0.66-sail-480.csv.gz) play | 3,158 | 18.149 | 36.099 | 36.285 | 47.788 | 3224.09 | 43,156 | 14.120 |
| sail menu | 1,104 | 18.150 | 36.045 | 36.249 | 37.288 |  | | |
| sail transition | 46 | 18.358 | 36.334 | 50.552 | 50.552 |  | | |
| [watch](../benchmarks/tekko/0.66-watch-480.csv.gz) play | 18,414 | 18.155 | 36.151 | 36.313 | 47.279 | 3040.52 | 42,948 | 17.255 |
| watch menu | 1,560 | 18.165 | 36.266 | 36.947 | 44.759 |  | | |
| watch transition | 91 | 18.350 | 36.223 | 49.123 | 49.123 |  | | |

Sail averaged 51.44 frames/s across the whole trace. The 212-frame rescue averaged 51.72. The climb averaged 55.13, with 18.138 / 18.265 / 19.045 / 19.101 ms median, p95, p99 and worst. The descent averaged 49.83, with 18.165 / 36.123 / 36.295 / 37.059 ms. These are the same frame ranges as the desktop table above. The slowest transition, frame 3864, spent 43.891 ms in presentation. The slowest cell preparation took 2.300 ms and the slowest cell upload 2.182 ms. All four survey masks were present at warmup.

Watch ran on the installed game for 20,066 frames at 49.87 fps overall. The final checks found all eight pass records, 24 XP and no bell story flags after reload. A second checksum covered the application, the selector and the running menu after return. Both temporary logs matched the retrieved files. The device was left at the launcher after cleanup and sync.

The ten frames ending at each of the gate approach, great hall exterior, breakfast table, arrow slit and low arch had median intervals between 18.12 and 18.15 ms. The entire journey peaked at 45,520 submitted triangles, 63 draws, 36 detailed cells and 12 waiting. Slowest preparation 2.256 ms, slowest cell upload 2.054 ms. Eleven paint strips totalled 699,050 bytes, slowest 0.371 ms. This run covers the outside of the buildings. Profile the interiors separately as they open.

## 0.67 · The Right to Refuse

Before adding the Bell board, Linux release checks produced 834 PASS lines across content, graphics, storage, native simulation and sanitizer runs. This counts repeated test configurations. The 53 SDL traces verified 365,423 frames with temporary saves. Fourteen comparisons matched full scenery across 212 views, including 14 new interior views. The 83,095-frame Odyssey reached 27 finished stories with 1,499 XP, 146 coins and all six cottage books. The tests check 86 topics on 20 speakers, 172 answers and all 15 recap prints. The isolated storage suite included short writes, full storage, failed sync and rename, bad checksums and future records.

* `refusal` went up on foot from a new profile (5,154 frames), crossed the four thresholds, heard the order first, lifted the press, tried a wrong die and came back to the sun. The final reload in the court kept 60 XP, both optional finds, a stayed order and no bell progress. The [watch guide](TRAVELERS_GUIDE.md#the-right-to-refuse) shows frames from this journey. The local capture has 7,164 frames at 30 fps with audio, including holds for reading (3 min 59 s). Reviewed the approach, royal order, bunkhouse, hammer and final ascent.
* `odyssey` took the other route, began in the forge and returned home to ask questions. `old_sail` used a 0.66 bank with 43 XP, the rescue and both flights. It flew up to the court, entered the hall, heard the order and resumed inside with the whistle. Both 0.67 Odyssey banks measured 880 bytes.
* Further checks covered the wax ring first, moving off the plate, low mana, holding the shoulder across a threshold, invalid records and alternate discovery order. The new Watch cue runs 97.6 s at −21.5 dB RMS and peaks at eight voices. The complete mixer test covers 16 cues and 5,966 notes.

Desktop RTX 2050, SDL offscreen, 480×360, 640×480 interface, CPUs 0 and 2, GPU sync. Times in ms, RSS in KiB. Gameplay statistics exclude transitions and menus.

| Native trace | Play frames | Median | p95 | p99 | Worst | Transition median / worst | Peak save | Peak RSS |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [Refusal](../benchmarks/desktop/0.67-refusal-480.csv.gz) | 4,782 | 0.210 | 0.335 | 0.486 | 2.204 | 0.221 / 0.635 | 0.102 | 163,176 |
| [Sail](../benchmarks/desktop/0.67-sail-480.csv.gz) | 3,158 | 0.246 | 0.346 | 0.497 | 2.104 | 0.286 / 2.338 | 0.120 | 164,124 |

During play the four Watch interiors peaked at 14,679, 10,672, 8,664 and 5,522 triangles respectively and up to six draw calls each. The full approach reached 40,929 triangles and 63 calls. The first frame arrived at 121.10 ms in the Refusal desktop run. Physical 0.67 timings remain to be measured.

At this checkpoint QEMU's ARM simulation and mixer produced 320 PASS records. The standalone ARMv7 build verified 57 files.

### The Bell board and Tor’s Window

* The assembled Linux 0.67 test run gave 856 PASS lines, including ASan, UBSan, the drawings on an alpha surface, migration, the old owl lamp and storage failure injection. Count includes repeated routes. The separate reading-marker check passed for 18 recordings. All 55 SDL command replays passed (371,623 frames). Compared 212 views on 14 routes against full geometry.
* `notices` follows two leads. A first visit can put a reachable destination in the book without inventing a meeting, sighting, conversation or reward. The bell to the hall was 471 m by the fitted path. After reload, the new hall and the kid had replaced both unconfirmed pages with real evidence.
* `lamps` starts with no drawings. Cancel, ask how to find an owl, return, draw a goose and hang it, then keep the lamp through a restart. `naturalist` changes the lamp. `odyssey` reaches 28 completed stories and goes back for Tor’s answer. The west window, its previous contents in storage, the answer and 1,511 XP survived reload. Each bank took 888 bytes. Reviewed the three-minute Bell board recording and the 98-second lamp recording by sampling the 640×480 frames. They use uninterrupted input with extra time to read.

The following Linux runs used logical CPUs 0 and 2, 480×360 internals, offscreen SDL and GPU wait. Timings are in milliseconds. The maximum save column covers the disposable desktop profile.

| Route | Play frames | Median | p95 | p99 | Worst | Transition median / worst | Max save | Peak KiB |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [Notices](../benchmarks/desktop/0.67-notices-480.csv.gz) | 3,882 | 0.210 | 0.438 | 0.483 | 2.231 | 0.388 / 0.978 | 0.088 | 163,936 |
| [Lamps](../benchmarks/desktop/0.67-lamps-480.csv.gz) | 1,600 | 0.264 | 0.486 | 0.547 | 2.100 | 0.444 / 0.906 | 0.089 | 165,244 |

### Physical 0.67

On the original GA36-MB A23 with Panel 2, the same `naturalist` frame 1289 produced two different images at 480×360 with a 640×480 interface. A 0.66 capture stopped early to isolate the defect. The complete 0.67 staged route ran for all 5,177 frames with one snapshot and verified its new profile at 36 XP. The capture makes the worst frame unsuitable for a clean timing comparison.

| 0.66 | 0.67 |
|---|---|
| ![Lamp with its light knocked out](shots/torBefore.png) | ![Goose pattern with the lamp lit](shots/torAfter.png) |

These are device framebuffer readbacks on black, each verified by SHA-256 after transfer. In a 160×160 square at (59,145) the number of pixels with alpha below 250 fell from 24,311 to zero. At (131,229) the RGB values stayed at (255,255,172) and alpha changed from 0 to 255. The 0.67 frame was opaque throughout. The supervised `--proof-book` run reported an eight-bit alpha surface, passed 18 prints, both Fox pictures and the key after swapping pages. The four lamp cutouts had 5,580, 9,429, 6,676 and 6,600 sampled dark pixels and zero low-alpha pixels. These checks verify rendering on the target. Human readability and controls still need playtesting.

All four command traces used temporary travelers, supervised launch and explicit verification after reload. Timings in ms, first frame measured from application startup. The table splits out menu and transition frames and omits the single first frame from the distributions. Peak memory and save time cover each full run.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [naturalist](../benchmarks/tekko/0.67-naturalist-480.csv.gz) play | 5,089 | 18.206 | 36.286 | 37.024 | 52.123 | 3110.30 | 44,884 | 13.125 |
| naturalist menu | 44 | 18.140 | 37.035 | 37.129 | 37.129 |  | | |
| naturalist transition | 43 | 18.235 | 42.534 | 79.730 | 79.730 |  | | |
| [refusal](../benchmarks/tekko/0.67-refusal-480.csv.gz) play | 4,782 | 18.143 | 19.023 | 36.221 | 48.204 | 3090.02 | 43,576 | 33.103 |
| refusal menu | 311 | 18.138 | 19.008 | 36.286 | 37.754 |  | | |
| refusal transition | 60 | 18.191 | 37.453 | 46.373 | 46.373 |  | | |
| [notices](../benchmarks/tekko/0.67-notices-480.csv.gz) play | 3,882 | 18.148 | 36.121 | 36.310 | 43.234 | 3119.75 | 43,368 | 15.732 |
| notices menu | 20 | 19.025 | 36.285 | 36.285 | 36.285 |  | | |
| notices transition | 33 | 23.604 | 46.732 | 51.320 | 51.320 |  | | |
| [lamps](../benchmarks/tekko/0.67-lamps-480.csv.gz) play | 1,600 | 18.279 | 36.325 | 37.098 | 44.026 | 3076.61 | 43,360 | 13.975 |
| lamps menu | 11 | 18.196 | 36.201 | 36.201 | 36.201 |  | | |
| lamps transition | 25 | 28.308 | 37.191 | 49.955 | 49.955 |  | | |

The staged `naturalist` run averaged 43.56 fps, `refusal` 53.34. In 3,324 outdoor play frames of Refusal, p95 was 19.116 ms. Gameplay in the great hall, scriptorium, forge and mess had p95 of 18.979, 18.262, 18.292 and 18.283 ms respectively with at most six calls each. The ARM driver used 219,036 static interior vertices, one more than the x86_64 build. Farm views still frequently miss a refresh.

After verifying the original launcher, live 0.66 and staged 0.67 payload, kept both the 0.66 game and a byte-checked directory of its data under `.pre-067` names. On the installed game the board run averaged 51.02 fps and ended at 0 XP inside the hall. The lamp run averaged 40.34 fps and reloaded with 20 XP. At the end the production data still matched the snapshot in both directions, both launcher hashes matched, the live payload passed its manifest, the supervisor reported an idle launcher and temporary transfer files were removed.

The final 0.67 ARM headless run under QEMU printed 326 PASS records including the old-sail migration. All 59 entries in the final package passed checksum verification. Its executable, assets and command traces match the staged handheld archive. Only the provenance text and its manifest entry changed after staging.

## 0.68 · The painted roads

21 December · Linux navigation checkpoint. `./build.sh test` produced 866 PASS lines across the separate layers, including the sanitizer and interrupted write cases. `check-routes` matched all 56 routes (373,240 frames) and `check-visibility` compared 218 frames in 15 routes to the full draw. In `signs` the traveler passed Stone V on the way to Gannet. The visit surfaced in Look closer without granting the clue, then became a note after examining it. Both posted walks survived reloading. The second walk ended with the previous story active.

The navigation survey reached local gateways from 276,970 points. Its 3,578 gateways and 35,270 certified edges took 438,781 bytes plus 321,642 shared tile bytes. The 98,304 sampled trips averaged 391.16 m, with search high water 2,801 nodes and maximum 91 turns. A separate run followed the actual HUD vector to all 88 named sign destinations with story guidance off. The visibility review caught a map marker hiding the pink trail to Mallow. The corrected trail passed the original image check.

### 0.68 · Wake Me at the Barley

21 December · Final Linux routes. `./build.sh test` printed 888 PASS records across the layers including native, sanitizer, migration and fault injection. `tests/replays.sh` passed 57 graphical routes over 385,945 frames. `./build.sh check-visibility` matched 228 frames on 16 routes. A first run of `watch` caught the birch stand taking the shed skin's A prompt. Moved the stand across the boarding point, checked the two ranges for overlap, then reran the original walk.

`make check-map` covered 88 sign journeys by HUD and 98,304 sampled connections. Mean trip 391.17 m, high search 2,801, most turns 92. The final graph reaches 276,943 points with 3,578 gateways, 35,270 links, 438,802 route bytes and 321,898 bytes in 4,609 shared tiles. The cart's axles were checked against collision every 10 cm. Story assistance, a missed brake, retreat, the birch checkpoint, all three stops on foot and mounted, both free journeys, two rewards owed by Vico and his extra question have coverage. The archived 0.67 Odyssey bank kept Tor's tree and all 28 earlier adventures. The new Odyssey finished 29 with 1,543 XP and played the shelf tune after reloading.

Desktop x86_64 · `CPU_LIST=0,2 SYNC_GPU=1 WIDTHS=480`. The 640×480 UI runs over the 480×360 scene. Times in ms, RSS in KiB.

| Route and phase | Frames | Median | p95 | p99 | Max | Peak RSS | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|
| [signs](../benchmarks/desktop/0.68-signs-480.csv.gz) play | 1,522 | .246 | .438 | .506 | 2.179 | 164,016 | .092 |
| signs transition | 45 | .285 | .559 | .697 | .697 | | |
| [barley](../benchmarks/desktop/0.68-barley-480.csv.gz) play | 6,597 | .225 | .319 | .405 | 2.204 | 163,684 | .115 |
| barley transition | 56 | .428 | .876 | .968 | .968 | | |

Highest play totals were 43,816 triangles and 57 calls for signs, 41,938 and 61 for barley. Inspected the on-screen arrows, blanket and map at native output and sampled the uninterrupted 8,386-frame recording including the trip home. Reproduce with `ROUTE=barley bash tools/record.sh`. The recording stays in build/.

### Physical 0.68

21 December · Third GA36-MB A23. The player volume had gone read-only after an unclean shutdown with over 45 GiB free. Preserved off-device copies of all three games' data. Rehearsed the repair on a copy, restored two missing allocations with the volume offline and verified a clean read-only FAT check. After mounting read-write, every original save directory and the launcher selector matched the backup. See [shutdown and recovery](TEKKO.md#if-the-battery-runs-out).

The standalone ARM package passed manifest verification and the QEMU suite printed 338 PASS records. On hardware, verified the staged 0.68 files, ran the 1,598-frame road-sign journey and checked its progress after reloading from a temporary directory on the player card. Preserved and compared the 0.63 game and data under the paired `.pre-068` names. After promotion the installed program ran all 1,637 frames of Tor’s window and verified the 20 XP result on reload. Both runs used the supervisor and returned to the launcher. Rechecked the installed manifest, running menu, writable mount and original save bytes before disconnect. Both tests replayed controller commands. Human review of the art and controls is still useful.

Frame intervals, time to first frame and peak save in ms. The initial frame is separate from each phase.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [signs](../benchmarks/tekko/0.68-signs-480.csv.gz) play | 1,522 | 18.249 | 36.237 | 36.996 | 42.932 | 3191.96 | 44,120 | 21.006 |
| signs menu | 30 | 18.237 | 36.291 | 36.294 | 36.294 |  | | |
| signs transition | 45 | 20.065 | 36.221 | 36.448 | 36.448 |  | | |
| [lamps](../benchmarks/tekko/0.68-lamps-480.csv.gz) play | 1,600 | 18.296 | 36.294 | 37.091 | 41.899 | 3114.96 | 43,672 | 26.136 |
| lamps menu | 11 | 18.321 | 36.317 | 36.317 | 36.317 |  | | |
| lamps transition | 25 | 31.540 | 36.403 | 41.767 | 41.767 |  | | |

The road trip reached 43,816 submitted triangles, 57 calls and 30 terrain cells. Its highest single-frame cell preparation and upload times were 2.32 and 1.77 ms. No physical cart timing yet.

### 0.68.1 · Storage and power

21 December · 889 PASS lines in `./build.sh test`, including sanitizer, real command routes, migration and injected storage errors. The no-culling comparison passed on the 16 visibility routes. Standalone ARM package and all 338 QEMU records passed. Desktop linker wrappers supplied read-only, full, short write, denied rename, write-time remount, file and directory sync failures. Verified that the previous bank loaded, failure stayed visible, and retry worked. Checked a 15% title warning, 5% play warning, read-only title and failed save in Pause at 640×480 using simulated SDL charge and storage reports. See the [captures](TRAVELERS_GUIDE.md#before-you-put-the-game-away). Physical power thresholds remain untested.

Separately, the original handheld had an unclean shutdown flag with three unused clusters. A read-only pass found no truncated files. Backed up six banks including settings, checked each with the reader, preserved the unclaimed data privately and rehearsed recovery on a sparse copy. The offline device check after reclaiming the three clusters passed, the volume returned writable and the original games’ data, running home and 0.67 installation matched. The children's profiles stayed byte-identical.

## 0.69 · The Hour They Kept

21 December 2026. `./build.sh test` printed 925 PASS records across gameplay, assets, virtual controller, fault injection, graphics, migrations and sanitized runs. Counts include repeated scenarios. This includes a 31-story traveler who starts with Fox, goes home between trips and visits Fen, Vico, Orrin, Una and Talla after using the horn. The early traveler never takes a weapon. Losing, leaving, returning, a wrong dial, the optional letter and ladder, another exit, interrupted listening, an unconfirmed signal and the gold wing all have coverage.

* All 1,024 low ten-bit keeper states checked. Guard alone frees each clasp on all three difficulties. Faults during lock, voices and reward writes kept a readable previous bank and a separate profile. The disposable 0.68.1 musician continued to the stair. Future bits remain protected.
* The conversation book has 95 topics, 190 answers, 20 participants. The 20-print proof and lamp proof passed. The graphics suite checks the star chart, tide table, sky and rider prints, Vesper's body and attack lanes, seventh outfit and the 31st completion tick. All 59 packaged inputs passed rendered verification. Full-submission visibility matched 245 images on 18 routes.
* The first mantle exceeded the travel budget. The final 4,032 traveler poses peak at 2,382 triangles. 5,337 first-person poses peak at 2,056. UBSan caught the pose test entering a four-palette builder with the guardian. Protected the field path and tested Vesper’s actual room model. Of 1,260 opponent poses, 180 exercise Vesper at up to 2,424 triangles.
* The map sample passed 98,304 directed trips, at most 2,801 expanded nodes and 92 bends, plus 88 signed walks. Endurance passed 13.4 km, 507 crossings, 24 save/continue pairs and 118,786 frames. The full `vesper` recording verified 15,737 frames with audio at 640×480. It adds reading time on open pages. No cuts or position changes were inserted.
* The 0.69 ARM simulation and mixer ran under QEMU with 349 PASS records on a separate build from before the last room label, travel mantle, renderer check and test refinements. The physical tests used the final package.
* [Linux offscreen](../benchmarks/desktop/0.69-vesper-480.csv.gz), 480×360, unpaced. Play median / p95 / p99 / worst 0.124 / 0.185 / 0.346 / 2.158 ms. Process peak 171,520 KiB. Submission timing includes no forced GPU wait. The ARM package passed hard-float, loader, dependency and reconstruction checks. The hardware rows below use the standalone package.

| The armed route | At the bottom of the Vault | Back in the list |
|---|---|---|
| ![Waiting for an opening](shots/heronGuard.png) | ![The two voices in the Well of Hours](shots/hourWell.png) | ![Both new pages complete in the journal](shots/journal31.png) |

### Physical 0.69

Original GA36-MB A23. Battery at 100%, 45.1 GiB free before staging. Verified current app and the off-device backup before transfer. Ran the fresh `vesper` traveler from staging, made a verified copy of the original data, kept 0.67 under `.pre-069` and ran `refusal` from the installed binary. Both ran under the supervisor with disposable card storage and checked their outcomes after reload. Rechecked the entire manifest, launcher, paired data and backup of all three games' saves. Removed verified transfer remnants, returned to the menu and released serial.

Times in ms. The first frame is startup from the program log. Frame counts below exclude the separate first CSV row.

| Route at 480×360 | Frames | Median | p95 | p99 | Worst | First frame | Peak KiB | Peak save |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [vesper](../benchmarks/tekko/0.69-vesper-480.csv.gz) play | 9,019 | 18.141 | 18.943 | 36.171 | 48.420 | 3089.98 | 44,144 | 39.697 |
| vesper menu | 610 | 18.137 | 18.942 | 36.221 | 37.398 |  | | |
| vesper transition | 197 | 18.171 | 42.901 | 50.678 | 51.952 |  | | |
| [refusal](../benchmarks/tekko/0.69-refusal-480.csv.gz) play | 4,782 | 18.143 | 19.031 | 36.237 | 48.301 | 3023.04 | 44,196 | 26.544 |
| refusal menu | 311 | 18.145 | 18.992 | 36.227 | 37.915 |  | | |
| refusal transition | 60 | 18.224 | 41.484 | 50.414 | 50.414 |  | | |


The Vault run averaged 54.13 FPS during play. The Noon Cage accounted for 1,193 gameplay frames, 55.11 FPS, 18.258 ms p95, 19.072 p99, 28.762 worst, at most 13,777 triangles and six calls. The Well of Hours averaged 55.05 FPS in 489 gameplay frames. Six builds, 20 room cache hits, two evictions. Largest build 403,262 bytes, peak CPU preparation 7.959 ms, peak upload submission 2.411 ms.

The [same approach on 0.67](../benchmarks/tekko/0.67-refusal-480.csv.gz) had 4,782 play frames at 18.143 / 19.023 / 36.221 / 48.204 ms, 53.47 FPS and 43,576 KiB. This run gave 53.37 FPS, the same median and 620 KiB more peak RSS. One comparison cannot establish a speed change. Some transitions still exceed 50 ms. These are physical controller-command replays. Human play, the horn ending and a real low-charge warning remain separate checks.

### After 0.69 · A longer journal

Linux `./build.sh test` printed 930 PASS records. The sanitized page check compares 348 synthetic IDs with a byte per ID across every prefix, sparse rows, empty words and invalid indices. The game at this checkpoint has 31 authored stories. Both ordinary and sanitized simulation loaded [the 0.69 Odyssey bank](../tests/fixtures/odyssey-069.hex), opened the cottage twice more and kept 1,718 XP, 146 coins, the gate horn and all 31 stories. The tagged portion of both new banks matched the original byte for byte. The reserved top bit and unsigned future groups still block replacement. The installed handheld remains on the release above.

## 0.70a · The Amber Caravan

21 December 2026, Linux x86_64. The [field guide to the crossing](TRAVELERS_GUIDE.md#the-amber-caravan) uses actual controller captures. This run used no handheld. `./build.sh test` printed 963 PASS records across native, ASan/UBSan, migrations, storage faults, controls and graphics. Two village layouts share the same independent outlying walks, so each is counted once. After the final change to Penny's all-clear message, reran both approaches and the returning traveler under sanitizers.

* `amber` is a fresh traveler with no money or equipment. Copy a lead, resume, follow both prints, use the stair, try a wrong balance, leave, recall loads, resume with a part load, cross the moving bridge, lose Penny, retrieve her, leave with Iris and take the reward once. `barge` finds the locked door first, follows the prints in reverse, goes in by the west hatch and uses the other solution without speaking across the water. Both end at 48 XP and zero coins.
* 4,096 pairs of basket masks include 423 legal arrangements and two solutions. Every legal incomplete arrangement allows recalls. The simulation checks the lip on a running jump, both banks of the canal, the loaded and empty yard, and 918 positions that can still reach the older school clue. Storage failures run with three isolated travelers at the loads, span, escort and payment.
* The 98,445-frame `odyssey` reaches the 32nd completed entry with 1,766 XP and 146 coins. The [0.69 fixture](../tests/fixtures/odyssey-069.hex) retains all previous tagged bytes through both banks, then adds the adventure in eight more bytes. The preserved 0.69 executable refused a write against a newer copied lead beside the 936-byte bank and against both 944-byte rescue banks. The disposable files stayed byte-identical after each attempted downgrade.
* `make check-map` passed 98,304 directed trips, 391.18 m mean, high water 2,801 search nodes and 92 turns. The 88 signed journeys still work with the needle off. Four surveys retain 3,578 gateways and 35,270 certified links.
* The 19th cue runs 71.6 s at RMS −19.2 dB with 11 peak voices, zero steals and zero limiter events in the score test. Reviewed the 640×480 market at entry, on the scales and on the span. Fixed a counter hiding the traveler, and boot soles cutting through the slope. The 320-wide output check covers the studs, cloth, chalk, map, beetle, lamp and the wait warning.

[Unpaced offscreen replay, RTX 2050, 480×360](../benchmarks/desktop/0.70a-amber-480.csv.gz) with dummy sound. No handheld frame rate is inferred.

| Phase | Frames | Median ms | p95 | p99 | Worst |
|---|---:|---:|---:|---:|---:|
| Play | 4,395 | 0.136 | 0.256 | 0.309 | 1.160 |
| Menu | 210 | 0.113 | 0.207 | 0.248 | 0.378 |
| Transition | 53 | 0.226 | 0.560 | 0.657 | 0.657 |

One first frame at 0.379 ms. Peak RSS 170,628 KiB. Peak save 0.112 ms. FIELD peaked at 46,035 triangles and 62 calls. Underfair peaked at 16,111 triangles and six calls across 1,640 play frames. Its 312,156-byte mesh took 0.2184 ms to build and 0.1660 ms to submit on this host. Repeat entry hit the cache.

## 0.70 · Six Feet Trading

The first complete merchant and personal journeys run without a starter purse, a required weapon or a quest-state shortcut. Screens are from the Linux GLES2 game. No 0.70 physical measurement yet.

| Controller journey | Frames | Result |
|---|---:|---|
| `merchant` | 14,953 | Weighhouse, escort, two trout, iron tyres, first order, awning, Gannet, Greywater and the gate on foot, second order, share collected once and rope shop. 87 XP, three coins on reload. |
| `basket` | 6,862 | Hatch first, Hobb last. Bell board, moving shepherd, handoff, beetle at rest and earned lantern without investing. 48 XP. |
| `odyssey` | 109,749 | All 33 stories, lantern cancellation and placement, all five crew orders, new stock and 17/day after reload. 1,769 XP, 44 coins. |

| First stall | The five-line ledger |
|---|---|
| ![Penny, Hobb and the awning in Brindlewick](shots/company/ourStall.jpg) | ![All five orders filled and a balance still to collect](shots/company/fullCompany.jpg) |

| Collect once | The supplier's price | Hobb's account |
|---|---|---|
| ![A full coin and part of another](shots/company/onTheRoad.jpg) | ![Three items in stock with discounted tea](shots/company/threeSuppliers.jpg) | ![How Penny chose the name](shots/company/appleWood.jpg) |

* `./build.sh test` produced 1,007 PASS records including native gameplay and migration, ASan/UBSan, GLES2 proof and screenshot tests, simulated pad, audio, animation and storage failures. 22 speakers have 113 questions and 226 answers. Reviewed the original 640×480 captures and sampled the local `merchant.mp4` recording (18,523 frames at 30 Hz with audio, including reading pauses).
* `./build.sh check-routes` rendered 63 full journeys with reward/reload checks. `make check-map` passed 98,304 sampled journeys, 391.17 m mean, 2,801 peak search visits and 92 turns. The yard clearance brings the survey to 276,870 walkable points, 3,578 gateways and 35,270 certified links. The route tables are 438,790 bytes and 4,695 shared direction tiles use 328,162 bytes.
* The 0.70a fixture starts at home with all 32 earlier stories. A resumed traveler can fund the company with no invented evidence of who came first. Reopened both banks (944 to 1,048 bytes). The 0.69 journey and earlier migrations remain under test. Failure injection covers investment, fractional revenue, collection, one-off delivery and discounted purchase including failed directory sync and retry.
* The simulation exhausts 364 valid tier/order layouts, checks 120 timed return trips, unaffordable offers, maximum stock, full and nearly full purses, the eight-day cap, 180 working days, 100,002 skips and rollover. Cart rides move the sun. Standing still, a visit to the book and resting cannot renew the travel allowance. A returned order cannot be sold twice.

### How much is twelve coins?

These are scripted cash flows across fresh travelers, not estimates of player income per hour. Before the desk, the opening journey brought in eight coins at its first save. The full pre-trade Odyssey took in 191, spent 45 and retained 146. The rescue alone paid no gold. Vico pays four for a trout, two for a comb, six for glass and eight for supper. Talla's first sword work costs 15. Twelve puts repairs within reach of three catches. The new merchant journey earned 81, spent 78 and peaked at 45. The extended Odyssey earned 346 and spent 302. Of that, 250 backed the five lines. Orders are scarce commissions. Even the cheapest pantry prices exceed resale, with recipe inputs checked separately.

[Merchant benchmark](../benchmarks/desktop/0.70-merchant-480.csv.gz) on Linux, RTX 2050, unpaced offscreen 480×360 with dummy sound. The peak was 171,552 KiB RSS, 47,588 triangles, 66 calls and a 0.207 ms save. 206 cells built, 170 evicted, 36 resident maximum. Peak terrain upload was 209,328 bytes. The peak build and submission times for terrain cells were 0.125 and 0.423 ms.

| Phase | Frames | Median ms | p95 | p99 | Worst |
|---|---:|---:|---:|---:|---:|
| First | 1 | 0.394 | 0.394 | 0.394 | 0.394 |
| Play | 13,470 | 0.142 | 0.303 | 0.339 | 2.240 |
| Menu | 1,308 | 0.114 | 0.270 | 0.328 | 0.478 |
| Transition | 174 | 0.244 | 0.437 | 0.649 | 0.664 |

Full geometry agreed at 245 comparison frames from 18 routes. Endurance finished 13,400.1 m, 507 crossings and 24 save/continue pairs in each simulation build, followed by 118,786 render frames over 66.0 simulated minutes. All 67 standalone package checksums passed. This archived 17,301,329-byte ARM package has SHA-256 `c9c01f8d7bfc047f3834e9bf5f12796922ea8ad4d7187224e05fb22505675854`.

The 0.70 ARM mixer and complete headless simulation under `./build.sh emulate` passed with 380 PASS records, including the 0.69 and 0.70a migrations. Physical 0.70 validation and human playtesting remain open.

## 0.71a · The Grand Bestiary

**The same sketch before and after.** The `wild` route opens the fawn on its way back through Bellwater. L2 still offers the live model. These are actual 640×480 Linux frames. The last picture comes from the longer `leaves` route.

| 0.70 | Illustrated leaf | Live model |
|---|---|---|
| ![Previous live page](shots/ink/previous.jpg) | ![The fawn in ink](shots/ink/fawnbook.png) | ![L2 returns to a live fawn](shots/ink/liveFawn.png) |

`./build.sh test` reported 1,035 PASS lines across authoring, poses, gameplay, Linux ASan/UBSan, storage faults, migration, sound and graphics. A later prompt edit aligns the sketch toast with **Bestiary** on Skills. `leaves` walks Ivi's original trail, switches through index and model, studies a stone hound's warning without a weapon and reopens its note after continuing. The 33-story Odyssey opens all 22 of the 24 pages available to that traveler. Both ways of freeing Vesper earn her last note. A 1,064 byte 0.70 Odyssey in the cottage reads the book, then reloads twice without acquiring a fictional first sighting. Added malformed and future observation records.

The output-surface proof checks all 24 plates, eight silhouettes and eight pencil studies plus the 20 earlier prints, both letters and all four lamps. The 320 route checks that flipping to the note or index doesn't change the ink. The [480×360 internal trace](../benchmarks/desktop/0.71a-leaves-480.csv.gz) uses the native 640×480 interface. Offscreen Linux NVIDIA RTX 2050, 2,622 play frames, median 0.183 ms, p95 0.376, p99 0.539, worst 1.262. Peak process RSS 175,524 KiB. Thirteen plate changes sent 160,704 bytes each, median 0.0809 ms and maximum 0.166 ms for decode and API submission. Three draw calls, no 3D geometry and no map uploads on those frames. Timings reflect the development machine and include concurrent local build work.

The [wildlife baseline](../benchmarks/desktop/0.70-wildlife.txt) uses 0.70 with counters enabled on ten full desktop replays. Across 93,348 outdoor gameplay frames at 480 the center of at least one of the eight wild subjects was in frame 19.14% of the time. This was 21.92% by day, 7.84% at night and 25.70% in rain. Body centers can be occluded. This measure excludes other animal families and distinguishes submitted subjects from ones the player might see. Reproduce with `tools/census.py` and the routes listed in the table.

All 64 named and special rendered replays passed on the host, including the 109,788-frame Odyssey. The standalone armhf archive was 17,654,404 bytes with 68 manifest checks (SHA-256 `2d8929addf3b3b9ef562352208509a1c916f87d1541377b89a090b0cdbb7130f`). The host reconstructed it from the verified 0.69 base plus 6,151,576 bytes, reusing 52 identical command files. The negative reconstruction tests reject an incorrect base, changed or missing recording, or occupied destination.

The ARM mixer and simulation under QEMU passed with 390 PASS records, including both old company banks, the 22-page journey, the patrol encounter and both Vesper outcomes. Emulation used an isolated source copy before the two sketch notices were shortened. The handheld ran the packaged build.

### Physical 0.71a

The original A23 had 45.1 GiB free on a writable player partition. The 0.69 source manifest, the six game-save files against the host backup, the other games and the launcher all checked out. The new files were reconstructed in a separate staging directory. The proof on an 8-bit alpha output passed all 24 plates, eight silhouette and pencil pairs, 20 prints and both letters. Tor’s four windows had 5,580 / 9,429 / 6,676 / 6,600 cut pixels respectively and zero low-alpha pixels. Both the 0.69 executable and matching save copy are preserved with the suffix `.pre-071a`.

The supervisor ran both traces with disposable profiles at 480×360 with the 640×480 interface and ALSA. [Merchant](../benchmarks/tekko/0.71a-merchant-480.csv.gz) ran from staging through the Gannet supply run, collection and reinvestment. Its reload verified 87 XP and 3 coins. [Leaves](../benchmarks/tekko/0.71a-leaves-480.csv.gz) ran from the installed copy and verified the book and encounter with 67 XP after reload.

| Route / phase | Frames | Median ms | p95 | p99 | Worst | Average play FPS | Peak process KiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Merchant play | 13,470 | 18.177 | 36.222 | 36.943 | 50.153 | 46.61 | 44,372 |
| Merchant menu | 1,308 | 18.172 | 36.279 | 37.053 | 50.138 | | |
| Merchant transition | 174 | 23.442 | 47.101 | 51.360 | 51.514 | | |
| Leaves play | 2,622 | 18.315 | 36.299 | 37.064 | 52.540 | 39.84 | 44,528 |
| Leaves menu | 40 | 35.719 | 36.358 | 37.142 | 37.142 | | |
| Leaves transition | 33 | 36.096 | 51.022 | 51.832 | 51.832 | | |

Each CSV includes one additional first frame. The 121 merchant saves reached 35.030 ms. The longest of 18 leaves saves took 40.129 ms on the slowest gameplay frame. Fast page turns deserve a separate measurement. The book decoded and submitted 160,704 bytes on each of 13 changes, 18.326 ms median and 19.218 ms worst. Consecutive changes cost more than most first opens. Recheck those frames using alternating texture slots before increasing the book’s footprint. Use `python3 tools/report.py` on the decompressed CSV for phase breakdowns.

The new and rollback manifests, the original save tree, its matching backup, the launcher and neighboring game checks all passed again after both runs. Staging and supervised test files were removed, storage synced and the idle launcher restored. These runs test real hardware through recorded controls. Human play and the updated wildlife population remain separate checks.

## 0.71 · The living forest

### Following Ivi's trails

The first pass increased the number of authored dens from 43 to 151 while retaining 14 simulation slots. The ten controller traces used for the [0.70 count](../benchmarks/desktop/0.70-wildlife.txt) were kept intact and [replayed at 480](../benchmarks/desktop/0.71-habitats.txt) including the former naturalist approach. Over 93,348 outdoor play frames, the share with at least one wild animal center inside the camera rose from 19.14 to 26.75 percent. Forest went from 7.58 to 26.84, Long Road 8.16 to 26.76 and Pasture 14.80 to 40.40. The night sample changed less, from 7.84 to 9.18. Mean submitted animal triangles went from 540 to 663, the peak stayed at 4,379. Terrain or foliage can obscure a projected center. No insect groups or pets enter the calculation.

A fresh `naturalist` journey now finds a smaller locket owl while coming down from the Ridge. The first capture failed the existing color test at 3,541 violet pixels in the subject box. The size-aware camera produced 5,606 on the same encounter. Both captures use 320×240 internal resolution with native UI.

| Original sketch framing | Same owl after adjustment |
| --- | --- |
| ![Small owl on a rail in the woods](shots/habitats/locket1.jpg) | ![Owl fills the sketch corners](shots/habitats/locket2.jpg) |

The host suite passed with 1,035 PASS records including both sanitizer and ordinary play, migration, fault injection, 32,256 guidance comparisons over 448 pages, a day at every hillside den and the graphics proof including two successive cache hits. These measurements precede the new insect colonies.

### Small wings

`nectar` approaches the wagon, silver reeds and ferns on foot from a fresh profile. The controller route reads three illustrated notes, changes landscapes twice, reloads twice and finishes at zero coins and experience. Reviewed the uncut 1,877 frame Linux recording and the three close views and book pages at 640×480. The full Linux test command emitted 1,044 PASS lines including sanitizer runs, day and night approaches to all hundred homes, interruption, visitor exchange and migration checks.

On the [same ten desktop traces](../benchmarks/desktop/0.71-wings.txt) `tools/census.py --wings` counts insect centers inside the camera frame separately from large animals. At least one projected into 35.76% of 93,348 outdoor play frames. Peak seven framed, eight submitted. Plants and visitors together cost 30.1 triangles on average, 231 at peak. Projection does not test occlusion. Physical checks for this change are pending.

### An Ear to the Ground

* From a new title screen `listener` visits Ivi, follows the moths through Blackroot, tries an incorrect note and interrupts the sketch. It reloads between taps, on the hillside and at the hollow. The traveler leaves in a Mosscloak and finds hare tracks, with 38 XP, no coins, no weapon and no main-story flag. The 9,148 input ticks include reading and camera stops. This measures a route, not human playtime.
* `odyssey` makes a second trip past Wick on foot and asks Ivi about the two voices in the Well. Story 34 ends with 1,807 XP and 44 coins. Earlier milestones, both banks, appearance, letters, the company and its remaining credit stay under test. Both routes passed on ARM under QEMU.
* 62 of the 4,096 possible low-bit snapshots are reachable. Test each independently, including no record and clues in either order. Reject the rest. Protect unknown high bits. Fault injection interrupts the call, sketch, band, walk, word and gift on temporary storage. Check the adjacent profile on each retry.
* An elder tree filled the camera on the inside turn. Refitting the skirt, moving the lens and checking both coat and antler colors in the output caught the loss of the subject. The contact pass fits the neck and skull to separate brass ferrules. The two tips stayed within 0.00002 m in the 600-frame rig sweep at each stop. Also check that he raises his head before turning uphill.

| Earlier bend | Same trail after the camera work |
|---|---|
| ![The trunk obscures the trail](shots/listener/firstBend.jpg) | ![Traveler and stag both in view](shots/listener/underBough.jpg) |

| Moths landing in his antlers | Lifting away from the copper | The last two grooves |
|---|---|---|
| ![In close view](shots/listener/antlerLight.jpg) | ![The tips clear the pipe](shots/listener/leaveCopper.jpg) | ![Antlers against the wood](shots/listener/lastStand.jpg) |

The final Linux test ran normal gameplay and ASan/UBSan, 1,057 PASS lines in all. The [480×360 desktop replay](../benchmarks/desktop/0.71-listener-480.csv.gz) had 4,296 play frames at 0.154 / 0.305 / 0.356 / 1.034 ms median / p95 / p99 / maximum. Peak 56,576 triangles, 58 calls, 13,730 actor triangles, 174,840 KiB process RSS and 0.194 ms per save. This is the development GPU with presentation unpaced. The Linux recording with audio runs 6,614 frames at 30 Hz with reading time added. Review the turn at the copper in motion around 1:20. The movement commands are from the production controller replay.

All 66 Linux controller replays passed, 468,641 rendered frames. The two amended journeys ran for 4,574 and 113,938 frames. Visibility matched full geometry in 245 comparisons across 18 routes. The staged ARM executable’s SHA-256 starts with `0b79563d61f8`. The output-surface proof on the original A23 passed 28 plates, 8 silhouettes, 8 pencil studies, 20 prints, both Fox pictures with the key and all four lamp patterns.

The 98,304-trip map run took at most 2,801 search nodes and 92 turns. The sample averaged 391.17 m. Native and sanitizer endurance runs each crossed 507 boundaries in 13.4 km with 24 save and continue pairs. Graphics endurance sampled 118,786 frames over 66 simulated minutes. The first and twelfth play p95 were 0.271 and 0.273 ms respectively. The renderer’s terrain working set ended at 6,780 KiB.

### Physical 0.71

On the original GA36-MB A23 the supervisor ran the staged build, with 480×360 internal graphics, a 640×480 interface, ALSA and disposable profile banks. The six existing profile files matched a private backup before testing. [Listener](../benchmarks/tekko/0.71-listener-480.csv.gz) verified a new player’s progress through the hollow, the reward and the trip back to the hares. Average play rates were 39.24 FPS in Hearthvale (1,347 frames), 50.38 in Bellwater (1,222) and 50.11 in Blackroot (1,727). Peak measured save cost was 27.061 ms over 30 frames with saves. Three of the 46 transition frames were longer than 50 ms.

| Route / phase | Frames | Median ms | p95 | p99 | Worst | Average play FPS | Peak process KiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Listener play | 4,296 | 18.184 | 36.207 | 36.954 | 43.324 | 46.17 | 44,308 |
| Listener menu | 231 | 18.158 | 36.260 | 36.401 | 36.991 | | |
| Listener transition | 46 | 18.809 | 50.114 | 50.828 | 50.828 | | |
| Leaves play | 2,622 | 18.322 | 36.317 | 37.073 | 39.772 | 39.52 | 44,532 |
| Leaves menu | 40 | 36.032 | 36.353 | 36.442 | 36.442 | | |
| Leaves transition | 33 | 36.147 | 46.624 | 49.058 | 49.058 | | |

[Leaves](../benchmarks/tekko/0.71-leaves-480.csv.gz) used byte-identical input to [0.71a](#physical-071a). The book needed 11 plate uploads instead of 13. Measured decode and submission fell from 18.33 ms median and 19.22 ms maximum to 3.00 and 4.63 ms. Keep the alternate texture. Presentation still takes two refreshes on many menu frames. Outdoor play averaged 39.52 FPS compared with 39.84 previously. This pair of runs establishes a much lower page upload cost, with no measurable general speedup.

Rechecked all 70 files, staged progress after reloading, idle launcher and both current manifests. Promoted the staged directory and retained a matched 0.71a rollback pair. Repeated the display proof on the installed game. The six active files still matched the host backup and the rollback copy. Other games' save fingerprints, launcher and overlay matched. Removed temporary staging and transfer files, synced, checked that only the launcher was populated and closed the connection. These were supervised controller replays on the physical unit. No child profile was opened by a replay. Human testing remains separate.

The full QEMU run emitted 397 PASS lines before the final antler fit. Reran the changed `listener` and `odyssey` paths on ARM after the contact and timing changes.

### 0.72a · A Pocketful of Sky

Linux `./build.sh test` recorded 1,083 PASS lines including sanitizers, graphical checks, storage faults and both recovery banks. `nightprint` takes a fresh unarmed traveler through the Watch to the ribbon press. `odyssey` now connects 35 stories and projects a chosen slide at home (1,852 XP, 346 coins earned, 302 spent, 44 left). Its room cache built 22 rooms, reused a room 40 times and evicted 18 in four slots. The new static workshop used 9,386 triangles and 320,940 packed bytes. Reviewed the dial, hints, changed room and cottage projection in [640×480 captures](JOURNEY.md#a-pocketful-of-sky).

`skyhome` continues a prior 0.70 traveler after the other signal. Both saved banks grew from 1,064 to 1,112 bytes. Checked a saved favorite, two exposures, the still available third picture and existing commercial and naturalist progress. ARM and physical testing of the workshop follow the wider Watch pass.

## 0.72 · The Last Shift

Linux `./build.sh test` produced 1,089 PASS lines, including ASan/UBSan, 243 reachable interaction sites, the cat's whiskers and bead at 480×360, both signals, journal progress, old travelers and injected write faults. The soot drawer test makes three withdrawals as space becomes available. It checks each step through full media, short writes, failed sync, denied rename, read-only storage and a read-only remount. It checks failed attempts against the prior bank and verifies the other profile. A perfect guard with the strap and Heron Mantle restored 24 stamina, capped at 100. An ordinary block still used stamina.

The full ARM QEMU run emitted 408 PASS lines. The full Linux and QEMU runs preceded the final close-up camera adjustment and the split between the penniless basket run and optional float. After that split, four targeted ARMv7 QEMU journeys passed, including `barge` with both cordials and five coins, `basket` without a coin, `refusal` with nine coins and the strap, and `nightprint` with 25 coins, three sky glass, both claim words and the pocket sky. All inputs came from the ordinary controller pilot.

After the final adjustments the packaged command traces passed all 67 desktop routes. The visibility comparison matched full geometry in 245 frames across 18 routes. The map sample covered 98,304 directed trips with a 2,801-node high water mark and at most 92 turns. Native and sanitizer endurance runs each covered 13,400.1 m, 507 crossings, 218,465 clock ticks and 24 save and continue pairs. The 66-minute simulated graphics run sampled 118,786 frames. Reviewed the Night Printer in motion in a local recording (20,803 frames with audio, including pauses to read the pages). The 18,143,389-byte standalone archive has SHA-256 `99298468b0515da1649d779d838778832c97cd5d9c1928063779a199b7b2288f`.

### Room cost

[Matched gameplay](JOURNEY.md#the-last-shift) at 640×480. Static meshes only. Camera, people, air, water, active machinery and finds can add to a frame. All fit the same four 512 KiB cache slots. The older placement of a hero in front of a low cache and the hem crossing the boots prompted the final close-up pass.

| Interior | 0.71 triangles | 0.72 triangles | Packed bytes in 0.72 |
|---|---:|---:|---:|
| Hall | 7,507 | 8,304 | 277,200 |
| Writing House | 4,374 | 6,324 | 225,096 |
| Forge | 2,319 | 3,991 | 137,146 |
| Twelve Beds | 3,695 | 6,965 | 250,862 |
| Hanging Sky | 8,770 | 12,302 | 421,284 |
| Cistern | 8,586 | 11,506 | 389,180 |
| Lamplighter | 7,583 | 11,493 | 395,022 |
| Dead Letter Loft | 11,341 | 13,002 | 459,084 |
| Noon Cage | 8,480 | 10,820 | 375,288 |
| Well | 9,846 | 12,282 | 415,356 |
| Underfair | 8,626 | 10,866 | 392,108 |
| Night Printer | — | 9,386 | 321,004 |

### Physical 0.72

The [Night Printer trace](../benchmarks/tekko/0.72-nightprint-480.csv.gz) covers all 12,433 frames on the original GA36-MB A23 at 480×360 with 640×480 output and ALSA. A disposable traveler left Brindlewick unarmed, explored the Watch, freed Vesper, chose the wing, recovered five finds, printed the three plates and returned to the valley. The game reopened the temporary profile and verified progress, 25 coins and 292 XP. The new journey has a different mix of rooms and actions from the 0.69 and 0.71 routes. These rates describe this build and journey.

| Phase or part of play | Frames | Median ms | p95 | p99 | Worst | Average FPS |
|---|---:|---:|---:|---:|---:|---:|
| All play | 11,422 | 18.140 | 18.904 | 36.139 | 47.286 | 54.26 |
| Hearthvale | 3,419 | 18.146 | 19.242 | 36.272 | 47.286 | 52.65 |
| Citadel rooms | 1,694 | 18.138 | 18.332 | 22.852 | 45.302 | 54.65 |
| Vault chambers | 5,906 | 18.139 | 18.271 | 19.094 | 34.406 | 55.08 |
| Night Printer | 403 | 18.139 | 18.292 | 19.109 | 27.274 | 55.06 |
| Menus | 734 | 18.142 | 18.964 | 36.161 | 37.428 | 54.14 |
| Transitions | 276 | 18.208 | 45.304 | 50.409 | 51.451 | 43.00 |

The separate first frame measured 54.571 ms, with 3.04 s to first presentation from startup. Peak RSS reached 44,848 KiB. Five transitions reached 50 ms. The largest save cost was 38.596 ms across 118 frames with saves. Room preparation reached 18.58 ms CPU and 3.10 ms upload. The added room detail stayed within six draw calls per gameplay frame inside the Watch rooms, Vault and workshop. The most expensive outdoor frames, transition latency and card writes still merit attention.

The host kept a verified private copy of all six active profile files. Both display proofs passed (28 plates, eight silhouettes, eight studies, 20 prints, both fox drawings, key and four lamps). Verified all 71 packaged files before promotion, retained the previous executable and a matching save snapshot under `.pre-072`, and checked both manifests after installation. All six originals still matched both copies after the installed proof. Launcher, menu and unrelated game fingerprints matched. Removed temporary files, synced, checked for the idle launcher and disconnected. This was a supervised replay. Human impressions and a physical run of the Underfair float remain separate checks.

## 0.73 · The Second Knock

[Two paths through Bellbough](TRAVELERS_GUIDE.md#the-second-knock) start with empty travel slots. `knock` copies the note at the bell, meets Tansy first, repairs glass then reeds, takes the bridge and asks about supper. `tideletter` follows Joss through the quilt before meeting Orrin, tests an incomplete line, walks both rims, leaves and comes back, signs with three low notes and calls before meeting Tansy. It checks all ten places, both new quilt squares, the blue cup and the late introduction. Both leave and reload partially turned boards. In the 128,225-frame Odyssey the same traveler follows [all 36 stories](shots/bough/allThirtySix.png) through the return wire and five illustrated pages, finishing with 1,910 XP and 44 coins on sunrise eight.

* Linux `./build.sh test` gave 1,118 PASS lines including ASan, UBSan, all 256 interaction sites, 2,332 poses across 22 residents and 268 answers across 134 topics for 24 speakers. All eight signatures, both questions, the three reply notes in the signed order, assistance, invalid boards, repeated turn-in and the distinction between a dodge, a jump and a practice bout have coverage.
* [The 0.72 Odyssey fixture](../tests/fixtures/odyssey-072.hex) came from the previous release in disposable storage. Both banks continued from 1,136 bytes to 1,184, keeping the horn, pocket sky, stag, partnership, balance and prior conversation records. At each of six checkpoints, [host fault injection](../tests/failures.c) exercised full media, short write, failed sync, denied rename, read-only media and remount. Each failed attempt recovered the preceding valves, history and XP. Successful retries survived reload and the other traveler stayed independent.
* All 69 packaged desktop controller routes passed (505,355 frames). Visibility matched full geometry in 266 frames over 20 routes, 21 checks on the two new journeys. The map sample covered 98,304 directed trips, 391.17 m mean, 2,801 nodes at peak and at most 92 turns. All 88 sign routes across 16 junctions passed. Endurance covered 12 laps, 13,400.1 m, 507 crossings and 24 save and continue pairs, with 118,786 graphics frames in 66 simulated minutes.
* The [unpaced Linux trace](../benchmarks/desktop/0.73-knock-480.csv.gz) on the RTX 2050 measured 0.127 / 0.227 / 0.317 / 1.064 ms median / p95 / p99 / worst in play. These timings include submission and do not wait for GPU completion. Across `detour`, `knock`, `tideletter` and `kestrel`, 133 sampled RGB frames matched across the change to [two remote terrain textures](ARCHITECTURE.md#old-roads). Reviewed [640×480 captures](JOURNEY.md#the-second-knock) and a local 5,857-frame recording with audio and extra reading time.
* ARMv7 QEMU produced 419 PASS lines for simulation and sound, including both routes, Odyssey and the 0.72 migration. The final graphics and approach changes were checked on desktop and in the standalone build on the handheld. The archived standalone package is 19,008,920 bytes, SHA-256 `27a021214037680adf52d786eea00ed3b4ca283d2a5e2f884383e25855622387`. A second package build matched the installed executable and all 73 manifest entries. The ARM executable has SHA-256 `682910e1d0df9922885870c5ec5f381ff49f69afc1b871bb283513a81959dbc9`.

### Physical 0.73

Original GA36-MB A23, Mali-400, 480×360 world, 640×480 output and ALSA. The launcher supervised [knock](../benchmarks/tekko/0.73-knock-480.csv.gz) from the verified stage and [tideletter](../benchmarks/tekko/0.73-tideletter-480.csv.gz) from the installed package. Each traveled through Brindlewick, Bellwater Falls and Blackroot, saved to a disposable profile on the card and verified the reply and reward after reload (58 XP, zero coins, area 31). The routes differ in camera path and activities.

| Route and phase | Frames | Median ms | p95 | p99 | Worst | Average FPS |
|---|---:|---:|---:|---:|---:|---:|
| Knock · all play | 3,663 | 18.190 | 36.270 | 37.024 | 50.685 | 44.94 |
| Knock · Bellbough play | 1,955 | 18.201 | 36.287 | 37.070 | 50.685 | 43.57 |
| Knock · menus | 192 | 18.152 | 36.205 | 36.922 | 37.095 | 50.61 |
| Knock · transitions | 51 | 18.274 | 48.415 | 52.624 | 52.624 | 40.84 |
| Tideletter · all play | 4,597 | 18.166 | 36.206 | 36.488 | 50.942 | 48.20 |
| Tideletter · Bellbough play | 2,891 | 18.160 | 36.186 | 36.339 | 50.942 | 49.32 |
| Tideletter · menus | 507 | 18.191 | 36.290 | 37.046 | 37.228 | 43.89 |
| Tideletter · transitions | 83 | 19.067 | 37.463 | 52.068 | 52.068 | 38.96 |

Full traces contain 3,907 and 5,188 frames. The separate first frames took 37.081 and 46.718 ms, with startup to first presentation at 2.934 and 2.943 s. Peak RSS was 44,408 and 44,236 KiB. Peak save times were 26.107 and 32.510 ms across 24 and 43 frames with saves. Peak upload times were 0.995 and 0.873 ms. Both trips stayed within 128 KiB of uploads per frame and used zero synchronous gate fallbacks. Bellbough play peaked at 53,107 triangles and 26 calls across the two runs.

One play frame on each approach to Bellbough and five transition frames across the runs reached 50 ms. Both long play frames spent about 40 ms in swap and recorded zero save and upload time. Watch that view and card latency on later visits. These are supervised replays. Puzzle readability, sound cues and the ease of finding a route unaided still need human playtesting.

Both display checks passed for 28 field plates, eight silhouettes, eight studies, 25 prints, both Fox drawings, the key and four lamps. Verified the private backup and retained a paired 0.72 installation and profile snapshot under `.pre-073`. Checked both complete manifests after promotion. All six original profile files matched the backup after play. The launcher, menu and other games retained their fingerprints. Removed transfer and test files, synced, confirmed the idle launcher and closed the connection with 44.9 GiB free.

## 0.74 · Work at the Bell

[Fifteen jobs](TRAVELERS_GUIDE.md#work-at-the-bell) on a second page of the bell board. `bounties` starts with an empty slot and no weapon. It takes four peaceful jobs, gives one back, reloads five times along the way, walks Biscuit home and collects 37 coins with zero XP. `wolfpack` collects a sword, scares off two ash wolves with a reload before the claim and earns 13 coins. Its 5 XP is ordinary weapon practice.

* All 238 desktop checks passed. These are the steps of `./build.sh test` and `check-routes`, run as separate processes, including ASan and UBSan builds and every packaged route in a new rendered process. The 71 replays cover 509,702 frames.
* All 69 command traces from 0.73 came out byte-identical, so existing journeys take the same steps.
* [Job checks](../tests/jobs.c) cover rotation over 40 sunrises, every job held for a week and reloaded, full purses, second claims, giving back, bad records, three goose lanes walked end to end and three wolf dens. `--proof-book` measures the text of all 15.
* [Fault injection](../tests/failures.c) covers accepting, carrying, a second job and payment, each with six kinds of failed write. The card holds the goods or the pay, never both or neither.
* [A finished 0.73 traveler](../tests/fixtures/odyssey-073.hex) took all five kinds of work. Both banks grew from 1,176 to 1,216 bytes and kept 36 stories, 44 coins and all earlier records.
* Visibility matched full geometry in 266 frames over 20 routes. ARMv7 QEMU passed all 75 checks with 426 PASS lines.
* On the RTX 2050, three paired runs of `hunt` and `village` with GPU sync gave medians within 0.010 ms of 0.73. [`bounties`](../benchmarks/desktop/0.74-bounties-480.csv.gz) had a 0.289 ms median. The hourly endurance run was not repeated for this release.
* The package is 19,107,170 bytes, SHA-256 `c2a15f8e06287ef1522252bf32982523629817b71ba7235e339975c08647281a`, with 75 manifest entries. The ARM executable is `af72c96be2cdd3e69566d233a793562382273a62806c1f4f6f8af28bd20f909e`. The dependency check in `tools/package.sh` now sorts the same way in every locale.

### Physical 0.74

Original GA36-MB A23, Mali-400, 480×360 world, 640×480 output and ALSA. Idle launcher, battery at 92% and charging, 454,940 KiB available and 44.9 GiB free before transfer. Both routes passed from staging and again from the installed package, using disposable profiles. The table shows the installed runs of [bounties](../benchmarks/tekko/0.74-bounties-480.csv.gz) and [wolfpack](../benchmarks/tekko/0.74-wolfpack-480.csv.gz).

| Route and phase | Frames | Median ms | p95 | p99 | Worst | Average FPS |
|---|---:|---:|---:|---:|---:|---:|
| Bounties · play | 3,219 | 18.28 | 36.30 | 37.05 | 46.75 | 40.65 |
| Bounties · menus | 51 | 36.18 | 51.15 | 54.45 | 54.45 | 32.66 |
| Bounties · transitions | 43 | 34.61 | 40.44 | 47.53 | 47.53 | 33.50 |
| Wolfpack · play | 990 | 18.30 | 36.33 | 37.17 | 37.29 | 39.81 |
| Wolfpack · menus | 26 | 36.13 | 36.33 | 42.51 | 42.51 | 34.53 |
| Wolfpack · transitions | 16 | 22.39 | 51.79 | 51.79 | 51.79 | 33.22 |

These jobs stay around the village, the farm and the oats, which are among the heavier views. To separate that from the new code, `notices` ran alternately on 0.73 and 0.74, twice each. Play averaged **51.07 and 51.12 FPS** on 0.73, **51.04 and 51.08** on 0.74. Installed `hunt` averaged 44.41 and `knock` 44.91, against 44.94 for `knock` in 0.73.

No play frame reached 50 ms on either new route. Accepting or settling a job writes the card for about 10 ms, which can miss a refresh. Four such menu frames took 51 to 54 ms. Peak RSS was 43,404 KiB and the longest save 27.0 ms.

The installed display check passed for 15 slips, 28 plates, 25 prints and four lamps. Six original profile files matched the private backup before and after installation. The 0.73 game and a verified snapshot are kept under `.pre-074`. All earlier recovery pairs were unchanged. Test files were removed, the card synced and the connection closed at the idle launcher with 44.8 GiB free.

Human checks remain for finding the Work page unaided, reading the slips at arm's length, the pace of a goose and the wolves' warning with the physical buttons.

## 0.75 · Leave a Light On

[Owlhold](TRAVELERS_GUIDE.md#leave-a-light-on), a new [title page](TRAVELERS_GUIDE.md#the-title-page), names, a travel ledger and a way to erase a slot. `owlhold` starts with an empty slot and no weapon. It walks around the sleeping wolf, makes one wrong guess at the table, lights all three roads, reads the log, blinks goodnight, tells Brock, visits the pups and reloads with 64 XP. `odyssey` now continues through the fort and finishes [all 37 stories](shots/owlhold/allThirtySeven.png) with 1,974 XP and 44 coins.

* All 242 desktop checks passed, including ASan and UBSan builds and every packaged route in a new rendered process. The 72 replays cover 521,181 frames.
* Of the 71 command traces from 0.74, `odyssey` is longer. `tern`, `tideletter`, `visitors` and `watch` differ by a few extra presses in the quilt, which has two more patches. The other 66 are byte-identical.
* [Erasing](../tests/shelf.c) fails each of its six file operations alone and as the last before a power cut. The traveler was in the slot or could be brought back every time. A short press, an early release, a carried button and a protected newer file change nothing.
* [A finished 0.74 traveler](../tests/fixtures/odyssey-074.hex) took a name and the opening guess (1,216 to 1,272 bytes) and lit the first road (1,280 bytes). All earlier records kept their bytes in both banks. [Eight interrupted writes](../tests/failures.c) at each stage of the fort recovered the step before.
* [Each lamp map](../tests/owlhold.c) has one answer, and the hint reaches it from any arrangement. Dumpling made 56 lamp visits without passing the light, pushing anyone or staying out.
* A traveler from an older version may have saved where the fort, a lamp post or the den now stands. All 7,376 such places on a 10 cm grid wake beside the obstacle on ground that leads home.
* Visibility matched full geometry in 273 frames over 21 routes. ARMv7 QEMU passed all 76 checks with 437 PASS lines.
* Three paired runs with GPU sync on the RTX 2050 gave these medians in play. [`owlhold`](../benchmarks/desktop/0.75-owlhold-480.csv.gz) had a 0.241 ms median and a 0.382 ms p99. The hourly endurance run was not repeated for this release.

| Same route on both builds | 0.74 median ms | 0.75 median ms | 0.74 p99 | 0.75 p99 |
|---|---:|---:|---:|---:|
| Hunt | 0.276 | 0.274 | 0.586 | 0.577 |
| Village | 0.336 | 0.337 | 0.557 | 0.576 |
| Notices | 0.225 | 0.226 | 0.513 | 0.514 |

* The package is 19,343,236 bytes, SHA-256 `37fab9788c85937082c5d9c066bfd3d6d22a00e08da2c63cc787889536b2ceb6`, with 76 manifest entries. The ARM executable is `913600db18087c319df7a01f18e89ba71df22d517efff53c280b9c21a4ca8d08`.

### Physical 0.75

Original GA36-MB A23, Mali-400, 480×360 world, 640×480 output and ALSA. Idle launcher, battery at 98% and charging, 453,140 KiB available and 44.8 GiB free before transfer. `owlhold` passed from staging and again from the installed package, on disposable profiles on the card. The table shows the [installed run](../benchmarks/tekko/0.75-owlhold-480.csv.gz).

| Phase | Frames | Median ms | p95 | p99 | Worst | Average FPS |
|---|---:|---:|---:|---:|---:|---:|
| All play | 3,961 | 18.18 | 36.23 | 36.96 | 49.38 | 46.44 |
| Bellbough | 1,428 | 18.25 | 36.26 | 37.00 | 49.38 | 42.46 |
| Inside Owlhold | 840 | 18.14 | 18.26 | 19.11 | 28.23 | 55.10 |
| Menus | 637 | 18.16 | 36.22 | 36.49 | 45.58 | 49.46 |
| Transitions | 86 | 18.23 | 38.84 | 49.50 | 49.50 | 42.92 |

No frame after the first reached 50 ms on the installed run. The staged run had two, a 55.5 ms play frame that waited on the display and a 67.9 ms transition with a 63.6 ms save. The longest save on the installed run was 41.2 ms. The median save on the staged run was 11.5 ms, against 11.1 to 11.3 in the last two releases, so watch the card rather than the size of the save. Peak RSS was 44,532 KiB and startup to first presentation 3.02 s.

`notices` ran twice on each version in the order 0.75, 0.74, 0.74, 0.75. Play averaged **51.03 and 51.08 FPS** on 0.74, **51.09 and 51.04** on 0.75.

The display check passed from staging and after installation for 15 slips, 28 plates, 26 prints and four lamps. The installed game also opened copies of the owner's travelers from 0.74 and left the copies unchanged. All six original profile files matched the private backup before and after installation. The 0.74 game and a verified snapshot are kept under `.pre-075`. All earlier recovery pairs were unchanged. An older `crown-test` folder holding only two settings files was left alone. Transfer files were removed, the card synced and the connection closed at the idle launcher with 44.7 GiB free.

The title page has been checked on the handheld only by automated runs. Human checks remain for its readability, the lamp maps at arm's length, spelling a name with the D-pad, the hold to erase and meeting Dumpling with the physical controls.

## 0.76 · The Bell in the Water

[The Drowned March](TRAVELERS_GUIDE.md#the-bell-in-the-water), three rope boards, a blinked signal, Sedge, Osier's bell, a round with Dot and pups that grow. `march` starts with an empty slot and no weapon. It finishes Owlhold, makes a wrong pull and two wrong answers, visits all seven sights, reads the bell, tells Tansy, walks one round and reloads with 160 XP. `odyssey` now finishes all 38 stories with 2,046 XP.

* All 245 desktop checks passed on the final build, including ASan and UBSan builds and every packaged route in a new rendered process. The 73 replays cover 558,191 frames.
* Of the 72 command traces from 0.75, `odyssey` is longer. `owlhold`, `tern`, `tideletter`, `visitors` and `watch` differ by one to seven frames, mostly from two more quilt patches. The other 66 are byte-identical.
* [The rope boards](../tests/march.c) have 650 reachable positions and the hint leads home from every one. 324 real histories of the chapter each have exactly one next step and leave nobody over water. Wrong pulls and wrong answers cost nothing.
* [A finished 0.75 traveler](../tests/fixtures/odyssey-075.hex) set the first stair and grew from 1,280 to 1,296 bytes. Older travelers from 0.72 onward passed their own upgrades. Unknown March records protect the bank. [Eleven interrupted writes](../tests/failures.c) at each stage recovered the step before.
* Building the March from inside Owlhold removed a 2.5 MB upload at the door. No frame in the March uploads terrain or passes 45,000 triangles.
* Someone followed from inside Owlhold used to give no direction. The compass now points to the way out first. This had been wrong since 0.75.
* Pictures found two faults the tests could not. The star on the slate covered a word in Story, and the rags on the yokes looked like bells. Both are fixed.
* Visibility matched full geometry in 285 frames over 22 routes. ARMv7 QEMU passed all 77 checks with 449 PASS lines.
* Three alternating runs with GPU sync on the RTX 2050 gave these medians in play. [`march`](../benchmarks/desktop/0.76-march-480.csv.gz) had a 0.265 ms median and a 0.411 ms p99. The emulation suite was still using one core. The hourly endurance run was not repeated for this release.

| Same route on both builds | 0.75 median ms | 0.76 median ms | 0.75 p99 | 0.76 p99 |
|---|---:|---:|---:|---:|
| Hunt | 0.279 | 0.281 | 0.592 | 0.614 |
| Village | 0.338 | 0.344 | 0.563 | 0.612 |
| Notices | 0.226 | 0.228 | 0.532 | 0.523 |

* The package is 19,851,764 bytes, SHA-256 `8a6ba22521da2e9f5f477e7368ec10ea2f0d134e0dd60341089c7f8858b605d0`, with 77 manifest entries. The ARM executable is `9fa1d410a01195860d26b5de84aaf32ece461232ab392c7acd6f53f0ddad2f92`.

### Physical 0.76

Original GA36-MB A23, Mali-400, 480×360 world, 640×480 output and ALSA. Idle launcher, battery at 99% and charging, 452,644 KiB available and 44.7 GiB free before transfer. `march` passed from staging and again from the installed package, on disposable profiles on the card. After the staged run only the slate's star and the rags on the yokes changed. The table shows the [installed run](../benchmarks/tekko/0.76-march-480.csv.gz).

| Phase | Frames | Median ms | p95 | p99 | Worst | Average FPS |
|---|---:|---:|---:|---:|---:|---:|
| All play | 16,444 | 18.21 | 36.23 | 36.98 | 51.78 | 44.28 |
| The Drowned March | 2,882 | 18.14 | 19.07 | 36.16 | 39.19 | 53.25 |
| Inside Owlhold | 1,162 | 18.14 | 18.96 | 27.22 | 33.26 | 54.58 |
| Bellbough | 10,707 | 18.28 | 36.26 | 37.04 | 51.78 | 41.25 |
| Menus | 1,903 | 18.18 | 36.24 | 36.96 | 41.33 | 46.60 |
| Transitions | 157 | 18.21 | 36.34 | 43.13 | 47.22 | 46.10 |

Two play frames after the first reached 50 ms, both in Bellbough while waiting on the display. The staged run had two there and one transition. The longest save was 32.0 ms. Peak RSS was 45,360 KiB and startup to first presentation 3.00 s.

`notices` ran twice on each version in the order 0.76, 0.75, 0.75, 0.76. Play averaged **51.04 and 51.10 FPS** on 0.75, **50.98 and 51.08** on 0.76.

The display check passed from staging and after installation for 15 slips, 28 plates, 27 prints and four lamps. Copies of the owner's travelers opened correctly in 0.76 on Linux and were left unchanged. All six original profile files on the handheld matched the private backup before and after installation. The 0.75 game and a verified snapshot are kept under `.pre-076`. All earlier recovery pairs and the older `crown-test` folder were left alone. Transfer files were removed, the card synced and the connection closed at the idle launcher.

These were automated runs. Human checks remain for the arrows under the boats, dots and bars at arm's length, following Dot in the dark, the sound of the bell and finding the way around the March unaided.

## 0.77 · Who Lives Along the Road

[The wardens' road](TRAVELERS_GUIDE.md#nobody-trod-on-anybody) gains six field guide pages, five sets of prints, an otter family, a second work board with ten jobs, two fish and Pollard's soup. `footprints` finishes the 39th story with 226 XP and wears the sash. `wardens` does four jobs from the new board for 45 coins and 69 XP. `odyssey` finishes all 39 stories with 2,136 XP.

* All 251 desktop checks passed on the final build, including ASan and UBSan builds and every packaged route in a new rendered process. The 75 replays cover 588,965 frames.
* Of the 73 command traces from 0.76, only `odyssey` changed. It is 6,453 frames longer. The other 72 are byte-identical.
* [A finished 0.76 traveler](../tests/fixtures/odyssey-076.hex) read the first print and grew from 1,320 to 1,328 bytes, with every page, job and coin intact. Unknown records protect the bank. [Interrupted writes](../tests/failures.c) at each stage of the lamp road recovered the step before.
* [Every job](../tests/jobs.c) from both boards was taken, finished and paid. Each kind still has an open offer for a traveler who has not set the boats yet.
* Pictures and walks found faults before release. Four ash wolves stood inside trees. Hushfins could swim out of the lens, and hide from a traveler waiting for them. The glass of a lit road lamp was dull at night. All are fixed.
* Visibility matched full geometry in 302 frames over 24 routes. ARMv7 QEMU passed all 80 checks with 466 PASS lines.
* Three alternating runs with GPU sync on the RTX 2050 gave these medians in play. [`footprints`](../benchmarks/desktop/0.77-footprints-480.csv.gz) had a 0.268 ms median and [`wardens`](../benchmarks/desktop/0.77-wardens-480.csv.gz) 0.253 ms. The hourly endurance run was not repeated for this release.

| Same route on both builds | 0.76 median ms | 0.77 median ms | 0.76 p99 | 0.77 p99 |
|---|---:|---:|---:|---:|
| Hunt | 0.279 | 0.279 | 0.615 | 0.599 |
| Village | 0.339 | 0.337 | 0.576 | 0.576 |
| Notices | 0.224 | 0.224 | 0.516 | 0.510 |

* The package is 20,411,869 bytes, SHA-256 `0bf47697ada01e4d868a8b22d15ae313d78ed89e6dfe9d1ca800f32515f099e6`, with 79 manifest entries. The ARM executable is `c73e505562a06d6421ccc2b8edf3de478867fda234799e8fc6de0b3256c5e00d`.

### Physical 0.77

Original GA36-MB A23, Mali-400, 480×360 world, 640×480 output and ALSA. Idle launcher, battery at 99% and charging, 455,180 KiB available and 44.7 GiB free before transfer. `notices`, `footprints`, `wardens` and `march` passed from staging. `notices` and `footprints` passed again from the installed package. All used disposable profiles on the card. The table shows the [installed run](../benchmarks/tekko/0.77-footprints-480.csv.gz) of `footprints`.

| Phase | Frames | Median ms | p95 | p99 | Worst | Average FPS |
|---|---:|---:|---:|---:|---:|---:|
| All play | 9,491 | 18.17 | 36.20 | 36.45 | 51.40 | 47.50 |
| Bellbough | 2,274 | 18.25 | 36.29 | 37.10 | 51.40 | 41.78 |
| Inside Owlhold | 1,731 | 18.14 | 18.83 | 26.14 | 36.05 | 54.70 |
| The Drowned March | 3,793 | 18.16 | 36.03 | 36.27 | 39.36 | 49.04 |
| Menus | 2,383 | 18.17 | 36.27 | 37.24 | 49.52 | 46.89 |
| Transitions | 205 | 18.25 | 36.31 | 44.50 | 47.37 | 43.90 |

[`wardens`](../benchmarks/tekko/0.77-wardens-480.csv.gz) averaged **45.61 FPS** in play. Play frames of 50 ms or more came to 2 in the installed `footprints`, 1 in `wardens` and 1 in `march`. The longest save was 64.1 ms, at a door in `notices`, where that frame took 74.1 ms. Peak RSS was 46,096 KiB.

[`march`](../benchmarks/tekko/0.77-march-480.csv.gz) used the same commands as in 0.76, so the new animals could be compared fairly. The Drowned March averaged **53.21 FPS** against 53.25 and all play **44.20** against 44.28. `notices` averaged 51.04 from staging and 51.08 installed, against 50.98 and 51.08 on 0.76.

The display check passed from staging and after installation for 25 slips, ten print questions, 34 plates, 28 prints and four lamps. A copy of the owner's traveler opened in 0.77 on Linux and was left unchanged. All six original profile files on the handheld matched the private backup before and after installation. The 0.76 game and a verified snapshot are kept under `.pre-077`. All earlier recovery pairs and the older `crown-test` folder were left alone. Transfer files were removed, the card synced and the connection closed at the idle launcher.

These were automated runs. Human checks remain for telling old prints from new ones, the loudness of the small animals, reading the notes at arm's length and finding the second board unaided.

### 0.76 on the second and third units

Both are GA36-MB units with the same screen and memory. Each was checked idle, backed up, tested from staging and tested again after installation of the [0.76 package](#physical-076). Every original profile file matched its private backup afterwards.

| Unit | Came from | Notices FPS | Bounties FPS | March FPS | Peak RSS KiB | Recovery pairs kept |
|---|---|---:|---:|---:|---:|---|
| Second | 0.68 | 51.11 | 40.59 | verified | 44,004 | `.pre-068`, `.pre-076` |
| Third | 0.73 | 51.11 | 40.59 | 44.31 | 45,704 | `.pre-073`, `.pre-076` |

## 0.78 · The Keeper Under the Water

[Joss's ferry](TRAVELERS_GUIDE.md#the-keeper-under-the-water) goes down to the Drowned Choir and the River Warden, with three puzzles and a lasting choice. [The Low Crypt](TRAVELERS_GUIDE.md#the-low-crypt) is the first signed danger zone. `keeper` sends the bell home without a weapon for 226 XP. `riverjobs` lets it stay and does three jobs for 39 coins. `lowcrypt` clears the crypt with a sword for 326 XP and 97 coins. `odyssey` finishes all 40 stories with 2,226 XP.

* The game suite printed 487 PASS lines on the plain build and 487 under ASan and UBSan. The picture suite printed 87. Asset, conversation, sound, pose and storage-failure checks passed as well.
* Every packaged route was replayed in a new rendered process. The 78 replays cover 690,799 frames.
* Of the 75 command traces also in 0.77, only `odyssey` changed. The other 74 are byte-identical.
* [A finished 0.77 traveler](../tests/fixtures/odyssey-077.hex) closed the first water door and grew from 1,352 to 1,360 bytes, with every page, job and coin intact. Unknown records protect the bank. [Interrupted writes](../tests/failures.c) in the choir and the crypt recovered the step before.
* The story gives the same next step for every valid crypt history, including none. Nothing hostile crossed the brass line in the tests.
* Pictures and walks found faults before release. The crypt stood empty when entered by its door. A job pointed upstairs from the choir and its otter was invisible. A snail could be studied through a column. The captain was taller than his ceiling. The ARM compiler caught a missing declaration. All are fixed.
* Visibility matched full geometry in 320 frames over 27 routes. ARMv7 QEMU passed with 491 PASS lines.
* Three alternating runs with GPU sync on the RTX 2050 gave these medians in play. [`keeper`](../benchmarks/desktop/0.78-keeper-480.csv.gz) had a 0.250 ms median and [`lowcrypt`](../benchmarks/desktop/0.78-lowcrypt-480.csv.gz) 0.252 ms. The hourly endurance run was not repeated for this release.

| Same route on both builds | 0.77 median ms | 0.78 median ms | 0.77 p99 | 0.78 p99 |
|---|---:|---:|---:|---:|
| Hunt | 0.279 | 0.277 | 0.599 | 0.598 |
| Village | 0.338 | 0.341 | 0.584 | 0.586 |
| Notices | 0.226 | 0.227 | 0.515 | 0.516 |

* The package is 21,890,397 bytes, SHA-256 `96bf09601ac4cfc3c880f75951b51b94bb47c5484f344a82805ee0cd6142f203`, with 82 manifest entries. The ARM executable is `6196f10931993bb5b0deea8a2a651eb6c4f591b053a89278d530d45945d678db`.

### Physical 0.78

Original GA36-MB A23, Mali-400, 480×360 world, 640×480 output and ALSA. Idle launcher, battery at 99% and charging, 449,844 KiB available and 44.6 GiB free before transfer. Everything ran on disposable profiles, first from a staging folder and again from the installed package.

This release used short runs on the handheld. A 1,783-frame recording starts from a saved traveler beside the low door, walks the choir, meets all six crypt foes and Undertow, opens both chests and returns. It ended both times with the expected 326 XP and 97 coins. The table shows the [installed run](../benchmarks/tekko/0.78-crypt-480.csv.gz). The full `keeper`, `lowcrypt`, `riverjobs` and `march` journeys were replayed on Linux and in ARM emulation, not on the handheld.

| Phase | Frames | Median ms | p95 | p99 | Worst | Average FPS |
|---|---:|---:|---:|---:|---:|---:|
| All play | 1,489 | 18.14 | 18.26 | 19.09 | 24.52 | 55.13 |
| The Drowned Choir | 357 | 18.14 | 18.27 | 19.14 | 19.68 | 55.11 |
| Fighting in the Low Crypt | 1,132 | 18.14 | 18.26 | 19.09 | 24.52 | 55.13 |
| Menus | 264 | 18.14 | 18.29 | 19.04 | 21.69 | 55.12 |
| Transitions | 29 | 18.17 | 32.43 | 35.76 | 35.76 | 51.70 |

The crypt averaged **55.13 FPS** and the choir **55.11**. No play frame reached 50 ms in either run. `notices`, unchanged since 0.77, averaged 51.06 from staging and 51.07 installed, against 51.04 and 51.08. The longest save was 26.6 ms. Peak RSS was 44,612 KiB.

The display check passed from staging and after installation for 30 slips, ten print questions, 40 plates, 30 prints and four lamps. All six original profile files on the handheld matched the private backup before and after installation. The 0.77 game and a verified snapshot are kept under `.pre-078`. All earlier recovery pairs and the older `crown-test` folder were left alone. Transfer files were removed, the card synced and the connection closed at the idle launcher.

These were automated runs. Human checks remain for reading the water doors, a raised shield and the brass line, the difficulty of Undertow for a young player, and the two bells by ear.

## 0.79 · A Fair Fight

Every fight changed a little and two things are new. [Frost](TRAVELERS_GUIDE.md#say-please-to-the-water) is the first taught school of magic and [Briar Edge](TRAVELERS_GUIDE.md#briar-edge) the second signed danger zone. `briar` learns the spell, crosses both rows of ice and clears the wood for 241 XP and 159 coins.

* The game suite printed 506 PASS lines on the plain build and 506 under ASan and UBSan. On ARMv7 under QEMU every route, all eight groups of unit checks, save migration and the sound check passed. The parts now run side by side. The picture suite printed 88. Asset, conversation, sound, pose and storage-failure checks passed as well.
* Every packaged route was replayed in a new process. The 79 replays cover 715,386 frames.
* Of the 78 command traces also in 0.78, 69 are byte-identical. `crossing`, `keeper`, `kestrel`, `lowcrypt`, `odyssey`, `riverjobs`, `spar`, `wardens` and `wolfpack` were recorded again because their fights now take turns.
* [A finished 0.78 traveler](../tests/fixtures/odyssey-078.hex) learned Frost and grew from 1,368 to 1,376 bytes, with every page, job and coin intact. Unknown records protect the bank. [Interrupted writes](../tests/failures.c) at the tub, on the ice and in the wood recovered the step before.
* The story gives the same next step for every valid history of Briar Edge, including none. Nothing hostile crossed the gold line in three difficulties, and nothing thrown from the safe side reached past it.
* Pictures and tests found faults before release. The spell reopened a sign instead of freezing the tub. The wood was too dark at night. Directions inside it pointed off the map. A foe could be hit, slowed or cracked from behind the safe line. The spell filled the small stage in the move guide. All are fixed.
* Visibility matched full geometry in 335 frames over 28 routes.
* Three alternating runs with GPU sync on the RTX 2050 gave these medians in play. A single run of [`briar`](../benchmarks/desktop/0.79-briar-480.csv.gz) had a 0.262 ms median and 0.236 ms inside the wood. The hourly endurance run was not repeated for this release.

| Same route on both builds | 0.78 median ms | 0.79 median ms | 0.78 p99 | 0.79 p99 |
|---|---:|---:|---:|---:|
| Hunt | 0.276 | 0.279 | 0.636 | 0.604 |
| Village | 0.338 | 0.338 | 0.575 | 0.570 |

* The package is 22,299,095 bytes, SHA-256 `8100f308813908433945a10c9da018ef078b419992017eba07e6d7516551044c`, with 83 manifest entries. The ARM executable is `0ba13a45f0a101750b310d2756f9a5c666922168bb586066655b2cab6b043cc5`.

### Physical 0.79

Original GA36-MB A23, Mali-400, 480×360 world, 640×480 output and ALSA. Idle launcher, battery at 100% and charging, 450,632 KiB available and 44.5 GiB free before transfer. Everything ran on disposable profiles, first from a staging folder and again from the installed package.

A 2,192-frame recording starts from a saved traveler at the lamp post. It stands behind a shield among four straw wardens, a hedgeback and two gloamcaps, beats them, then fights Old Hedge and his helpers. This is the heaviest fight in the game so far. It ended both times with the expected 2,311 XP and 98 coins. The table shows the [installed run](../benchmarks/tekko/0.79-briar-480.csv.gz). The full `briar` journey was replayed on Linux and in ARM emulation, not on the handheld.

| Phase | Frames | Median ms | p95 | p99 | Worst | Average FPS |
|---|---:|---:|---:|---:|---:|---:|
| Fighting at Briar Edge | 2,143 | 18.14 | 18.29 | 19.09 | 29.39 | 55.10 |
| Menus | 41 | 18.15 | 18.33 | 19.08 | 19.08 | 55.12 |
| Transitions | 7 | 18.14 | 48.19 | 48.19 | 48.19 | 42.89 |

The fight averaged **55.10 FPS** and no frame reached 50 ms. `notices`, unchanged since 0.77, averaged 51.09 from staging and 51.08 installed, against 51.07 in 0.78. The longest save was 15.2 ms. Peak RSS was 44,772 KiB.

The display check passed from staging and after installation for 33 slips, ten print questions, 44 plates, 32 prints and four lamps. All six original profile files on the handheld matched the private backup before and after installation. Copies of them read the same in all 179 fields in 0.78 and 0.79, from either bank. The 0.78 game and a verified snapshot are kept under `.pre-079`. All earlier recovery pairs were left alone. Transfer files were removed, the card synced and the connection closed at the idle launcher.

These were automated runs. Human checks remain for switching foes in a crowd, reading **Heavy!** and the gold line, the difficulty of Old Hedge for a young player and the sound of Frost.

## 0.80 · The Nightwardens

[The Nightwardens](TRAVELERS_GUIDE.md#the-nightwardens) adds two areas, five new kinds of opponent, four ranks, a rival and a boss who ends in a conversation. `thorncourt` reads the hunt book, settles all three quarries, tells the king he can stop and comes home a Warden Captain with 529 XP and 416 coins.

* All 78 routes and 40 groups of unit checks passed on the plain build, under ASan and UBSan, and on ARMv7 under QEMU. So did the full campaign, save migration and the two short extra routes. The sound check passed on all three. The picture suite printed 89 PASS lines. Asset, conversation, pose and storage-failure checks passed as well.
* Every packaged route was replayed in a new process. The 80 replays cover 744,724 frames.
* Of the 79 command traces also in 0.79, 78 are byte-identical. Only `briar` was recorded again.
* [A finished 0.79 traveler](../tests/fixtures/odyssey-079.hex), made by the released 0.79 code, walked on into the Thornwild and met Thistle. The save grew from 1,384 to 1,400 bytes with every page, job and coin intact. Unknown records protect the bank. [Interrupted writes](../tests/failures.c) through all three hunts and every step of the court recovered the step before.
* Every combination of the 22 facts about the wood was tried. The impossible ones are refused, and in a regular sample of the rest no quest changed.
* Pictures and tests found faults before release. Reading a sign could steal the A button in a fight. Long Tom's rake reached past the edge of what the camera keeps. The words on the wood's map ran over the plan. Two job slips were too wide. The arrow in the court pointed at the exit during the fight. All are fixed.
* Visibility matched full geometry in all 29 routes it compares.
* Three alternating runs with GPU sync on the RTX 2050 gave these medians in play. A single run of [`thorncourt`](../benchmarks/desktop/0.80-thorncourt-480.csv.gz) had a 0.263 ms median, with 0.239 ms in the wood and 0.210 ms in the court. The hourly endurance run was not repeated for this release.

| Same route on both builds | 0.79 median ms | 0.80 median ms | 0.79 p99 | 0.80 p99 |
|---|---:|---:|---:|---:|
| Hunt | 0.280 | 0.281 | 0.591 | 0.594 |
| Village | 0.341 | 0.342 | 0.566 | 0.576 |

* The package is 22,717,882 bytes, SHA-256 `3ea8f4392cef7b23610f82e58e6bfa64c3baf0c15c6818c6a89aded06c539071`, with 84 manifest entries. The ARM executable is `20abeb27e1ca6893c71d57950dab28d0a232dcdb7acf030abc7464e21a90c65d`.

### Physical 0.80

Original GA36-MB A23, Mali-400, 480×360 world, 640×480 output and ALSA. Idle launcher, battery at 100% and discharging, 450,668 KiB available and 44.5 GiB free before transfer. Everything ran on disposable profiles, first from a staging folder and again from the installed package.

A 2,060-frame recording starts from a saved Thorn Warden at the lamp in the court. It cuts all three cords, beats the king, says the word, then goes out through the wood past the mere to the camp and talks to Thistle. It ended both times with the expected 2,587 XP and 251 coins. The table shows the [installed run](../benchmarks/tekko/0.80-thorncourt-480.csv.gz). The three hunts and the full `thorncourt` journey were replayed on Linux and in ARM emulation, not on the handheld.

| Phase | Frames | Median ms | p95 | p99 | Worst | Average FPS |
|---|---:|---:|---:|---:|---:|---:|
| The Thorn Court | 908 | 18.14 | 18.29 | 19.02 | 26.13 | 55.13 |
| The Thornwild | 1,099 | 18.14 | 18.32 | 19.06 | 23.15 | 55.13 |
| Menus | 44 | 18.13 | 18.25 | 19.14 | 19.14 | 55.18 |
| Transitions | 8 | 19.00 | 46.83 | 46.83 | 46.83 | 40.10 |

No frame reached 50 ms in play. `notices`, unchanged since 0.77, averaged 51.04 on the installed game, against 51.08 in 0.79. The longest save was 13.3 ms. Peak RSS was 44,636 KiB.

The display check passed from staging and after installation for 36 slips, ten print questions, 48 plates, 33 prints and four lamps. All six original profile files on the handheld matched the private backup before and after installation. Copies of them read the same in all 181 fields in 0.79 and 0.80, from either bank. The 0.79 game and a verified snapshot are kept under `.pre-080`. All earlier recovery pairs were left alone. Transfer files were removed, the card synced and the connection closed at the idle launcher.

These were automated runs. Human checks remain for reading signs in order, the double jump at Lampwick, the gap in the king's thorns, the difficulty of both for a young player and the new music by ear.

## 0.81 · An Inn of Your Own

[The inn](TRAVELERS_GUIDE.md#an-inn-of-your-own) adds a house to buy, five repairs, a ledger, two people to hire, six visiting friends and an optional cellar. `roadhouse` buys it, mends all of it, hires both, settles the Big Copper and ends outside a finished inn with 481 XP and 190 coins.

* All 79 routes and 41 groups of unit checks passed on the plain build, under ASan and UBSan, and on ARMv7 under QEMU. So did the full campaign and save migration. The sound check passed. The picture suite printed 90 PASS lines. Asset, conversation, pose and storage-failure checks passed as well.
* Every packaged route was replayed in a new process. The 81 replays cover 776,707 frames.
* **All 80 command traces also in 0.80 are byte-identical.** Nothing that was there before plays any differently.
* [A finished 0.80 traveler](../tests/fixtures/odyssey-080.hex), made by the released 0.80 code, had saved on the grass where the house now stands. They opened beside it on clear ground, looked round for nothing and kept every page, job and coin. The save grew from 1,400 to 1,416 bytes. More than 1,200 standing places on the plot were tried.
* 10,088 histories of one inn were tried. Separate checks cover staying away, sleeping over and a full purse. None ran into debt or lost a coin. [Interrupted writes](../tests/failures.c) at the key, every repair, the hiring, the till and the copper recovered the step before, with coins and property always together. Unknown records and impossible inns protect the bank.
* [Earnings were measured](CONTENT.md#what-a-traveler-earns) before the price was chosen. A check works out the price in calm jobs and fails if it passes twelve.
* Tests and pictures found faults before release. Sleeping over and over could have grown tea and flowers to sell. A sword could reach a pot from behind the gold line. A patch of flowers grew through the sale board. A potling sank into the floor as it crouched. One job slip was too wide. All are fixed.
* Visibility matched full geometry in all 30 routes it compares.
* Three alternating runs with GPU sync on the RTX 2050 gave these medians in play. A single run of [`roadhouse`](../benchmarks/desktop/0.81-roadhouse-480.csv.gz) had a 0.270 ms median, with 0.249 ms in the inn and 0.205 ms in the cellar. The hourly endurance run was not repeated for this release.

| Same route on both builds | 0.80 median ms | 0.81 median ms | 0.80 p99 | 0.81 p99 |
|---|---:|---:|---:|---:|
| Hunt | 0.286 | 0.282 | 0.597 | 0.602 |
| Village | 0.343 | 0.341 | 0.571 | 0.575 |

* The package is 23,139,672 bytes, SHA-256 `4107c9dba3aefd65f68fbaa5092f6da698bb6ea4898e6819eb9250df92022ed5`, with 85 manifest entries. The ARM executable is `73663b186398f1bcb42ceda52ca6fa71abd7dcb2546a6e145419b19ec7f0db0d`.

### Physical 0.81

Original GA36-MB A23, Mali-400, 480×360 world, 640×480 output and ALSA. Idle launcher, battery at 100% and discharging, 451,444 KiB available and 44.4 GiB free before transfer. Everything ran on disposable profiles, first from a staging folder and again from the installed package.

A 1,117-frame recording starts outside an inn with four things mended. It goes in to a full room, talks to a guest, clears the cellar and the Big Copper, opens the last cask, reads the ledger and digs the garden. It ended both times with the expected 543 XP and 252 coins. The table shows the [installed run](../benchmarks/tekko/0.81-roadhouse-480.csv.gz). Buying the inn and the other four repairs were replayed on Linux and in ARM emulation, not on the handheld.

| Phase | Frames | Median ms | p95 | p99 | Worst | Average FPS |
|---|---:|---:|---:|---:|---:|---:|
| The inn | 325 | 18.14 | 18.41 | 19.42 | 34.44 | 54.80 |
| The cellar | 434 | 18.14 | 18.30 | 19.07 | 19.20 | 55.14 |
| Bellwater, by the inn | 298 | 18.15 | 36.10 | 36.39 | 37.22 | 50.85 |
| Menus | 42 | 18.14 | 18.28 | 20.68 | 20.68 | 54.97 |
| Transitions | 17 | 18.13 | 36.20 | 36.20 | 36.20 | 49.47 |

No frame reached 50 ms in play. `notices`, unchanged since 0.77, averaged 51.05 on the installed game, against 51.04 in 0.80. The longest save was 17.3 ms. Peak RSS was 45,128 KiB.

The display check passed from staging and after installation for 39 slips, ten print questions, 51 plates, 35 prints and four lamps. All six original profile files on the handheld matched the private backup before and after installation. Copies of them read the same in all 183 fields in 0.80 and 0.81, from either bank. The 0.80 game and a verified snapshot are kept under `.pre-081`. All earlier recovery pairs were left alone. Transfer files were removed, the card synced and the connection closed at the idle launcher.

These were automated runs. Human checks remain for finding the sale board, reading the ledger at arm's length, the lid's two lanes for a young player and Fig's tune by ear.

## 0.82 · Emberfall

[A Splinter in the Mountain](TRAVELERS_GUIDE.md#a-splinter-in-the-mountain) adds story 41, a town, a mine, three puzzles and an optional signed dungeon. `emberfall` learns Frost, plays the whole chapter, settles everything in the old workings and ends beside the seated Colossus with 449 XP and 144 coins.

* All 80 routes and 42 groups of unit checks passed on the plain build, under ASan and UBSan, and on ARMv7 under QEMU. So did the campaign, now 41 stories long, and save migration. The sound check passed on both. The picture suite printed 91 PASS lines. Asset, conversation, pose and storage-failure checks passed as well.
* Every packaged route was replayed in a new process. The 82 replays cover 823,777 frames.
* **All 81 older command traces were recorded on 0.81 and 0.82.** Every one is byte-identical except `odyssey`, which goes on to the new chapter. The [wider tables and traits](ARCHITECTURE.md#room-for-the-rest-of-the-road) changed no fight.
* [A finished 0.81 traveler](../tests/fixtures/odyssey-081.hex), made by the released 0.81 code, was asleep on the path where the door now stands. They woke beside it on clear ground, went in to get warm and kept every page, job and coin. The save grew from 1,408 to 1,424 bytes.
* Every board of both puzzles was solved from every state a player can reach. Five breaths were pulled in all three modes with a wrong press every few ticks, and nobody was hurt.
* 20,480 combinations of the new record were compared with an independent rule. 383 are fair and the rest are refused.
* The Colossus was also beaten by a simple test player with no Frost. It finished with 4 health, so the Colossus now hits less hard, rests longer and tires sooner. The same player then finished with 25.
* Tests and pictures found faults before release. **The stool could be placed in the cottage and not seen.** Trees hid the door. Thin cracks showed in the cavern walls. Two of the opponents stood slightly in the floor. A warning and a caption were too wide. All are fixed, and every piece of furniture is now checked in every place it can go.
* Visibility matched full geometry in all 31 routes it compares.
* Three alternating runs with GPU sync on the RTX 2050 gave these medians in play. A single run of [`emberfall`](../benchmarks/desktop/0.82-emberfall-480.csv.gz) had a 0.258 ms median, with 0.218 ms in the town, 0.199 ms in the mine and 0.228 ms in the workings. The hourly endurance run was not repeated for this release.

| Same route on both builds | 0.81 median ms | 0.82 median ms | 0.81 p99 | 0.82 p99 |
|---|---:|---:|---:|---:|
| Hunt | 0.281 | 0.282 | 0.597 | 0.604 |
| Village | 0.339 | 0.340 | 0.562 | 0.551 |

* The package is 23,923,048 bytes, SHA-256 `6caf070e315c78ecdbe365e435b11ee12c0e01bbd50e60907d88b121b5aaf68b`, with 86 manifest entries. The ARM executable is `643939686187f0d109e1ca416228ff9552c56af72e6865a2db13bc85d2a440d4`.

### Physical 0.82

Original GA36-MB A23, Mali-400, 480×360 world, 640×480 output and ALSA. Idle launcher, battery at 100% and charging, 439 MiB available and 44.3 GiB free before transfer. Both runs used the verified package in its staging folder and a disposable profile. The same files were then moved into place and their checksums verified. The recording was not repeated after installation.

A 2,314-frame recording starts in the snow outside the door. It goes through the town, down the lift and over the bridge, pulls the splinter out, returns to Ondra, then settles a Clinker and the Ashen Colossus. It ended with the expected 2,500 XP and 95 coins. The two board puzzles were replayed on Linux and in ARM emulation, not on the handheld.

| Phase | Frames | Median ms | p95 | p99 | Worst | Average FPS |
|---|---:|---:|---:|---:|---:|---:|
| White Spine, by the door | 40 | 18.14 | 19.30 | 36.10 | 36.10 | 53.74 |
| Emberfall | 302 | 18.14 | 18.29 | 19.04 | 19.10 | 55.13 |
| The Listening Mine | 254 | 18.14 | 18.33 | 19.05 | 19.11 | 55.13 |
| The old workings | 1,084 | 18.14 | 18.30 | 19.06 | 35.85 | 55.08 |
| Menus and the slow pull | 621 | 18.14 | 18.28 | 19.07 | 21.03 | 55.13 |
| Transitions | 12 | 18.14 | 50.26 | 50.26 | 50.26 | 47.28 |

No frame reached 50 ms in play. One transition took 50.3 ms. The longest save was 2.5 ms. Peak RSS was 45,628 KiB.

The display check passed for 42 slips, ten print questions, 55 plates, 38 prints and four lamps. All six original profile files on the handheld matched the private backup before and after installation. Copies of them read the same in all 186 fields in 0.81 and 0.82, from either bank. The 0.81 game and a verified snapshot are kept under `.pre-082`. All 39 earlier recovery pairs were left alone. Transfer files were removed, the card synced and the connection closed at the idle launcher.

These were automated runs. Human checks remain for finding the door in the snow, reading the scales at arm's length, the timing of the slow pull, the difficulty of the Colossus for a young player and both new tunes by ear.

## 0.83 · Somebody Singing Low

[Somebody Singing Low](TRAVELERS_GUIDE.md#somebody-singing-low) adds story 42, a town, a second school of magic, two puzzles, a song and an optional signed dungeon. `underdeep` plays the whole chapter, settles everything in the unlit rooms, goes back up for the find in the mine and ends with 559 XP and 184 coins.

* All 81 routes and 43 groups of unit checks passed on the plain build, under ASan and UBSan, and on ARMv7 under QEMU. So did the campaign, now 42 stories long, and save migration. The sound check passed on both. The picture suite printed 92 PASS lines. Asset, conversation, pose and storage-failure checks passed as well.
* Every packaged route was replayed in a new process. The 83 replays cover 872,851 frames.
* **All 80 routes that existed in 0.82 were recorded on both builds.** Seventy-six are byte-identical, and so is the two-part `adventure`. `odyssey` goes on to the new chapter. `spar`, `kestrel` and `crossing` page through the list of practice lines, which now has Glow in it, so they press Right once more.
* [A finished 0.82 traveler](../tests/fixtures/odyssey-082.hex), made by the released 0.82 code, was asleep in the mine where the round lid now is. They woke beside it on clear ground, knocked and kept every page, job and coin. The save grew from 1,400 to 1,408 bytes.
* Every stack of pans and every patch of lake was solved from every state a player can reach. The song was sung nine ways, by a player who never lets go, one who never hums and others in between, and it always ends with one gold eye.
* 20,480 combinations of the new record were compared with an independent rule. 345 are fair and the rest are refused.
* Tests and pictures found faults before release. Glow did nothing in a peaceful room. The Big Dim's hem sank through the floor. The words on one work slip were too wide. The goal marker sat on the traveler's nose up close. All are fixed.
* Visibility matched full geometry in all 32 routes it compares.
* Three alternating runs with GPU sync on the RTX 2050 gave these medians in play. A single run of [`underdeep`](../benchmarks/desktop/0.83-underdeep-480.csv.gz) had a 0.261 ms median, with 0.225 ms in Hushwater, 0.234 ms at the Pillow and 0.276 ms in the unlit rooms. The hourly endurance run was not repeated for this release.

| Same route on both builds | 0.82 median ms | 0.83 median ms | 0.82 p99 | 0.83 p99 |
|---|---:|---:|---:|---:|
| Hunt | 0.282 | 0.286 | 0.610 | 0.595 |
| Village | 0.340 | 0.342 | 0.559 | 0.559 |

* The package is 24,619,023 bytes, SHA-256 `7d5fdc4e10a80ba8d426f04cd8055d6b576651b92437ee1f2b260496c70e71d8`, with 87 manifest entries. The ARM executable is `2328d93611eda0a3b139b3697550f78b2897e9295605093efcba8c879d3ca554`.

### Physical 0.83

Original GA36-MB A23, Mali-400, 480×360 world, 640×480 output and ALSA. Idle launcher, battery at 100% and charging, 440 MiB available and 44.2 GiB free before transfer. Both runs used the verified package in its staging folder and a disposable profile. The same files were then moved into place and their checksums verified. The recording was not repeated after installation.

A 2,190-frame recording starts in Hushwater. It wakes the lake, reads the letters, sings all five lines at the Pillow, then goes past the red sign to settle a Dimling, a Snuffer and the Big Dim. It ended with the expected 2,414 XP and 106 coins. The pans were replayed on Linux and in ARM emulation, not on the handheld.

| Phase | Frames | Median ms | p95 | p99 | Worst | Average FPS |
|---|---:|---:|---:|---:|---:|---:|
| Hushwater | 330 | 18.14 | 18.32 | 19.12 | 25.50 | 55.12 |
| The Pillow | 224 | 18.14 | 18.26 | 18.99 | 19.01 | 55.15 |
| The unlit rooms | 559 | 18.14 | 18.31 | 19.06 | 19.63 | 55.13 |
| Menus, the lake and the song | 1,057 | 18.14 | 18.30 | 19.08 | 36.11 | 55.03 |
| Transitions | 19 | 18.18 | 36.49 | 36.49 | 36.49 | 49.59 |

No frame reached 50 ms anywhere. The longest save was 2.8 ms. Peak RSS was 46,104 KiB.

The display check passed for 45 slips, ten print questions, 59 plates, 41 prints and four lamps. All six original profile files on the handheld matched the private backup before and after installation. Copies of them read the same in all 187 fields in 0.82 and 0.83, from either bank. The 0.82 game and a verified snapshot are kept under `.pre-083`. All 40 earlier recovery pairs were left alone. Transfer files were removed, the card synced and the connection closed at the idle launcher.

These were automated runs. Human checks remain for finding the lid, humming with the breath, how dark the unlit rooms look in daylight, telling the real Big Dim apart and both new tunes by ear.

## 0.84 · Whose Chair Is It?

[Whose Chair Is It?](TRAVELERS_GUIDE.md#whose-chair-is-it) adds story 43, a beach with a tide that turns, two small places beyond it, a mirror puzzle in the room itself and an optional signed dungeon. `glasscoast` plays the whole chapter, settles everything in the looking rooms and ends back on the beach with 669 XP and 189 coins.

* All 82 routes and 44 groups of unit checks passed on the plain build and under ASan and UBSan. So did the campaign, now 43 stories long. Save migration passed on Linux and on ARMv7 under QEMU. Under QEMU we also played `glasscoast`, `underdeep`, `emberfall` and `briar`, ran four groups of checks, and ran the sound check. The other routes were not repeated there for this release. The picture suite printed 93 PASS lines. Asset, conversation, pose and storage-failure checks passed as well.
* Every packaged route was replayed in a new process. The 84 replays cover 925,673 frames.
* **All 81 routes that existed in 0.83 were recorded on both builds.** Eighty are byte-identical, and so is the opening `start` recording. `odyssey` goes on to the new chapter.
* [A finished 0.83 traveler](../tests/fixtures/odyssey-083.hex), made by the released 0.83 code, was asleep beside the gap in the Pillow. They climbed out and kept every page, job and coin. The save grew from 1,432 to 1,440 bytes.
* Travelers pushed at the edge of the sea from 96 starting points, on both shores and in both tides. Nobody got in and nobody was stranded. Every place on the beach can be reached with the tide in or out.
* All 512 ways to point the mirrors were tried. One lights the window. Each mirror can be turned in any order.
* 36,864 combinations of the new record were compared with an independent rule. 564 are fair and the rest are refused.
* Tests, pictures and reading aloud found faults before release. The Bottlers froze in the middle of a slide, because their name was missing from one list. Three cliffs leaned over the beach. The telescope faced the wrong way. The mirrors began almost solved. The Tall Mirror's arm could dip through the floor. Two lines of text were reworded. All are fixed. A new check makes every charging foe finish a run.
* Visibility matched full geometry in all 33 routes it compares.
* Three alternating runs with GPU sync on the RTX 2050 gave these medians in play. A single run of [`glasscoast`](../benchmarks/desktop/0.84-glasscoast-480.csv.gz) had a 0.256 ms median, with 0.237 ms on the beach, 0.186 ms in the caves, 0.184 ms in the observatory and 0.253 ms in the looking rooms. Two lines of text changed after these runs. The hourly endurance run was not repeated for this release.

| Same route on both builds | 0.83 median ms | 0.84 median ms | 0.83 p99 | 0.84 p99 |
|---|---:|---:|---:|---:|
| Hunt | 0.283 | 0.284 | 0.619 | 0.593 |
| Village | 0.342 | 0.345 | 0.579 | 0.585 |

* The package is 25348647 bytes, SHA-256 `85c524b307ec26bb2f9fba70e056f8edee4ca0d1a1a3c7cf576cc6739e29517a`, with 88 manifest entries. The ARM executable is `048550a3c9ba8b346d49ee2ef2e85f98436e07f03675cb18937dd967d6174741`.

### Physical 0.84

Original GA36-MB A23, Mali-400, 480×360 world, 640×480 output and ALSA. Idle launcher, battery at 100% and charging, 440 MiB available and 44.1 GiB free before installation. Both runs used the verified package in its staging folder and a disposable profile. The same files were then moved into place and their checksums verified. The recording was not repeated after installation.

A 1,610-frame recording starts on the beach. It takes the raft, looks through the telescope, mends the window, turns all three mirrors, sees the picture, changes the tide three times, walks the caves and goes past the red sign to settle a Bottler and the Tall Mirror. It ended with the expected 2,520 XP and 110 coins. The gull, the net and the rock pool were replayed on Linux and in ARM emulation, not on the handheld.

| Phase | Frames | Median ms | p95 | p99 | Worst | Average FPS |
|---|---:|---:|---:|---:|---:|---:|
| The beach and the island | 546 | 18.14 | 18.34 | 19.11 | 19.82 | 55.12 |
| The tide caves | 201 | 18.14 | 18.29 | 19.03 | 19.29 | 55.13 |
| The observatory | 441 | 18.14 | 18.29 | 19.04 | 24.58 | 55.10 |
| The looking rooms | 339 | 18.14 | 18.31 | 19.05 | 19.12 | 55.13 |
| Menus | 63 | 18.13 | 18.24 | 19.12 | 19.12 | 55.14 |
| Transitions | 19 | 18.15 | 51.88 | 51.88 | 51.88 | 46.13 |

No frame in play reached 50 ms. One did behind the fade between two places, at 51.9 ms. The longest save was 2.5 ms. Peak RSS was 46,264 KiB.

The display check passed for 48 slips, ten print questions, 63 plates, 44 prints and four lamps. All six original profile files on the handheld matched the private backup before and after installation. Copies of them read the same in all 188 fields in 0.83 and 0.84, from either bank. The 0.83 game and a verified snapshot are kept under `.pre-084`. All 41 earlier recovery pairs were left alone. Transfer files were removed, the card synced and the connection closed at the idle launcher.

These were automated runs. Human checks remain for finding the shell, sitting still for the gull, following the beam, spotting when a Bottler takes a bow and both new tunes by ear.

## 0.85 · Letter Forty-Two

[Letter Forty-Two](TRAVELERS_GUIDE.md#letter-forty-two) adds story 44, a city under a lid, a palace hall, a loft with a ring puzzle and an optional signed armory. `kingsrest` plays the whole chapter, settles everything in the armory and ends back in the square with 787 XP and 206 coins.

* All 83 routes and 45 groups of unit checks passed on the plain build and under ASan and UBSan. So did the campaign, now 44 stories long. Save migration passed on Linux and on ARMv7 under QEMU. Under QEMU we also played `kingsrest` and `glasscoast`, ran three groups of checks, and ran the sound check. The other routes were not repeated there for this release. The picture suite printed 94 PASS lines. Asset, conversation, pose and storage-failure checks passed as well.
* Every packaged route was replayed in a new process. The 85 replays cover 981,935 frames.
* **All 82 routes that existed in 0.84 were recorded on both builds.** Eighty-one are byte-identical, and so is the opening `start` recording. `odyssey` goes on to the new chapter.
* [A finished 0.84 traveler](../tests/fixtures/odyssey-084.hex), made by the released 0.84 code, was asleep on the beach. They took the big raft and kept every page, job and coin. The save grew from 1,456 to 1,464 bytes.
* All 512 ways the three rings can sit were tried. Working from the big ring inwards always ends, and one position lets the sun in. From the start it takes six turns, and any order of handles gets there.
* 69,632 combinations of the new record were compared with an independent rule. 355 are fair and the rest are refused.
* Directions were asked for 364 times, at every step, in every place and in both tides. Every door from the Pillow to the armory was walked in both directions.
* The Empty Armor was settled by standing still on all three combat settings. It also answers a swing, a shot and a spell with the same.
* Tests and pictures found faults before release. The honeycomb job paid more than honeycombs cost, so it could have made money for nothing. One job goal was too wide for its slip. The tin guard's boots dipped through the floor as it folded up. Beams of sun looked like pillars. The cape's description ran off its page. The traveler stood in front of the clerk, the five marks, the clock and the small chair, so each now has its own camera. All are fixed.
* Visibility matched full geometry in all 34 routes it compares.
* Three alternating runs with GPU sync on the RTX 2050 gave these medians in play. A single run of [`kingsrest`](../benchmarks/desktop/0.85-kingsrest-480.csv.gz) had a 0.251 ms median, with 0.228 ms in the city, 0.202 ms in the hall, 0.199 ms in the loft and 0.232 ms in the armory. The hourly endurance run was not repeated for this release.

| Same route on both builds | 0.84 median ms | 0.85 median ms | 0.84 p99 | 0.85 p99 |
|---|---:|---:|---:|---:|
| Hunt | 0.285 | 0.286 | 0.603 | 0.596 |
| Village | 0.341 | 0.344 | 0.566 | 0.557 |

* The package is 26085417 bytes, SHA-256 `2d3adfc92100ed4d477089401a8719e73a099bbf52b2608cbadfa35e599f0354`, with 89 manifest entries. The ARM executable is `a8ac27f03134f96b0f5222d9d788bfcca398c9e4341537855dd19e0d50737906`.

### Physical 0.85

Original GA36-MB A23, Mali-400, 480×360 world, 640×480 output and ALSA. Idle launcher, battery at 100% and charging, 440 MiB available and 44.1 GiB free before installation. Both runs used the verified package in its staging folder and a disposable profile. The same files were then moved into place and their checksums verified. The recording was not repeated after installation.

A 1,465-frame recording starts on the quay. It walks to the palace, climbs to the loft, lines up all three rings, looks behind the curtain, tells Quill, crosses the square and goes past the red sign to settle a Tin Guard with a sword and the Empty Armor by standing still. It ended with the expected 2,730 XP and 115 coins. The raft, Posy, the pipe and the voice were replayed on Linux and in ARM emulation, not on the handheld.

| Phase | Frames | Median ms | p95 | p99 | Worst | Average FPS |
|---|---:|---:|---:|---:|---:|---:|
| The city | 282 | 18.14 | 18.26 | 19.05 | 19.18 | 55.11 |
| The long hall | 357 | 18.14 | 18.25 | 19.02 | 19.14 | 55.18 |
| The sun loft | 261 | 18.14 | 18.65 | 19.11 | 19.93 | 55.12 |
| The armory | 507 | 18.14 | 18.28 | 19.04 | 19.95 | 55.14 |
| Menus | 42 | 18.15 | 18.70 | 19.20 | 19.20 | 54.99 |
| Transitions | 15 | 18.17 | 50.06 | 50.06 | 50.06 | 45.62 |

No frame in play reached 50 ms. One did behind the fade between two places, at 50.1 ms. The longest save was 2.7 ms. Peak RSS was 46,120 KiB.

The display check passed for 51 slips, ten print questions, 67 plates, 47 prints and four lamps. All six original profile files on the handheld matched the private backup before and after installation. Copies of them read the same in all 189 fields in 0.84 and 0.85, from either bank. The 0.84 game and a verified snapshot are kept under `.pre-085`. All 42 earlier recovery pairs were left alone. Transfer files were removed, the card synced and the connection closed at the idle launcher.

These were automated runs. Human checks remain for listening twice, turning the big ring first, reading the small chair, trying nothing at all in the armory and the three new tunes by ear.

## 0.86 · The Last Meeting

[The Last Meeting](TRAVELERS_GUIDE.md#the-last-meeting) adds story 45, a round room, the sunlight store, two endings, the bell and an optional signed bad winter. `meeting` plays the whole chapter with *The Shared Dawn* and the bad winter, and ends on the green in the dawn coat with 947 XP and 171 coins. `odyssey` ends with *The Returned Hours*.

* All 84 routes and 46 groups of unit checks passed on the plain build and under ASan and UBSan. Save migration passed on Linux and on ARMv7 under QEMU. The same routes and checks were all played under QEMU this time, with the sound check. The picture suite printed 95 PASS lines. Asset, conversation, pose and storage-failure checks passed as well.
* Every packaged route was replayed in a new process. The 86 replays cover 1,046,668 frames.
* **All 83 routes that existed in 0.85 were recorded on both builds.** Eighty-two are byte-identical, and so is the opening `start` recording. `odyssey` goes on to the new chapter.
* [A finished 0.85 traveler](../tests/fixtures/odyssey-085.hex), made by the released 0.85 code, was asleep on the quay. They asked about the chairs and kept every page, job and coin. The save grew from 1,488 to 1,496 bytes.
* All 120 ways to sit down were tried. None needs more than eight swaps.
* 2,098,176 combinations of the new record were compared with an independent rule. 158 are fair and the rest are refused.
* Directions were asked for 322 times, at every step and in every place. Every door from the raft to the store was walked in both directions.
* Both wheels say what they cost, ask twice and let you back out of either. Their rewards were compared and are the same.
* The bad winter was settled with a sword and with the stoves alone, starting from each of the four. On all three combat settings nothing crossed the gold line in thirty seconds, and nothing could be hit from behind it.
* Tests and pictures found faults before release. The five guests vanished the moment they spoke. Sedge and Yara had been drawn as strangers in different hats, and are now themselves. A line called Quill "he" when every earlier line says "they". Yara frowned about a dragon who was sitting right behind them. The pipe crossed Rime's face, Quill and Bettany stood behind a pillar, and the tired figure was too small and dull. Collision could be asked about without a game and crashed. Two job and bestiary lines were too wide. Flying home at night hid the first morning. The table on the green slowed the busiest view in the village and was made simpler. All are fixed.
* Visibility matched full geometry in all 35 routes it compares.
* Three alternating runs with GPU sync on the RTX 2050 gave these medians in play. A single run of [`meeting`](../benchmarks/desktop/0.86-meeting-480.csv.gz) had a 0.256 ms median, with 0.342 ms in the round room, 0.224 ms in the store and 0.253 ms in the bad winter. The hourly endurance run was not repeated for this release.

| Same route on both builds | 0.85 median ms | 0.86 median ms | 0.85 p99 | 0.86 p99 |
|---|---:|---:|---:|---:|
| Hunt | 0.287 | 0.286 | 0.620 | 0.596 |
| Village | 0.344 | 0.346 | 0.576 | 0.556 |

* The package is 26949423 bytes, SHA-256 `81c5fd7c17868f0aac44e77b29a3086511a5bb0ca6f899fec16cfade4b1596a6`, with 90 manifest entries. The ARM executable is `e2144561da5ca7432fac34b8487d162c6d9de1ea3f4e5abd04106098a2aa49f6`.

### Physical 0.86

Original GA36-MB A23, Mali-400, 480×360 world, 640×480 output and ALSA. Idle launcher, battery at 100% and charging, 440 MiB available and 44.0 GiB free before installation. All runs used the verified package in its staging folder and disposable profiles. The same files were then moved into place and their checksums verified. The recording was not repeated after installation.

A 1,271-frame recording starts in the square. It goes past the red sign to settle a Snowling with a sword, comes back out, passes the table to the store, reads what *The Shared Dawn* costs, chooses it, walks out under the sky, flies home, rings the bell, reads the ending and walks to the six chairs on the green. It ended with the expected 2,780 XP and 45 coins. The seating, the three answers and the four stoves were replayed on Linux and in ARM emulation, not on the handheld.

| Phase | Frames | Median ms | p95 | p99 | Worst | Average FPS |
|---|---:|---:|---:|---:|---:|---:|
| The city, with a sky | 250 | 18.14 | 18.46 | 19.31 | 33.91 | 54.93 |
| The long hall | 347 | 18.14 | 18.27 | 19.06 | 28.58 | 55.09 |
| The round room | 230 | 18.14 | 18.30 | 19.10 | 25.61 | 55.05 |
| The sunlight store | 161 | 18.14 | 18.28 | 19.12 | 19.17 | 55.11 |
| The bad winter | 128 | 18.14 | 18.49 | 19.13 | 20.37 | 55.10 |
| The green by the bell | 133 | 36.13 | 37.06 | 44.55 | 51.81 | 32.96 |
| Menus | 6 | 36.18 | 54.24 | 54.24 | 54.24 | 33.10 |
| Transitions | 15 | 18.20 | 54.29 | 54.29 | 54.29 | 43.69 |

**The middle of the village is below the 40 FPS goal.** It was before this release too. Standing on the green for 207 frames gave 35.67, 35.55, 35.44 and 35.55 FPS on four runs of the installed 0.85, and 35.44 twice in 0.86 before the bell has rung. The first version of the table and chairs brought it to 33.5. With plainer chairs it is 34.3, so the table costs a little over 1 FPS from beside it. The slow view itself is the first item for 0.87.

One frame in play reached 50 ms, on the green, at 51.8 ms. The longest save was 2.1 ms. Peak RSS was 46,736 KiB.

The display check passed for 54 slips, ten print questions, 71 plates, 52 prints and four lamps. All six original profile files on the handheld matched the private backup before and after installation. Copies of them read the same in all 190 fields in 0.85 and 0.86, from either bank. The 0.85 game and a verified snapshot are kept under `.pre-086`. All 43 earlier recovery pairs were left alone. Transfer files were removed, the card synced and the connection closed at the idle launcher.

These were automated runs. Human checks remain for the seating, the three answers, whether both costs are understood before choosing, lighting a stove without being told and the four new tunes by ear.

## 0.87 · Another Dawn

[Another Dawn](TRAVELERS_GUIDE.md#another-dawn) adds an optional second journey from a finished traveler into an empty slot, with eight lights, a hill, a coat, a keepsake for the cottage, four short conversations and a page in Story so far. There is no new story, enemy or region.

* All 85 routes, two whole double journeys and 47 groups of unit checks passed on the plain build, under ASan and UBSan and on ARMv7 under QEMU. Save migration passed on Linux and under QEMU, with the sound check. The picture suite printed 96 PASS lines. Asset, conversation, pose and storage-failure checks passed as well.
* Every packaged route was replayed in a new process. The 87 replays cover 1,105,847 frames.
* **All 84 routes that existed in 0.86 were recorded on both builds and are byte-identical**, and so is the opening `start` recording.
* **The whole story was played twice in a row** with real button presses, once after *The Shared Dawn* and once after *The Returned Hours*. Each time the second journey chose the other ending, found all eight lights and sat on the hill. Each time the first slot was the same byte for byte at the end.
* [A finished 0.86 traveler](../tests/fixtures/odyssey-086.hex), made by the released 0.86 code, set another one off. Their own 1,496 bytes were not touched. The new traveler takes 136.
* 262,144 combinations of the new record were compared with an independent rule. A future bit, a trunk without a second journey and a coat that doesn't exist all protect the bank.
* The title page was tried with an unfinished traveler, with every slot full, with only an erased traveler's slot free, with quick taps, a hold that stopped one tick short, a button already held down, a step back from every page, a first save that failed and a finished traveler who vanished while the question was open.
* Each of the nine sites was reached on foot from the nearest road. The hill was reached from Brindlewick at 24 times of day.
* Tests and pictures found faults before release. The lanterns were 18 centimeters across and hidden by grass and hair. The page about the road sat last in Story so far and pushed the newest story out of its usual place. Four lines were too wide for their panels. The list of what starts again did not mention weapons and magic. All are fixed.
* Visibility matched full geometry in all 36 routes it compares.
* Three alternating runs with GPU sync on the RTX 2050 gave these medians in play. A single run of [`anotherdawn`](../benchmarks/desktop/0.87-anotherdawn-480.csv.gz) had a 0.24 ms median. The hourly endurance run was not repeated for this release.

| Same route on both builds | 0.86 median ms | 0.87 median ms | 0.86 p99 | 0.87 p99 |
|---|---:|---:|---:|---:|
| Hunt | 0.286 | 0.276 | 0.598 | 0.579 |
| Village | 0.344 | 0.331 | 0.548 | 0.531 |

* The package is 27492653 bytes, SHA-256 `e3389207a00f3e68b47057b09898520c3106f9d467ffcdf4f5bb85b13e5edda2`, with 91 manifest entries. The ARM executable is `ad52773dd1860edac552de378b5b06429215c09fb1bd98d61084622e592b9da3`.

### The village green

The middle of Brindlewick runs below the 40 FPS goal on the handheld. It has for several releases, and 0.86 blamed the processor. **That was wrong.** Trial builds on the original Tekko, standing still on the green at 480 wide, showed where the time goes. Each number is one short run, and none of these builds was installed.

| What the processor does each frame | ms |
|---|---:|
| Build the moving things | 5 |
| Sky | 0.5 |
| Submit the ground and houses | 1.9 |
| Submit the people | 2.9 |
| Menus and labels | 1.3 |

| Frame time, waiting for the graphics chip | ms |
|---|---:|
| Everything | 43.8 |
| At 320 wide | 37.6 |
| Without the distant land | 37.7 |
| Without the people | 36.1 |
| Without the ground, trees and houses | 32.8 |
| Without any of those three | 18.8 |

The processor is done in about 12 ms. The graphics chip is not, and no single thing is to blame. Fewer pixels help only a little, so most of the cost is geometry.

* Writing vertices in place saved processor time and left the green at 34.5 FPS, where it was 34.3 to 34.5. It is kept because it is simpler and helps the desktop.
* Sharing repeated vertices gave 34.9. It was not worth the code and was removed.
* Skipping triangles that face away gave 36.9 against 33.8, but parts of the world are wound the other way and disappeared. It was removed. It would work if every shape were wound the same way.

It stays above the floor of 30 for heavy scenes. Getting past 40 needs less detail in the distance, consistent winding or both. That is the first item of the [whole-game review](ROADMAP.md#late-campaign-review--play-the-whole-journey).

### Physical 0.87

Original GA36-MB A23, Mali-400, 480×360 world, 640×480 output and ALSA. Idle launcher, battery at 100%, 440 MiB available and 43.8 GiB free. All runs used the verified package in its staging folder and disposable profiles. The same files were then moved into place and their checksums verified. The recording was not repeated after installation.

A 1,057-frame recording starts at the title page with a finished traveler. It opens their travels, looks at what comes along, says no both ways, says yes, taps two hundred times without setting off, holds **A**, makes the traveler, reads the first light, asks Pip a question and walks to the second light in Windmere. The other six lights, the hill and the rest of both journeys were played on Linux and in ARM emulation, not on the handheld.

| Phase | Frames | Median ms | p95 | p99 | Worst | Average FPS |
|---|---:|---:|---:|---:|---:|---:|
| Brindlewick | 491 | 19.32 | 36.35 | 37.22 | 37.80 | 36.94 |
| Windmere | 135 | 19.07 | 36.34 | 37.20 | 37.29 | 37.21 |
| Title page and menus | 411 | 19.07 | 36.34 | 37.16 | 42.90 | 37.26 |
| Transitions | 19 | 22.08 | 36.27 | 36.27 | 36.27 | 37.12 |

Standing on the hill with all eight lanterns for 207 frames gave 36.70 FPS. No frame in play reached 50 ms. The longest save was 2.7 ms. Peak RSS was 47,056 KiB.

The display check passed for 54 slips, ten print questions, 71 plates, 53 prints and four lamps. All six original profile files on the handheld matched the private backup before and after installation. Copies of them read the same in all 191 fields in 0.86 and 0.87, from either bank. The 0.86 game and a verified snapshot are kept under `.pre-087`. All 44 earlier recovery pairs were left alone. Transfer files were removed, the card synced and the connection closed at the idle launcher.

These were automated runs. Human checks remain for finding *Another dawn* on the travels page, trusting that the first traveler is safe, spotting the lights at arm's length and finding the hill.

## 0.88 · The Clear Road

The same game, drawn with less work. No story, rule, picture or save changed. `src/render` and the hand-over in `main.c` are the only code that did.

### What changed on the handheld

Same recordings, same console, run one after the other on 23 December 2026. Each figure is the average over play in one short run, except the green in 0.87, which was run twice.

| Place | 0.87 FPS | 0.88 FPS | 0.87 p95 ms | 0.88 p95 ms |
|---|---:|---:|---:|---:|
| Long Road, first 2,200 frames | 48.14 | 52.58 | 36.22 | 19.28 |
| Briar Edge route with fights, first 2,200 frames | 44.13 | 49.24 | 36.26 | 36.29 |
| Standing on the village green | 33.11 | 36.81 | | 36.38 |

Peak memory on Long Road was 46.1 MiB before and 46.4 after. No play frame reached 50 ms.

### How it was found

Trial builds hid one part of the green at a time or shrank the picture, all on the original console and never installed.

* Drawing the world into a 32-pixel window saved only 3.5 of 40 ms. The time goes on corners, not on pixels.
* One vertex program computed ground texture, printed patterns and leaf cut-outs for every corner in the world. Splitting it by surface raised the green from 33.1 to 35.2 FPS.
* Drawing nearest things first and the sky last took another 2.4 ms off a frame that waits for the chip.
* Sharing the village's repeated corners cut them from 212,094 to 162,087 and its buffer from 3,313 to 2,532 KiB. Numbering the far ground by row leaves out the country behind the lens.
* Sharing the corners of moving people saved 1.5 ms of graphics and cost 2 ms of processor. It was removed.
* Only a quarter of the triangles in character models belong to shapes that can be proved closed, so hidden sides are still drawn on people and animals. A hole in a friend's back is worse than a slower frame.

### Where the village settles

The goal is 40 and the green stays at 36.8. That is two pictures for every three turns of a 55 Hz screen, and it holds whether the houses, the far trees or neither are hidden. With both hidden it jumps to 41.8, and to 44.2 with the early hand-over. That would mean taking about 14,000 of 45,000 triangles out of a view people like, so they stay. Any future saving of that size in the village will show at once.

### Checks

* All 134 routes and unit groups passed on the plain build, under ASan and UBSan and on ARMv7 under QEMU, with save migration, sound, assets, conversations, poses and storage failures.
* **All 85 recorded routes and the opening are byte-identical with 0.87.**
* All 87 packaged recordings were replayed in new processes.
* 442 moments from 36 routes were drawn by 0.87 and 0.88 and compared. The largest difference was 0.15% of the pixels, along the edge of a pond where two surfaces touch. The village, hills and far ground after corner sharing were identical pixel for pixel in the three views checked.
* The picture suite passed, and visibility matched full geometry in all 36 routes.

The package is 27496860 bytes, SHA-256 `8bc957ed89035b61ac8b2ed45c1427d27a8542830bf44361407734dd5a99f4a3`, with 91 manifest entries. The ARM executable is `6dba98ae62aa8375e3a6cf89bf05e5a4448b3361fef3fd9a73701e6a6d477216`.

### Physical 0.88

Original GA36-MB A23, 480×360 world, 640×480 output and ALSA. Idle launcher, battery at 100%. All runs used the verified package in its staging folder and disposable profiles. The same files were then moved into place and their checksums verified. The recordings were not repeated after installation.

| Recording and place | Frames | Median ms | p95 | p99 | Worst | Average FPS |
|---|---:|---:|---:|---:|---:|---:|
| Long Road, Hearthvale | 1,830 | 18.14 | 19.28 | 36.33 | 37.24 | 52.58 |
| Briar route, Hearthvale | 428 | 18.14 | 19.01 | 36.24 | 36.35 | 53.86 |
| Briar route, Blackroot | 654 | 18.15 | 36.32 | 37.19 | 37.55 | 46.52 |
| Briar route, Bellbough | 473 | 18.16 | 36.32 | 36.41 | 37.43 | 45.43 |
| Briar route, Bellwater | 611 | 18.14 | 19.11 | 36.30 | 37.14 | 52.80 |
| Village green, standing | 207 | 20.67 | 36.38 | 37.21 | 37.34 | 36.81 |

The longest save was 1.2 ms. Peak RSS was 48,648 KiB. The display check passed for 71 plates, 53 prints and four lamps. All six original profile files matched the private backup before and after installation, and are unchanged since 0.86. The 0.87 game and a verified snapshot are kept under `.pre-088`. All 45 earlier recovery pairs were left alone.

The runs lasted under a minute each. They do not show how the console behaves after an evening of play. That, and whether the game feels smoother in the hand, still need people.

## 0.89 · Honest Work

Repairs from the [refinement audit](AUDIT.md). No place, person, quest or reward was removed or renumbered. The save format is still 29 and no record changed.

### What was wrong

* **Twelve of the work slips could not be finished.** Their stops are in the inn, Bellwater, Emberfall, Hushwater, on the coast or in King's Rest. The game returned before it looked at a stop in any of those places. A traveler could stand at the marker for ever.
* **A mended inn earned nothing** unless the traveler also owned a trading company. One condition guarded both.
* **The ending had not reached anybody.** Orrin, three of the guests and the people along the road spoke as if the bell had never been rung. In King's Rest it was the reverse, and people spoke of a year passing minutes after the choice.
* A failed save during the farewell closed the page and left the rope dead until a restart. A Bellbough wolf ran away around Hearthvale's walls.

The first two were missed because their tests called the inner function directly. The new ones go through the real game step.

### Checks

* `everyStop` stands on all 70 stops of all 28 slips that have them, in 16 places. `onItsOwn` runs an inn for several days with no trading company. `newsTravels` meets the eight friends before and after the bell.
* Each repair was taken out again on purpose. Its new check failed every time.
* All 134 routes and unit groups passed on the plain build, under ASan and UBSan and on ARMv7 under QEMU, with save migration, sound, assets, conversations, poses and storage failures. All 87 packaged replays passed.
* **Of the 85 recorded routes, 84 and the opening are byte-identical with 0.88.** The odyssey differs because it now visits Orrin after the bell.
* Picture suite passed. Visibility matched full geometry in all 36 routes.

The six reworded hints have been read for length and plain words. No child has tried them yet.

The package is 27,500,811 bytes, SHA-256 `2d4dc185435a511dd50106c71784c3cf6d30084605500a81e06aa8908fe0e23c`, with 91 manifest entries. The ARM executable is `58e1da161df0f104c374241ff8faf04a8bcae87324df508b790ffc203da00b9f`.

### Physical 0.89

Original GA36-MB A23, 480×360 world, 640×480 output and ALSA, 23 December 2026. Idle launcher, battery at 100%. Both runs used the verified package in its staging folder and disposable profiles. The same files were then moved into place and their checksums verified. The recordings were not repeated after installation.

| Recording and place | Frames | Median ms | p95 | p99 | Worst | Average FPS |
|---|---:|---:|---:|---:|---:|---:|
| Long Road, Hearthvale | 1,830 | 18.14 | 29.76 | 36.32 | 39.59 | 52.49 |
| Briar route, Hearthvale | 428 | 18.14 | 18.99 | 36.22 | 36.38 | 53.87 |
| Briar route, Blackroot | 654 | 18.15 | 36.33 | 37.17 | 37.25 | 46.70 |
| Briar route, Bellbough | 473 | 18.16 | 36.34 | 37.21 | 41.88 | 45.43 |
| Briar route, area 8 | 611 | 18.14 | 19.16 | 36.37 | 37.23 | 52.72 |

The averages are within half a percent of 0.88. No play frame reached 50 ms. The longest save was 1.24 ms and peak RSS 48,516 KiB. The display check passed for 71 plates, 53 prints and four lamps. All six original profile files matched the private backup before and after installation. The 0.88 game and a verified snapshot are kept under `.pre-089`. All 46 earlier recovery pairs were left alone.

The repaired slips and the inn were played by the automated checks, not by hand on the console.

## 0.90 · A Proper Fight

The twelve big opponents last longer and hit back in Adventure and Legend. Story is unchanged. No place, person, quest or reward was removed or renumbered. The save format is still 29 and no record changed.

### What was wrong

* **A traveler who came late never saw the second half of a big fight.** Good equipment, a strong spell and a sauce together finished it in a few seconds.
* **One heavy blow could be repeated until the fight was over.** Each one staggered a big opponent again before it could move.
* **Tapping the shield quickly caught nearly everything**, with no timing at all.
* The Sunstring did less than two plain arrows. The Briar King looked like a broom, and the camera could end up inside him.

### Checks

* New tests in `tests/crypt.c` cover the share of each blow that lands in the three modes, one stagger followed by firm feet, and the short wait after a missed catch. They also check that Story keeps its old rules.
* Simulated fights with the same opponents and equipment, 0.89 against 0.90. Damage is out of a full 100 health, so 100 is one trip back to the lamp. These come from a simple automatic player and only compare the two versions. They do not say how hard it feels.

| Fight | Seconds | Damage taken |
|---|---:|---:|
| Briar King, early, Adventure | 22 → 29 | 36 → 51 |
| Briar King, late, Adventure | 14 → 17 | 14 → 26 |
| Colossus, Adventure | 20 → 31 | 47 → 73 |
| Bad Winter, Adventure | 9 → 14 | 20 → 29 |
| Briar King, Legend | 22 → 33 | 54 → 81 |
| Big Copper, Legend | 9 → 18 | 54 → 104 |
| Colossus, Legend | 20 → 38 | 72 → 127 |

* All 134 routes and unit groups passed on the plain build, under ASan and UBSan and on ARMv7 under QEMU, with save migration, sound, assets, conversations, poses and storage failures.
* **Of the 85 recorded routes, 78 and the opening are byte-identical with 0.89.** The seven that differ are the ones with a big opponent in them: `briar`, `thorncourt`, `lowcrypt`, `roadhouse`, `emberfall`, `underdeep` and `glasscoast`.
* **The first packaged replay run failed twice, in `briar` and `thorncourt`.** Each ended one coin and 3 XP lower than before. Every win was printed in both versions. All of them pay the same. In the longer fight the recorded player never pops the second of Old Hedge's two gloamcaps, and it fades unpaid when he sits down, as it always has. The two exact totals were changed to match, the game was rebuilt and all 87 replays then passed.
* Picture suite passed with 96 checks. One was rewritten, because it counted pixels of the Briar King's old purple skirt. It now looks for his bark and his beard, and the old model fails both. Visibility matched full geometry in all 36 routes.

Nobody has played the new fights by hand yet. Whether they feel fair is the main thing left to find out.

The package is 27,550,454 bytes, SHA-256 `c5db633c7a35b3fa81f3cbb8a182ff81974a3c8b71196f040e8ae3886f69b9c3`, with 91 manifest entries. The ARM executable is `1d631dd8515ea1a35a3681f206d345b18f8c8661b253a61879f6aef00d19bd24`.

### Physical 0.90

Original GA36-MB A23, 480×360 world, 640×480 output and ALSA, 23 December 2026. Idle launcher. The runs used the verified package in its staging folder and disposable profiles. The same files were then moved into place and their checksums verified. The recordings were not repeated after installation.

| Recording and place | Frames | Median ms | p95 | p99 | Worst | Average FPS |
|---|---:|---:|---:|---:|---:|---:|
| Long Road, Hearthvale | 1,830 | 18.14 | 19.27 | 36.32 | 37.24 | 52.60 |
| Briar route, Hearthvale | 428 | 18.14 | 18.98 | 36.25 | 36.30 | 53.75 |
| Briar route, Blackroot | 654 | 18.15 | 36.32 | 37.18 | 37.36 | 46.70 |
| Briar route, Bellbough | 473 | 18.17 | 36.33 | 37.19 | 37.28 | 45.43 |
| Briar route, area 8 | 611 | 18.14 | 19.15 | 36.34 | 37.15 | 52.80 |
| The Thorn Court, his cord and one trip back to the lamp | 384 | 18.14 | 18.26 | 19.02 | 19.05 | 55.13 |

The averages are within half a percent of 0.89. The last row is new. It is a short recording made for this release, which walks to a cord, swings at it and is beaten. No play frame reached 50 ms. The longest save was 1.71 ms and peak RSS 48,580 KiB. The display check passed for 71 plates, 53 prints and four lamps. All six original profile files matched the private backup before and after installation. The 0.89 game and a verified snapshot are kept under `.pre-090`. All 47 earlier recovery pairs were left alone.

## 0.91 · Best Clothes

The first release of the picture pass. King's Rest, six palace rooms and ten bosses are drawn again. No rule, route, conversation, person, reward or save record changed, and nothing was removed.

![The palace armory before, with a bare wall, and after, with pillars, windows, a banner and panelling](shots/bones/hallBeforeAfter.jpg)
![The city square before and after](shots/bones/squareBeforeAfter.jpg)
![The room of the bad winter before and after](shots/bones/winterBeforeAfter.jpg)
![Big Cap before, with a plain blue hat, and after, with spots, gills, lights and lodgers](shots/bones/capBeforeAfter.jpg)

Each pair is the same frame of the same recording, with 0.90 on the left.

* **King's Rest.** Stone corners, arched windows, shutters, doors, shop signs, flower boxes, climbing plants, balconies, banners and lit towers.
* **The palace.** Panelled walls, pillars, windows, vaulted ceilings, chandeliers and paintings in the long hall, sun loft, armory, round room, sunlight store and the room of the bad winter.
* **Bosses.** Big Cap, Stilts, Old Hedge, Big Copper, the Colossus, Undertow, Big Dim, the tall mirror, the Empty Armor and the Bad Winter. Moves, timing, health and warnings are the same.

### Checks

* All 134 routes and unit groups passed on the plain build, under ASan and UBSan and on ARMv7 under QEMU. Migration, sound, assets, conversations, poses and storage failures passed too, along with all 87 packaged replays.
* **The rules did not move.** All 85 recorded routes and the opening are byte-identical with 0.90.
* All 96 picture checks passed. The game matched full geometry in all 36 routes, which now also covers rooms drawn in parts.
* **Four faults of our own turned up on the way and were fixed.** Big Cap sank 27 cm through the floor as it faded. The Colossus's smoke rose past the height limit. A missing include stopped the handheld build. Rooms let go to stay inside the memory limit were not counted.
* One picture check changed. It used to allow 512 KiB for a room and four rooms at once. It now allows 704 KiB for one room, adds up everything resident on each frame and stops at the same 2 MiB in total.
* The King's Rest walk below draws at most 26,071 triangles on a frame, up from 15,256. At the median it is 14,579, up from 11,880.

Nobody has yet looked at the new rooms on the small screen at arm's length. Check that signs, windows and faces read clearly there.

The package is 27,598,061 bytes, SHA-256 `1b3295bd7d72cba3d41bfcd0fd229de593d85c0081506ebb7a5a625d8f33b8d8`, with 91 manifest entries. The ARM executable is `ba610e3c785a184e691a9a3896d93524a23ce3101c3ad3213deab957ee27a4a6`.
### Physical 0.91

Original GA36-MB A23, 480×360 world, 640×480 output and ALSA, 23 December 2026. Idle launcher, battery at 100%. The runs used the verified package in its staging folder and disposable profiles. The same files were then moved into place and their checksums verified. The recordings were not repeated after installation.

| Recording and place | Frames | Median ms | p95 | p99 | Worst | Average FPS |
|---|---:|---:|---:|---:|---:|---:|
| Long Road, Hearthvale | 1,830 | 18.14 | 19.22 | 36.32 | 37.21 | 52.58 |
| Briar route, whole recording | 2,489 | 18.14 | 36.29 | 36.39 | 37.25 | 49.96 |
| A walk round King's Rest, 0.90 | 637 | 18.14 | 18.31 | 19.04 | 19.15 | 55.13 |
| The same walk, 0.91 | 637 | 18.14 | 18.31 | 19.01 | 36.79 | 55.04 |
| A walk round the long hall, 0.91 | 637 | 18.14 | 18.26 | 18.99 | 19.07 | 55.13 |

The city keeps its speed with the new buildings. No play frame reached 50 ms. The longest save was 1.21 ms and peak RSS 49,120 KiB. The display check passed for 71 plates, 53 prints and four lamps. All six original profile files matched the private backup before and after installation. The 0.90 game and a verified snapshot are kept under `.pre-091`. All 48 earlier recovery pairs were left alone. The palace rooms other than the long hall and the bosses were not timed on the console.

## 0.92 · Somebody Lives Here

The second release of the picture pass covers the later country. No rule, route, conversation, person, reward or save record changed, and nothing was removed.

![Emberfall's square before and after, with timber houses and homes up the cavern wall](shots/bones/emberfallBeforeAfter.jpg)
![Hushwater before and after, with quilted houses on high ledges and lanterns hanging from the dark](shots/bones/hushwaterBeforeAfter.jpg)
![The chalk cliff on the Glass Coast before and after](shots/bones/coastBeforeAfter.jpg)
![The sleeper's side before, in plain squares, and after, in overlapping scales](shots/bones/sleeperBeforeAfter.jpg)
![A street in the Drowned March before and after](shots/bones/marchBeforeAfter.jpg)

Each pair is the same frame of the same recording, with the earlier picture on the left.

* **Emberfall and Hushwater.** Homes on ledges up the walls, with plank walks, stairs, blankets over the rails and lit windows. Rock lies in beds with drips from the roof.
* **The Glass Coast.** Chalk in beds with flints and turf, rock pools, driftwood, weed and a hut with windows.
* **The sleeper** has scales that lap over each other.
* **The choir, the low crypt and the inn's cellar** are dressed stone. The crypt has vaults, and candles in the walls.
* **Briar Edge, the Thornwild and the Thorn Court** have leafier hedges with roses, and trees with roots and branches.
* **The inn** has timber and panels, rafters, herbs, a shelf of best plates and a rag rug. **The March** has tiled roofs, shutters, braces and shop signs.

Owlhold was looked at next to the rest and left as it was.

### Checks

* All 134 routes and unit groups passed on the plain build, under ASan and UBSan and on ARMv7 under QEMU. Migration, sound, assets, conversations, poses and storage failures passed too, along with all 87 packaged replays.
* **The rules did not move.** All 85 recorded routes and the opening are byte-identical with 0.91.
* All 96 picture checks passed and all 36 routes matched full geometry.
* **The March went over its limit and was brought back under it.** The first drawing reached 45,203 triangles on one frame, where 45,000 is allowed. Its windows were solid blocks with backs nobody could see. They are flat now, and the limit was not changed.
* Briar Edge first came to 26,170 triangles. Simpler trees behind the hedge took it to about 17,000 and inside the limit for one room.
* **A label in older notes was wrong.** Three tables called the Bellbough stretch of the `briar` recording "Briar Edge". The numbers were right and the name has been corrected. Briar Edge itself is timed below for the first time.

Nobody has yet looked at the new places on the small screen at arm's length.

The package is 27,617,478 bytes, SHA-256 `5da33a0e58fc2c271f1813a908a85e989416746f4d39c2efa37017dbc7fef3ca`, with 91 manifest entries. The ARM executable is `4e3fa8939fc6d4a38c06d47baad643e1b50a365ef8c6710aff843dc8cb77605a`.
### Physical 0.92

Original GA36-MB A23, 480×360 world, 640×480 output and ALSA, 23 December 2026. Idle launcher. The runs used the verified package in its staging folder and disposable profiles. The same files were then moved into place and their checksums verified. The recordings were not repeated after installation. Each place below the first row is the same 11-second walk with the camera turning.

| Recording and place | Frames | Median ms | p95 | p99 | Worst | Average FPS |
|---|---:|---:|---:|---:|---:|---:|
| Long Road, Hearthvale | 1,830 | 18.14 | 20.01 | 36.32 | 48.28 | 52.58 |
| Emberfall | 637 | 18.14 | 18.25 | 19.00 | 19.20 | 55.13 |
| Hushwater | 637 | 18.14 | 18.27 | 19.01 | 22.76 | 55.11 |
| The Glass Coast | 637 | 18.14 | 18.29 | 19.02 | 26.39 | 55.09 |
| Briar Edge, 0.91 | 637 | 18.14 | 18.30 | 19.05 | 24.96 | 55.10 |
| Briar Edge, 0.92 | 637 | 18.14 | 18.28 | 19.04 | 31.89 | 55.07 |
| The Drowned March, 0.91 | 637 | 18.14 | 19.05 | 36.31 | 37.33 | 53.17 |
| The Drowned March, 0.92 | 637 | 18.14 | 18.96 | 36.33 | 37.29 | 53.39 |

No play frame reached 50 ms. The longest save was 1.99 ms and peak RSS 49,216 KiB across these runs and two longer recordings. The display check passed for 71 plates, 53 prints and four lamps. All six original profile files matched the private backup before and after installation. The 0.91 game and a verified snapshot are kept under `.pre-092`. All 49 earlier recovery pairs were left alone. The choir, the crypt, the cellar, the inn and the Thornwild were not timed on the console.

## 0.93 · Leaves and Little Things

The third release of the picture pass covers the older country. No rule, route, conversation, person, reward or save record changed, and nothing was removed.

![The same road through the valley before and after the new trees](shots/bones/treesBeforeAfter.jpg)
![A Saltwake house before and after, with timbers, scales on the roof and shutters](shots/bones/saltwakeBeforeAfter.jpg)
![Eight small creatures, before on the top row and after below](shots/bones/smallOnes.jpg)

* **Leafy trees** have uneven boughs with dark bellies and bright tops. Birches grow in three loose skirts. The trees in the middle distance share the shape.
* **Saltwake** has roofs of beaten copper scales, timbers, painted shutters, flower boxes, lamps, barrels, nets and a row of fish drying.
* **Eight small creatures** were dressed: the drowned guard, the potling, the skillet, the dimling, the snuffer, the glimmer, the tin guard and the mothlight. How they move, hit and fall is the same.

The older rooms, from the Hush Below to the Vault, were looked at in the same sheets and left as they were.

### Checks

* All 134 routes and unit groups passed on the plain build, under ASan and UBSan and on ARMv7 under QEMU. Migration, sound, assets, conversations, poses and storage failures passed too, along with all 87 packaged replays.
* **The rules did not move.** All 85 recorded routes and the opening are byte-identical with 0.92.
* All 96 picture checks passed and all 36 routes matched full geometry.
* **Saltwake went over its page limit at first**, with 8,131 triangles where 8,000 are allowed. The nets and fish are flat now, and the limit was not changed.
* Over the opening walk the new leaves add half a percent more triangles.

Nobody has yet looked at the new creatures on the small screen at arm's length.

The package is 27,631,789 bytes, SHA-256 `65ed866aa5032154fdd26158610529225de1eedaf6695eb616c829b51f1676cb`, with 91 manifest entries. The ARM executable is `b84e61622020efbc6bdc9890be17631e8719db45c0aa136826b2e9529d034a71`.

### Physical 0.93

Original GA36-MB A23, 480×360 world, 640×480 output and ALSA, 23 December 2026. Idle launcher. The runs used the verified package in its staging folder and disposable profiles. The same files were then moved into place and their checksums verified. The recordings were not repeated after installation. The Saltwake rows are the same 11-second walk with the camera turning.

| Recording and place | Frames | Median ms | p95 | p99 | Worst | Average FPS |
|---|---:|---:|---:|---:|---:|---:|
| Long Road, 0.92 | 1,830 | 18.14 | 19.22 | 36.32 | 37.24 | 52.58 |
| Long Road, 0.93 | 1,830 | 18.14 | 27.76 | 36.35 | 44.12 | 52.50 |
| Saltwake, 0.92 | 637 | 18.13 | 19.00 | 24.62 | 29.34 | 54.77 |
| Saltwake, 0.93 | 637 | 18.14 | 19.18 | 27.89 | 37.04 | 54.32 |
| Briar route, five areas | 2,566 | 18.14 | 36.29 | 36.38 | 37.31 | 49.85 |

The new leaves and houses cost under half a frame a second. No play frame reached 50 ms. The longest save was 1.21 ms and peak RSS 48,960 KiB. The display check passed for 71 plates, 53 prints and four lamps. All six original profile files matched the private backup before and after installation. The 0.92 game and a verified snapshot are kept under `.pre-093`, and all 50 earlier recovery pairs were left alone. The eight redrawn creatures were not timed in a fight on the console.

## 0.94 · A Proper Map

The owner noticed that the later quests and places were hard to find. Nothing was locked, and every chapter could be finished, but the game didn't mention a lot of it. This release fixes that and adds something to spend coins on. Nothing was removed.

![The whole world on one map, with roads, badges and a small red flag](shots/map/world.png)
![The bell board with the next chapter first and side adventures below it](shots/map/board.png)
![A toadstool hat, cat ears and a moon crown on the traveler, and roses, a star blanket and a blue bow on the animals](shots/map/prettyThings.jpg)

* **A map of the whole world**, with 27 places. Pick one and the needle leads there, door by door, across every region. It is saved with the game.
* **The notice board** starts with the next chapter. Below it are twelve side adventures that never had a notice before. When something new goes up, a line on the screen says so.
* **The board no longer says "All stories found"** while more chapters are still to come.
* **Work from the later places** is two slips in three at Brindlewick once those places are open. Some of it used to come up one day in 16.
* **Sixteen pretty things** at Vico's stall, 1,125 coins in all, for the traveler, Rowan, a rabbit and a bellwing. None of them makes anybody stronger.

### Checks that had been left out

From 0.80 to 0.93 the release scripts kept their own list of check groups, and 23 groups were never on it. They cover wind, the post, terns, pottery, hedges, rooms, pastures, broken saves and more. The notes for those releases said all groups had passed. That was true of the listed ones only.

All 23 have now been run on the released 0.93 game. They pass. One of them first stopped at a number in the test that should have been raised as chapters were added. No fault was found in the game. The groups are in one table now, and the scripts ask the program how many there are.

### Checks

* All 161 routes and check groups passed on the plain build, under ASan and UBSan and on ARMv7 under QEMU. Migration, sound, assets, conversations, poses and storage failures passed too, along with all 87 packaged replays.
* **Every place leads to every other.** All 702 trips on the map arrive by following the needle through real doors, 17 at most. One walk from Brindlewick to King's Rest was played through each door, with the tide turned on the way.
* **Every notice** goes up when its door opens and comes down when it's done. The next chapter came first after each of the five chapters checked.
* Of the 87 recorded routes, 71 are byte-identical with 0.93. Fifteen take a few presses more or fewer at the board and end with the same story, coins and experience. The last needs a save from another route and is checked together with it.
* All 96 picture checks passed and all 36 routes matched full geometry. The text on every map entry, side notice and price label is measured against its space.
* **Records.** `0x200003`, `0x210001` and `0x210002` are new. Older saves from 0.66 to 0.86 open as before. Never launch 0.93 against a profile with pretty things or a place followed on the map. It will protect the bank.

No child has tried the map or the new board yet.

The package is 27,653,839 bytes, SHA-256 `d4566d47ac19341478a3fc022cb502caa1e3df08f13fb10491d6a1f7073068e2`, with 91 manifest entries. The ARM executable is `cb2505ca38afb1b3582bd04e8c8d9aab50ed63d9e735fa381e161d8ed181a57e`.

### Physical 0.94

Third GA36-MB, 480×360 world, 640×480 output and ALSA, 23 December 2026. Idle launcher. The runs used the verified package in its staging folder and disposable profiles. The same files were then moved into place and their checksums verified. The recordings were not repeated after installation. This handheld went from 0.76 to 0.93 earlier the same day.

| Recording and place | Frames | Median ms | p95 | p99 | Worst | Average FPS |
|---|---:|---:|---:|---:|---:|---:|
| Long Road, 0.93 | 2,266 | 18.14 | 19.09 | 36.32 | 37.24 | 52.99 |
| Long Road, 0.94 | 2,266 | 18.14 | 19.09 | 36.32 | 37.30 | 53.01 |
| Brindlewick in the rain, with a rabbit | 507 | 18.15 | 36.31 | 37.12 | 37.25 | 47.07 |
| The world map, the board and pretty things | 1,327 | 18.15 | 36.23 | 36.36 | 37.12 | 48.45 |
| Whole Long Road, 0.93 | 8,628 | 18.14 | 19.01 | 36.29 | 37.38 | 53.79 |
| Whole Saltwake route, 0.93 | 8,698 | 18.14 | 18.98 | 22.44 | 37.16 | 54.83 |

No frame in play or on the new pages reached 50 ms. The longest save was 1.17 ms and peak RSS 47,976 KiB. The display check passed for 54 work slips, 27 places, 12 side notices, 16 pretty things, 71 plates, 53 prints and four lamps. All seven original profile files matched the private backup before and after both installations, and 0.93 opened copies of all three travelers. The 0.76 game and saves are kept under `.pre-093` and the 0.93 ones under `.pre-094`. The older `.pre-073` and `.pre-076` pairs were left alone.

The original handheld got the same package later that day. At the owner's request the recordings weren't repeated there. The upload checksum and all 91 files matched, 0.94 opened copies of both travelers, and all six profile files were the same before and after. Its 0.93 game and saves are under `.pre-094`, and its older recovery pairs were left alone.

## 0.95 · Finding Your Way

0.94 drew the whole world on one page. This release joins it to every other map. Nothing was removed and no record changed.

![The world, with a gold star where the story goes on](shots/map/world.png)
![King's Rest from a long way off, with a pin on Bettany the baker](shots/map/closer.png)

* **Names on every map.** The later towns and rooms only had small pictures. Now Up and Down go through the ways out, the people and the things, and each way out says where it leads.
* **Take me there** works for any of them, across any number of regions.
* **Look closer.** X on the world map opens the map of anywhere the traveler has been. L1 and R1 turn to the next one.
* **A gold star** marks where the story goes on. The journal names the real next step and its place. The needle still shows the next door.
* When a story is finished, the local map names the next one on the notice board. It used to say **Quest complete** and stop there.

### Checks

* All 162 routes and check groups passed on the plain build, under ASan and UBSan and on ARMv7 under QEMU, with all 87 packaged replays. Migration, sound, assets, conversations, poses and storage failures passed too.
* **The names are true.** The new check goes through 324 named places in 56 areas. It opens all 61 ways between regions for real and compares where each one leads with what the map says.
* **So is the star.** It was compared with a walk through real doors for 245 stories and travelers, from a first morning to a finished campaign.
* One trip was played from the world map in Brindlewick to Bettany's door in King's Rest. The needle stopped when the traveler reached her. A save on the way keeps the place.
* Of the 87 recorded routes, 83 are byte-identical with 0.94. Three press Up a few more times on a village map, because the ways out now come after the discoveries. They end the same way. The last needs a save from another route and is checked together with it.
* All 96 picture checks passed and all 36 routes matched full geometry.

This release hasn't run on a Tekko yet. No child has tried it either.

The package is 27,656,630 bytes, SHA-256 `378a7ff3c883c19594e557d706712b1aa0a9e3b6a2a698d1b79e34299f58b395`, with 91 manifest entries. The ARM executable is `881c067061a6c48c86d4e3c8423f2af59d68511e72c51d29b20a8bfe48e35671`.

### 0.95.1 · A bow and a needle

0.94 and 0.95 couldn't save for a traveler who **owned a pretty thing and was following a place picked on the world map**. Two records were written in the wrong order, and the reader refuses a file like that. The last good save was never touched. Anything done before arriving, or before following something else, would have been lost if the game was closed.

* The records are now in order. All the others were checked too, and that was the only pair.
* A new check saves and reads back every place on the map, for a traveler with one bow and for one who owns everything.
* All 162 routes and check groups passed again on the plain build, under ASan and UBSan and on ARMv7 under QEMU, with all 87 packaged replays, migration, 96 picture checks and 36 visibility routes.

Tekkos on 0.94 still have this. Until they're updated, choosing something else to follow, or arriving, lets the game save again.

The package is 27,656,592 bytes, SHA-256 `7ffc36a34e12a129c90d4e2724b3cce75124b424610c7452a5999bdf854b9e8b`. The ARM executable is `4ab50f2e79f273e2be15710c30a592d9a7387c51293e8d3ef6e8c832dc7a78ab`.

## 0.96 · Open Doors

Six houses in Brindlewick that were only walls now have a door that opens, a sign over it and somebody inside. Nothing was removed.

![A lollipop over the sweet shop door](shots/doors/lollipop.jpg)
![Inside](shots/doors/inside.jpg)
![Buying a share in the sweet shop](shots/doors/share.png)
![A stag made of paper and a candle](shots/doors/stag.jpg)

* **The Sugar Mouse** sells a share of itself. The money goes in a jar by the till while the traveler is out.
* **Talla's kitchen** has a breakfast machine with three levers. **Tor's room** has paper animals to hold up to a candle. **The clock house** has three clocks that disagree.
* **The cat hotel** has no cats. Six kittens are asleep in other people's houses, and one can come to live at the cottage.
* **The lost property office** has three things that belong to people in the village.
* A notice on the board leads to all of it, and the local maps name every person and thing.

There are two new records, one for the houses and one for the sweet shop's jar. Format 29 stays, and profiles from earlier versions load. Earlier versions can't open a save that has the new records.

### Found while testing

* A share in the sweet shop paid nothing unless the traveler also owned the inn or a share in the wagons. The jar now fills by itself.
* Story arrows inside a house pointed at places that aren't in the house. They now point to the door.

### Checks

* All 164 routes and check groups passed on the plain build, under ASan and UBSan and on ARMv7 under QEMU, with all 88 packaged replays. Migration, sound, assets, conversations, poses and storage failures passed too.
* **`opendoors`** plays a visit to all six houses with the buttons a player has. The checks beside it try every lever, clock and shadow, refuse saves that couldn't have happened, and send the needle from inside each house to places far away.
* A save from this version was given to 0.94 and to 0.95. Both protected it and left the file exactly as it was. Damaged versions of the new records are refused.
* Of the recorded routes, `sail` and `odyssey` press Up or Down a few more times because two lists are longer. The rest have the same input as in 0.95.
* All picture checks passed, with a new one for the six rooms. All 37 visibility routes matched full geometry.

This release hasn't run on a Tekko yet, so there are no frame rates for the new rooms on real hardware. No child has tried it either.

The package is 27,694,449 bytes, SHA-256 `6bcb3ccd693c03e121d7249dff28a9958fdaf2b19d88a4ec2945a9ce0067146b`. The ARM executable is `bffcbb852cdb7fc1543dbf2091016a3c47b263710c1a80d997dec1328e649fac`.

## 1.04 · What Happened Next

The bell has rung. Everybody has news, and there's somewhere to sit.

![The same traveler in twelve different chairs, one in each town](shots/news/chairs.jpg)

### What's new

* **Seventy-five people have a line of news** after the ending. It works for both endings, and four of them have a different line for each. They say it once, before anything else, and nothing they usually do has moved.
* **A speech bubble** shows who hasn't told you yet.
* **Twelve spare chairs,** one in each town. Sitting down fills up health, stamina and mana.
* **Two notices on the board,** two entries in Side adventures, marks on the maps and a line on the travels page. The needle can finish both lists by itself.
* **A chair for the cottage** once you've sat in all twelve.

The save gains tags `0x200023` to `0x200025` and furniture `0x60022`. Format 29 stays. Old saves open unchanged. An older version won't open a save that has news in it, and won't write over it either.

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What a real Tekko did is [below](#physical-104).

* **Every route and check: 201 of 201,** and 201 of 201 with the memory and arithmetic checkers on. Two are new: a check on every person and chair, and `whatsnext`, a journey that sits in all twelve.
* **The new check** walks up to all seventy-five people in both endings and hears each of them out. It makes sure that every line fits, that nobody says it twice, that everybody can be reached without standing in a wall, and that the needle finds them all.
* **Words:** 10,891 lines read, no slips.
* **Pictures:** all the graphics checks, with one new one, and all six parts of the visibility survey.
* **Packaged journeys:** 106 of 106 play from start to finish with their rewards checked. `whatsnext` is new.
* **Flashing:** nothing flashes in 107 journeys. **It found something first.** The barrel chair in Owlhold and the boat chair in Saltwake had two colors in one place, taking turns. Their boards have a real thickness now.
* **Old tests on old programs.** That flashing was nearly missed, because the flicker finder had been built that morning and didn't know about the chairs. `tests/fresh.py` is new. The flicker, scenery, weight and picture checks now refuse to start if the program is older than the source.
* **Old saves:** every layout since the first opens. A save from a newer game, with a thirteenth chair in it, is left alone.
* **Mashing buttons:** 106 pretend children, two minutes each, found nothing.
* **ARMv7, under emulation:** 201 of 201 routes and checks, the old saves and the sound. The first run turned out to be testing the program from 1.03, so it was thrown away. The script now stops if the program is older than the source.

### Physical 1.04

24 December 2026. The original Tekko, idle, plugged in and full. The package was copied beside the installed game and run from there, with throwaway saves. These are new places to measure, chosen to be hard: after the ending, with a crowd and a bubble over every head. The same walk was run with 1.03.

| Where, for eleven seconds | 1.03 per second | 1.04 per second | Median | 95th | 99th | Worst | Late |
|---|---:|---:|---:|---:|---:|---:|---:|
| [Brindlewick, in the crowd by the bell](../benchmarks/tekko/1.04-bell-with-1.04-480.csv.gz) | [44.9](../benchmarks/tekko/1.04-bell-with-1.03-480.csv.gz) | 44.1 | 18.2 | 36.4 | 37.1 | 37.3 | 25.4% |
| [Brindlewick, in the lane](../benchmarks/tekko/1.04-green-with-1.04-480.csv.gz) | [43.8](../benchmarks/tekko/1.04-green-with-1.03-480.csv.gz) | 43.7 | 18.2 | 36.4 | 37.2 | 37.5 | 26.4% |
| [Bellbough, beside the chair](../benchmarks/tekko/1.04-bellbough-with-1.04-480.csv.gz) | [55.1](../benchmarks/tekko/1.04-bellbough-with-1.03-480.csv.gz) | 55.0 | 18.1 | 18.4 | 19.2 | 35.7 | 0.3% |

Times are in milliseconds. Late means over 20 ms. Memory stayed under 50 MB. The two village walks were run twice each, and averaged 44.3 with 1.03 and 43.9 with 1.04.

* **A crowd is still slow.** 1.03 measured the bell with five or six people in view and got 50.6. With nine or ten it's 44, and it was before 1.04 too. The bubbles cost a little under half a frame a second. That's for [1.10](ROADMAP.md).
* **Sat in a chair** in Bellbough on the handheld. Its picture was fetched and looks the same as the desktop's.
* **The chair picture was taken** just before the boards were mended. The Bellbough chair is a tree stump, and it didn't change.
* **Installed.** The three real saves were copied off first and tried in 1.04 on the desktop, where they opened with nothing lost. On the handheld they're the same, byte for byte, before and after. 1.03 and its saves are under `.pre-104`. It started from its own launcher in 3.2 seconds, with sound and the gamepad, and stopped cleanly.
* **Not done:** nobody has listened to it, read it at arm's length or played it for an evening.

The package's SHA-256 is `79d11e6050ff511eedd88c1b87d66acf89c28ac65bb119b794435cb2f56cea3f`. The handheld program's is `a55a55bb94ee0471cd6af51aec8b60115cd902bf0b2e7cfd7c4901073e3c2c04`.

## 1.03 · A Lighter Valley

The middle of Brindlewick was the slowest place left. It's lighter now, and the glass tracks go somewhere.

![Glowing blue hoofprints: over the bridge into Brindlewick at dusk, along the road into Windmere, and up to a sunhart beside Ama](shots/story/glassTrail.jpg)

### The glass tracks

A player noticed that the glass tracks in the village didn't seem to do anything. They were right. There was one patch of them, and the answer to it was a long way off.

* **There's a trail now:** 63 strides, from the watchtower over the bridge, through the village, out by the west road and across Windmere to Rowan.
* **It lights up near you** once you've looked at the prints, until you find out whose they are.
* **Looking at them always says something useful,** whatever you've done so far, and following them picks up Rowan's story. The mail and the story so far mention them too.
* **A new test** walks the trail and fails if a stride is inside something or the trail stops short.

### Why it was slow

A frame needs the processor and then the graphics chip, and on a Tekko the two together have 36.2 ms. By the bell they needed 37. [Where a frame goes](ARCHITECTURE.md#where-a-frame-goes) has the details.

* **Backs nobody sees** aren't drawn. That's about a fifth of every person and animal.
* **Things that stand still** are kept in graphics memory: the tent and its tables, the garden beds, the barrow, the amber cart, the pie cart, the map desk, the big horn, the archway, the green table, the weather instruments and the waybell posts. They used to be built or copied every frame. In a busy view of Hearthvale 9,242 triangles are sent again each frame. In 1.02 it was 14,252.
* **The join between near and far hills** made the chip work through 8,000 corners for 300 triangles.
* **The chip is told what it can forget,** which helps everywhere.
* **The rules of the game** take a quarter less time to work out.

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What two real Tekkos did is [below](#physical-103).

* **Every route and check: 199 of 199,** and 199 of 199 with the memory and arithmetic checkers on.
* **The same pictures.** Keeping things still, the hills and what the chip forgets changed no pixels at all in 190 pictures from 13 journeys. Leaving out backs changes 6 to 20 pixels in most pictures, and 597 in the worst, all single specks.
* **Pictures:** all the graphics checks and all six parts of the visibility survey.
* **Flickering:** none, in 23,732 looks over every journey. The detector had stopped seeing people and animals while this was being built. It's mended, and the build stops if it ever happens again.
* **Pressing everything:** 105 pretend children, two minutes each, and nothing found.
* **ARMv7, under emulation:** 199 of 199 routes and checks, the old saves and the sound. All 105 packaged replays pass on the desktop.
* **Two tests are stricter.** `tests/weight.py` now limits what's sent every frame as well, and fails if still things are sent more than once in fifty frames. Over 104 journeys it was fewer than one in a hundred.
* **Memory.** Ten picture checks at once used up a desktop computer's memory. Test runs with no screen were getting too far ahead of the graphics card. They wait for it now, and a whole journey stays under 190 MB. The game itself was never affected.

### Physical 1.03

24 December 2026. The original Tekko, idle, plugged in and full. The package was copied beside the installed game and run from there, with throwaway saves.

| Route | Frames | 1.02 per second | 1.03 per second | Median | 95th | 99th | Worst | Late |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [Windmere, a walk](../benchmarks/tekko/1.03-windmere-480.csv.gz) | 607 | 54.5 | 55.1 | 18.1 | 18.3 | 19.1 | 24.7 | 0.2% |
| [Blackroot, a walk](../benchmarks/tekko/1.03-blackroot-480.csv.gz) | 607 | 54.3 | 55.0 | 18.1 | 18.3 | 19.2 | 39.7 | 0.2% |
| [Bellbough, a walk](../benchmarks/tekko/1.03-bellbough-480.csv.gz) | 607 | 50.8 | 53.8 | 18.1 | 19.0 | 36.3 | 37.1 | 2.5% |
| [The Drowned March, a walk](../benchmarks/tekko/1.03-march-480.csv.gz) | 607 | 55.0 | 55.1 | 18.1 | 18.2 | 19.1 | 28.2 | 0.2% |
| [Brindlewick, turning round by the bell](../benchmarks/tekko/1.03-hearthvale-480.csv.gz) | 607 | 44.2 | 50.6 | 18.1 | 36.3 | 36.4 | 37.3 | 9.1% |
| [The village, talking](../benchmarks/tekko/1.03-social-480.csv.gz) | 1,807 | 44.7 | 50.4 | 18.1 | 36.3 | 36.4 | 38.0 | 9.5% |
| [The four pets](../benchmarks/tekko/1.03-friends-480.csv.gz) | 5,920 | 48.8 | 52.4 | 18.1 | 35.1 | 36.4 | 38.2 | 5.4% |
| [The Muddy Show](../benchmarks/tekko/1.03-muddyshow-480.csv.gz) | 4,139 | 45.3 | 50.2 | 18.1 | 36.3 | 36.4 | 37.3 | 10.2% |
| [Vesper, the boss](../benchmarks/tekko/1.03-vesper-480.csv.gz) | 9,189 | 55.0 | 55.1 | 18.1 | 18.3 | 19.1 | 36.3 | 0.1% |

Times are in milliseconds. Late means over 20 ms. Memory stayed under 50 MB.

The second Tekko ran three of the same walks: [by the bell](../benchmarks/tekko/1.03-second-bell-480.csv.gz) 50.6 frames a second, [Bellbough](../benchmarks/tekko/1.03-second-bellbough-480.csv.gz) 53.8 and [Windmere](../benchmarks/tekko/1.03-second-windmere-480.csv.gz) 55.1. With 1.01 the same day, the bell was 44.0 and Bellbough 50.9.

* **Installed on both.** The original went from 0.994 to 1.03 and the second from 1.01. Saves were copied off first, and every file was the same afterward. The game and saves from before are under `.pre-103` on each.
* **Started from the installed copy on both,** as far as the title. On the original two journeys, `lamp` and `market`, were also played, saved to its card and loaded again.
* **Still late sometimes.** Turning round by the bell, one frame in eleven misses its turn.
* **Not done:** nobody has listened to it, read it at arm's length or played it for an evening.

The package's SHA-256 is `125d4b20afeafc547974fc9bc354fc4b6a5523f010933d28a3e964391a0cfd5e`. The handheld program's is `35626ca27328ffa477aad97b2c22b017383c56bddf30cc6cb8e933bb9d52d6b3`.

## 1.02 · Tied Together

The story pass. Every line somebody can say, and every page of the diary, sign, letter and map, was read against [the story notes](NARRATIVE.md).

![Three pictures: glass hoofprints that turn out to be Rowan's, Jory talking about chairs, and a diary page about a window that was kept lit](shots/story/tied.jpg)

### What was wrong

* **One job could stop the game.** "Something to laugh at" on the notice board asks for three gourds. Taking that slip, or looking at it later before you had them, closed the game, in every version since 0.9985. Nothing saved was lost. The old code stops in the new test, and the new code passes.
* **Old news.** Many people went on as if the ending hadn't happened. The diary asked who the sixth hook was for after you'd hung your coat on it.
* **Somebody was in the way.** Marn's lines about sitting down to breakfast never showed for anybody who had found her ladle, and Quill's never showed at all.
* **Things that couldn't be true.** Orrin rang a bell whose rope was tied out of reach. The River Warden was "it" in three places and "they" everywhere else. Osier's bell was still in the March after it had gone home.

### What changed

* **Eight new things to ask** after the ending: Pip, Ivi, Rime, Veil, Jory, Talla, Vico and Len.
* **Five more people have heard** when you say hello: Pip, Veil, Wick, Brock and Dot.
* **Twenty-two old answers** change once they're out of date.
* **Twelve diary pages** change once their question is answered.
* **One small mystery has an answer.** Look at the glass prints by the bridge again, once you've fed Rowan.
* **Nothing was taken out,** no choice changed, and there's nothing new in the save. Both endings are still as good as each other.

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What a real Tekko did is [below](#physical-102).

* **Every route and check: 199 of 199,** and 199 of 199 with the memory and arithmetic checkers on. The first run found three long journeys still looking for a question under its old wording. The test was brought up to date and they pass.
* **Pictures:** all 107 graphics checks and all six parts of the visibility survey.
* **Flickering:** none, in 23,732 looks. The old detector passes at 171 places.
* **Pressing everything:** 105 pretend children, two minutes each, and nothing found.
* **ARMv7, under emulation:** all 105 packaged replays, 199 of 199 routes and checks, the old saves and the sound. Five replays first stopped because the temporary disk was full, and passed when run again.
* **Speed:** the seven busy views draw exactly what they drew in 1.01.
* **An hour's play:** twelve times round the valley with 24 saves and reloads. Memory went from 173 to 178 MB on a desktop.

Three new tests stay for good. One reads all 10,771 lines for the diary's voice, people's pronouns, the names of places and unkind words. One opens every slip on the notice board. One finishes the story both ways and fails if the diary asks something that's been answered.

### Physical 1.02

24 December 2026, the original Tekko, idle, on its battery at 100%. The package was copied beside the installed game and run from there, with throwaway saves.

| Route | Frames | Per second | Median | 95th | 99th | Worst | Late |
|---|---:|---:|---:|---:|---:|---:|---:|
| [Windmere, a walk](../benchmarks/tekko/1.02-windmere-480.csv.gz) | 607 | 54.5 | 18.1 | 18.6 | 28.3 | 36.2 | 1.3% |
| [Blackroot, a walk](../benchmarks/tekko/1.02-blackroot-480.csv.gz) | 607 | 54.3 | 18.1 | 18.8 | 36.2 | 37.0 | 1.5% |
| [Bellbough, a walk](../benchmarks/tekko/1.02-bellbough-480.csv.gz) | 607 | 50.8 | 18.1 | 36.3 | 37.2 | 43.8 | 8.4% |
| [The Drowned March, a walk](../benchmarks/tekko/1.02-march-480.csv.gz) | 607 | 55.0 | 18.1 | 18.3 | 19.1 | 36.2 | 0.3% |
| [Hearthvale, a walk](../benchmarks/tekko/1.02-hearthvale-480.csv.gz) | 607 | 44.2 | 18.2 | 36.3 | 37.1 | 37.3 | 25.0% |
| [The village, talking](../benchmarks/tekko/1.02-social-480.csv.gz) | 1,807 | 44.7 | 18.2 | 36.3 | 37.1 | 37.5 | 23.6% |
| [The four pets](../benchmarks/tekko/1.02-friends-480.csv.gz) | 5,920 | 48.8 | 18.1 | 36.3 | 36.4 | 37.6 | 13.3% |
| [The Muddy Show](../benchmarks/tekko/1.02-muddyshow-480.csv.gz) | 4,139 | 45.3 | 18.2 | 36.3 | 37.1 | 37.4 | 22.4% |
| [Vesper, the boss](../benchmarks/tekko/1.02-vesper-480.csv.gz) | 9,189 | 55.0 | 18.1 | 18.3 | 19.1 | 39.2 | 0.3% |

Times are in milliseconds. Late means over 20 ms. Memory stayed under 49 MB.

* **The middle of Hearthvale is still the slow part,** in every route that goes there. That's what 1.03 is about.
* **The same as the second Tekko** in all five walks, to within a frame a second.
* **Not installed.** The original still has 0.994, and goes straight to 1.03.
* **Not done:** nobody has listened to it, read it at arm's length or played it for an evening.

The package's SHA-256 is `ca876e252c70656f0520019406bc8e66c13a37845c007963f79b91719727ba7f`. The handheld program's is `0e8b760aa51832d4737f96ae09e7b3fde7a1d5e7b01177a7469be30a978b18e7`.

## 1.01 · Light on Its Feet

Some places were slower than others. This is about those.

![The same two moments twice, before on the left and after on the right: a blue-green wood with a pink mushroom, and an orchard with a mountain behind it. They look the same](shots/light/same.jpg)

### What was slow

Every run on a real Tekko since 0.99 was read again, frame by frame. A frame is late if it misses its turn on the screen.

| Triangles in the frame | Late |
|---|---:|
| Under 25,000 | 1 in 100 or fewer |
| 25,000 to 30,000 | 3 in 100 |
| 30,000 to 35,000 | 7 in 100 |
| 35,000 to 40,000 | 24 in 100 |
| Over 45,000 | 43 in 100 or more |

Windmere was late a third of the time, Hearthvale a fifth, Blackroot an eighth and Bellbough one time in eleven.

### What changed

| Busy view (19 frames in 20 are lighter) | 1.0 | 1.01 | |
|---|---:|---:|---:|
| Windmere | 59,340 | 40,017 | −33% |
| Bellwater | 40,498 | 31,513 | −22% |
| Blackroot | 52,603 | 42,506 | −19% |
| The White Spine | 35,207 | 30,207 | −14% |
| Bellbough | 54,299 | 47,095 | −13% |
| The Drowned March | 38,304 | 34,515 | −10% |
| Hearthvale | 44,772 | 44,540 | −1% |

* **Things behind the camera and off to the sides** aren't drawn any more. These places used to guess, and guess generously.
* **Far-off grass, apples, flowers, ferns and mushrooms** are simpler. An apple 40 meters away is two pixels wide, and it had 31 triangles.
* **The hidden ends of branches,** inside the leaves, are gone.
* **A bug went too.** On Mirror Lake two strips of ground were missing along the bottom of the picture.
* **One idea was thrown away.** Not drawing what's lost in the haze would have saved a little more, but shapes disappeared from the skyline in Bellbough and the March.

Hearthvale already worked this way, and it's still the place to look next.

### Does it look the same?

More than 300 moments from one long journey were drawn by both versions. In Hearthvale not one pixel is different. In Windmere the worst is 156 pixels out of 307,200, and in Blackroot 1,341. Mirror Lake differs more, because the missing ground is back.

### Checks

All on a desktop computer. The ARM results are the handheld's own program run under emulation.

* **Every route and check: 199 of 199,** and 199 of 199 with the memory and arithmetic checkers on.
* **Pictures:** all 107 graphics checks and all six parts of the visibility survey. The first try ran out of temporary disk space halfway, and the second passed.
* **Flickering:** none, in 23,732 looks. The old detector passes at 171 places.
* **Pressing everything:** 105 pretend children, two minutes each.
* **ARMv7, under emulation:** all 105 packaged replays, 199 of 199 routes and checks, the old saves and the sound all pass.
* **An hour's play:** memory from 174 to 181 MB, the same as before.
* **A new test** sets a limit for a busy view in each of the seven places.

### Physical 1.01

24 December 2026, the second Tekko, charging and idle. The same walk of 587 frames, about eleven seconds, in the same five places, once with 1.0 and once with 1.01.

| Where | 1.0 | 1.01 | Late, 1.0 | Late, 1.01 |
|---|---:|---:|---:|---:|
| [Windmere](../benchmarks/tekko/1.01-windmere-480.csv.gz) | 47.2 | **54.8** | 17.0% | 0.9% |
| [Blackroot](../benchmarks/tekko/1.01-blackroot-480.csv.gz) | 50.4 | **54.3** | 9.4% | 1.5% |
| [Bellbough](../benchmarks/tekko/1.01-bellbough-480.csv.gz) | 49.1 | **51.2** | 12.3% | 7.7% |
| [The Drowned March](../benchmarks/tekko/1.01-march-480.csv.gz) | 54.9 | **55.1** | 0.3% | 0.0% |
| [Hearthvale](../benchmarks/tekko/1.01-hearthvale-480.csv.gz) | 44.5 | **44.7** | 24.5% | 23.7% |

Average frames a second. Late means over 20 ms. In Windmere the slowest twentieth of frames went from 36.3 ms to 18.3 ms. The median was 18.1 ms, no frame took more than 37 ms, and memory was 48.5 to 50.6 MB.

* **Saves:** copied off first. The same files were still there, unchanged, after installing. The old traveler loads.
* **Proof run:** the installed game played its short check and passed.
* **To go back:** 0.97 and its saves are kept at `.pre-101`.
* **Not done:** these are short automated walks. Nobody has listened to it, read it at arm's length or played it for an evening. The full physical check is still to come.

The package's SHA-256 is `7f883a57ad0c2f903139430c397604f2e992cd36063ff34832e6912c2c54195d`. The handheld program's is `ad1eaabbbad4a5169935140b24077c87538c1a25d5e8bc8d151e295a108d7778`.

## 1.0 · The Hollow Crown

![Nine places: a village lane, a bridge by a mill, a walk with a very large dog, a flight on a dragon, a wolf having its ears scratched, a town of quilted houses underground, a beach with seals, a snowy town, and a dragon on a cloud above floating islands](shots/one/avarra.jpg)

1.0 is the candidate with nothing changed. All of [0.9999's results](#09999--nothing-flickers) are results for this program, because it is the same program.

* **It can be built again.** A fresh copy of the public source made the same handheld program, byte for byte. So did the 105 recorded journeys that go in the package with it.
* **The package is new on the outside only.** It used to have the time and the name of the computer's owner written on it. Now it has neither, and the fresh copy makes exactly the same package too. The 110 files inside match 0.9999's.

### What nobody has checked

* **A real handheld.** The last version to run on a Tekko was 0.994. Everything since has run on a desktop computer and on an emulated ARM processor. How fast it draws, how it sounds and how it feels in two hands aren't known.
* **Children.** No child has played anything after 0.994 as far as these notes know.
* **The slow parts.** The heaviest places are Windmere, Blackroot, Bellbough and Brindlewick. These notes first named the big room and the Starless Isles, but they draw much less.

The package's SHA-256 is `9fc50af925adf7e8975863cd21d51f255db4d83b5ec468fe794688af682f4a9a`. The handheld program's is `2d28c6ae9820dcdbde370cd258f00d51730b2eadc60a7ad63acc678fc3503191`, the same as before.

## 0.9999 · Nothing Flickers

The candidate for 1.0. There's nothing new to play.

![Four places that used to flash: teal water beside the stepping stones, a red awning on the green, a yellow tent in the woods and a big glass drum, all painted solid](shots/flash/mended.jpg)

### Flashing

The owner saw flashing by the porch in 0.99, and that was mended. Before 1.0 the whole game was due another look. The old detector said nothing was wrong. A new one watches the finished picture over every recorded journey, and it found **81 kinds of flashing**.

| | First look | Now |
|---|---:|---:|
| Kinds of flashing found | 81 | 0 |
| Biggest patch, of 307,200 pixels | 48,190 | under 50 |
| Times it looked | about 23,700 | 61,991 |

* **The biggest** was the water in the Singing Rill, right across the floor. The two layers were a millimeter apart.
* **Most of the rest** was cloth painted on both sides in two colors: Ivi's awning, a tent, the washing in the Drowned March and a cloak in the Low Crypt.
* **The others** were things like shutters, a drum, lids, rugs, a pear tree, road signs and Yara's rope. Some shadows were at exactly the same height as the rugs they fell on.
* **Two more turned up at the very end,** when the test got stricter. Tansy the line mender's cuff flickered while you talked. And a hedgeback that backed into the camera filled the screen with a flat green slab. Now a creature isn't drawn while the camera is inside it. Its shadow and its warnings still are.
* **What it lets by:** a patch under 50 pixels, and the soft edges of a painted face when it's close enough to fill the screen. With Tansy's old cuff put back, it still fails.

It only looks where the journeys go. Somewhere they don't go could still have a small patch.

### Pressing everything

A new test plays part of a journey, then does what a small child does and presses everything. **315 of them played for an hour each,** three from each journey, with the memory checkers on. Nothing crashed, nobody got stuck in a page, and there was always a save that loads. They're random button presses and not children, so they can't say whether it's fun or clear.

### A long session

An hour of play, twelve times round the valley with 24 saves and reloads. Memory went from 175 MB to 182 MB, and the slowest one in twenty frames took 0.4 ms at the start and at the end. A first run climbed to 5.9 GB. That was the test getting ahead of the graphics card while other tests were using it. Told to wait for the card, as a real screen makes it, it stayed between 160 and 166 MB with the card just as busy.

### Checks

All on a desktop computer. The ARM results are the handheld's own program run under emulation, not on a handheld.

* **Every route and check: 199 of 199,** and 199 of 199 with the memory and arithmetic checkers on.
* **Pictures:** all 107 graphics checks pass, and all six parts of the visibility survey.
* **The old flashing detector:** 171 places.
* **ARMv7, under emulation:** all 105 packaged replays, 199 of 199 routes and checks, the old saves and the sound all pass.
* **Cost:** the same. Outdoors on `gonefishing` the middle frame has 37,619 triangles, and had 37,623. The most is still 47,972.

This release hasn't run on a Tekko, and no child has played it. Both of those still matter more than anything on this page.

The package's SHA-256 is `07891039a734c725057653d0f9ac643b72e180b7802a18fd63fa164a855aa8a9`. The handheld program's is `2d28c6ae9820dcdbde370cd258f00d51730b2eadc60a7ad63acc678fc3503191`.

## 0.999 · Ready or Not

The first chapter of the Age of Dawn: a gap in the stars, a lamp for a dragon and a very long game of hide-and-seek.

![Rime on her own small cloud, floating islands with a tea cozy for a house, Nought in a nightcap, and four new stars over Brindlewick at night](shots/isles/isle.jpg)

* **A new chapter,** the 46th in the journal. It opens after the last meeting, whichever way that ended, once Rime is awake.
* **The first of the Starless Isles:** nine floating islands, and jumps that last about two seconds. A cloud puts back anybody who misses.
* **Nought,** the last star, and three more in hiding. There's nothing to fight.
* **Four new stars over Brindlewick,** in a gap that's now there from the first evening of every journey.
* **Hide-and-seek whenever you like,** in six places. The journal counts the games.
* **The Star-finder's cape,** a 29th waybell, a new tune and two story cards.

The save gains tag `0x200022`. Format 29 stays. An older version won't open a save with that tag, and won't write over it either.

### Found while making it

* **Saving in mid air could lose a save.** The first version kept the traveler's place over nothing, and the game would then have refused to load it. It keeps the last ground they stood on now, and the test saves all the way through hundreds of jumps.
* **Two things wanted the same A button.** The giggling star's last island had a hiding place right behind it. That one waits until the star's been caught.
* **Sasha walked on thin air.** She paddles now.

### Checks

All on a desktop computer. The ARM results are the handheld's own program run under emulation, not on a handheld.

* **Every route and check: 199 of 199,** and 199 of 199 with the memory and arithmetic checkers on.
* **Nobody falls.** The test walks and jumps off every island in sixteen directions. Everybody ends up standing on something, with full health.
* **It can always be found.** The bell board puts Yara's note first after the last meeting. At 13 stages of the chapter, the journal knows the next step from every place in the game.
* **Two routes play it with real button presses.** `readyornot` is new, and starts by waking Rime. `odyssey` now goes from the first morning to the new stars.
* **Both endings** go through the whole chapter.
* **Pictures:** all 107 graphics checks pass.
* **Packaged replays:** all 105 give the same result in the finished program.
* **Flashing:** the old detector passes at 171 places, but it misses things. A new one that watches the finished picture found real flashing in older parts of the game: the water in the Singing Rill, the awning over Ivi's frames, the glass drum in Bellbough, a tent in the Thornwild, washing in the Drowned March and some smaller patches. **They're all still in this release.** 0.9999 is for mending them.
* **Seeing the traveler:** all six parts of the visibility survey passed, with eleven new views.
* **Old saves:** the migration check passed, with new cases for a chapter from a later version.
* **ARMv7, under emulation:** all 105 packaged replays, 199 of 199 routes and checks, the old saves and the sound all pass. Two of the longest routes, `bothjourneys` and `bothreturned`, stopped partway the first time, with no failed check. A big job of mine was filling the same disk just then, which is the likely cause but isn't proved. Each one passed twice when run again.

| Triangles in a frame | Middle | 95th percentile | The most |
|---|---:|---:|---:|
| The isle, on `readyornot` | 13,762 | 20,149 | 20,498 |
| Outdoors on `gonefishing`, 0.9987 | 37,623 | 46,293 | 47,972 |
| Outdoors on `gonefishing`, 0.999 | 37,623 | 46,293 | 47,972 |

This release hasn't run on a Tekko, so there are no frame rates for it on real hardware. No child has tried it yet, so whether the jumps feel easy enough is still to be seen.

The package's SHA-256 is `f3fab736c1b88f118ee5f2a64b9c6e26104e18c0d916ca68a0750b04e87e32c1`. The handheld program's is `b3ff4c433917f850af33bf881805fdce96b8c1eb58d5be11b22bb77ca3bbf7d1`.

## 0.9987 · The Muddy Show

A tent by the south gate, six judges, and a ribbon for everybody.

![A striped tent by the south gate, a red ribbon for a jar of star jam, grumpy sprouts beside cloud melons on strings, and ribbons and cups along the mantelpiece](shots/show/show.jpg)

* **Three tables,** for things you grew, caught or cooked. Every entry gets a ribbon and a few coins.
* **Six judges,** one a day, who each care about one thing.
* **Two new plants,** cloud melons and grumpy sprouts, won as seeds.
* **A mantelpiece in the big room** for ribbons and cups.
* **A notice and a journal page,** done at six red ribbons.

The save gains tags `0x200020` and `0x200021`. Format 29 stays. An older version won't open a save with those tags, and won't write over it either.

### Found while making it

* **The tent was in the way.** Its first three places blocked the road for Iris's wagons, covered a trail of footprints, or stood behind the gate horn. It's been moved clear of all of them.
* **The striped cloth flashed.** Two sheets were drawn in the same place, one for each side. There's one now.

### Checks

All on a desktop computer. The ARM results are the handheld's own program run under emulation, not on a handheld.

* **Every route and check: 197 of 197,** and 197 of 197 with the memory and arithmetic checkers on.
* **Every judge has a favorite on every table,** so a red ribbon can be won on any day.
* **A new route, `muddyshow`,** cooks a jar of star jam, meets the judge, wins a red ribbon and sees the jar on the table.
* **Pictures:** all 105 graphics checks pass, one of them new.
* **Packaged replays:** all 104 give the same result in the finished program.
* **Flashing:** 156 places, and nothing flashes.
* **Seeing the traveler:** all six parts of the visibility survey passed.
* **Old saves:** the migration check passed, with new cases for ribbons from a later version.
* **ARMv7, under emulation:** all 104 packaged replays, 197 of 197 routes and checks, the old saves and the sound all pass.

| `gonefishing` route, outdoors | 0.9985 | 0.9987 |
|---|---:|---:|
| Middle frame, triangles | 37,129 | 37,623 |
| 95th percentile | 45,896 | 46,293 |
| The most in any frame | 47,972 | 47,972 |

The new `muddyshow` route goes past the tent itself. Its most was 48,354. This release hasn't run on a Tekko, so there are no frame rates for it on real hardware. No child has tried it yet.

The package's SHA-256 is `27a82ba866937144920877a1dc0d679f858a25f5cfefe83cc80b19cb8feb2a32`. The handheld program's is `9e19f76d633e2e4ce0029556dd53ef5a7a29d361fefbfe0af3745226e016da41`.

## 0.9985 · Gone Fishing

Twenty kinds of fish, a tank to keep them in, and six new slips on the board.

![Fathom on a stool by the river, a hole in the ice on Mirror Lake, the fish tank in the big room, and the page about the foghorn goby](shots/fish/gone.jpg)

* **Seventeen new fish** in nine waters. Some want rain, snow, wind, fog, night or early morning. The book works out how many days until each one's weather.
* **Six new places to fish,** each with a stool, a tin and a sign.
* **A tank in the big room** with every new fish you've met, a patient float at ten kinds and a golden rod at twenty.
* **Six jobs for the notice board,** three about water and three about vegetables.

The save gains tags `0x20001a` to `0x20001f`. Format 29 stays. An older version won't open a save with those tags, and won't write over it either.

### Found while making it

* **The redrawn fish were too dull.** The trout, the hushfin and the eel were all drawn again, and three old picture checks said that nobody would spot them. They were right. The eel had been drawn thinner than its own plan, too. All three are brighter now and the eel is stouter. The trout and hushfin checks haven't changed. The eel's now looks for olive and gold, because that's the color it is, and wants as much of it as before.
* **Mirror Lake had no water in its hole.** The water was drawn five meters down, under the ice.
* **The tank went through Sasha's cushion.** She's by the fire now, and her portrait hangs over the tank.
* **A tub of worms stood inside a tree.** It's been moved.

### Checks

All on a desktop computer. The ARM results are the handheld's own program run under emulation, not on a handheld.

* **Every route and check: 195 of 195,** and 195 of 195 with the memory and arithmetic checkers on. The fish were made brighter after that. That only changes the drawing, and the plain run was repeated.
* **Every new fish is caught for real in the tests,** in the place and the weather the book gives, by playing the reel.
* **A new route, `gonefishing`,** meets Fathom, walks to Bellwater, lands one and finds it in the tank.
* **Pictures:** all 104 graphics checks pass, one of them new.
* **Packaged replays:** all 103 give the same result in the finished program.
* **Flashing:** 149 places, and nothing flashes.
* **Seeing the traveler:** all six parts of the visibility survey passed.
* **Old saves:** the migration check passed, with new cases for fish from a later version.
* **ARMv7, under emulation:** all 103 packaged replays, 195 of 195 routes and checks, the old saves and the sound all pass.

| `friends` route, big room | 0.998 | 0.9985 |
|---|---:|---:|
| Middle frame, triangles | 15,128 | 15,050 |
| The most in any frame | 23,531 | 25,177 |

That's with an empty tank. With one fish in it, on `gonefishing`, the most was 20,727. A full tank on a real handheld is still to be measured. No child has tried this release yet.

The package's SHA-256 is `b05b234f710e880649f46cfbb3a36e6231aa19686d5b0a835ff930ef046a6697`. The handheld program's is `18a448b645e574b983b46c12eebcd06cd825e8c155a1dec81fff980a1eeb25aa`.

## 0.998 · Something in the Pot

A cooking pot, a page about money, and five shops that hadn't been paying.

![A copper range, a pot of star jam, a great deal of BLORP, and the cookbook](shots/pot/supper.jpg)
![Eight businesses on one page](shots/pot/money.png)

* **Ten dishes** from ten ingredients, in any order. A wrong guess costs nothing. Each dish does one thing until sunrise, and the last does them all.
* **An order a day** from somebody in the village, only ever for something the traveler could make.
* **All eight businesses on one page:** what to pay, what it adds each day, and how many days until it's paid for itself.
* **Better rates.** The table has the best rate each can reach.

| Coins a day, at the most | 0.9975 | 0.998 |
|---|---:|---:|
| Iris's wagon, with all five crew | 17 | 29 |
| The Sugar Mouse | 10 | 20 |
| The Second Bowl | 11 | 21 |
| The Upside-Down Bakery | 12 | 22 |
| The Toast Works | 14 | 25 |
| The Midnight Kitchen | 15 | 27 |
| The Chocolate Tap | 18 | 34 |

The save gains tag `0x200019`. Format 29 stays. An older version won't open a save with that tag, and won't write over it either.

### Found while making it

* **Five shops paid nothing on their own.** Since 0.992, the tills only ran for somebody with a share in Iris's wagon, the inn or the Sugar Mouse. Anybody whose only share was in Saltwake, Bellbough, Hushwater, Emberfall or King's Rest got nothing back. The old tests filled the jar directly, so they never noticed. A permanent test now takes each of the eight for a walk by itself. Travelers who missed out get one full jar.
* **The giggle pie didn't make anybody jump higher.** The words were there and the jump wasn't. Every dish is now tested by doing the thing it's for.
* **Old numbers in old tests.** The new rates meant changing the expected coins in six test files and one replay. Each new number was worked out from the new rates.
* **A notice that wouldn't fit.** Marn's was longer than a notice can be. The check for that caught it.

### Checks

All on a desktop computer. The ARM results are the handheld's own program run under emulation, not on a handheld.

* **Every route and check: 193 of 193,** and 193 of 193 again with the memory and arithmetic checkers on. After that, two sounds were added. The sound check, the cooking and money checks and `potluck` were run again.
* **A new route, `potluck`,** starts with an empty larder, buys what it needs from Vico, makes a mess, sends one dinner out, eats another and reads the money page.
* **Pictures:** all 103 graphics checks pass, one of them new. The first run failed on the oldest replay. Its checker still wanted the wagon's old rate.
* **Packaged replays:** all 102 give the same result in the finished program.
* **Flashing:** 141 places, and nothing flashes.
* **Seeing the traveler:** all six parts of the visibility survey passed.
* **Old saves:** the migration check passed, with two new cases for a pot from a later version.
* **Sound:** the plop and the blorp can both be heard and neither is loud.
* **ARMv7, under emulation:** all 102 packaged replays, 193 of 193 routes and checks, the old saves and the sound all pass.

| `friends` route, big room | 0.9975 | 0.998 |
|---|---:|---:|
| Middle frame, triangles | 14,860 | 15,128 |
| The most in any frame | 22,174 | 23,531 |

No child has tried this release yet.

The package's SHA-256 is `710537935cdd97c5862498902f756eec17c590b89a0deaad11fa0a744727e169`. The handheld program's is `4d481e4c6cfebfcbdf86dd9b4a577993138dd6777e02f6fdbf1eff040d05c863`.

**No physical test.** The handhelds are still unplugged, at the owner's request. Nothing here has been measured on a Tekko, and there are no frame rates to report.

## 0.9975 · Best Behavior

The owner looked at the four animals in 0.997 and asked for another detailed pass over the models, the movement and the actions. All four were made again from nothing. The rooms, the words, the hearts and the lessons are as they were.

![Stellum, Claude, Sasha and Andarna](shots/pets/faces.jpg)
![Claude stretching, Claude washing, Sasha bowing and a walk in the woods](shots/pets/moves.jpg)

* **One skin each.** The first ones were made of balls and sticks. These have a smooth body with colors that fade into one another, fur or feathers growing out of it, and eyes with lids.
* **Smooth changes.** Sitting down, lying down and rolling over are movements now. Before, they were swaps.
* **Proper steps.** Claude walks one foot at a time. Sasha walks, trots and gallops, and she gets up to turn round.
* **New things to do.** Claude sits, naps, stretches, sneezes, shuts both eyes slowly and jumps up to things. Sasha sits, naps, bows, shakes, gives a paw and comes to meet you. Stellum ruffles, blushes, bows and sleeps backward. Andarna does push-ups.
* **They notice you,** and Claude notices Stellum flying.
* **What it says is what they do.** In 0.997 it could say that Sasha rolled over while she sat there.

Nothing new is saved. Format 29 stays.

### Found while making it

* A new file was given the name of an old one, `beasts.c`, in the working copy, and the game wouldn't link. The old one was put back from the last release before anything went further. It's unchanged.
* The first version took twice as long to work out each frame as 0.997's animals did. Adding up colors in whole numbers and working out each circle once took that nearly in half.
* Claude's back went bald when he stretched, because the fur pointed along the floor. It points along him now.
* The handheld's compiler found two missing `#include <stdlib.h>` lines that the desktop one had let through. They were added after the desktop runs. The code itself didn't change.
* The cost measurement read an old results file, because the bench won't write over one. The numbers here are from new files.

### Checks

All on a desktop computer. The ARM results are the handheld's own program run under emulation, not on a handheld.

* **Every route and check: 190 of 190,** and 190 of 190 again with the memory and arithmetic checkers on. The first try at that second run reported 190 failures, because the program for it hadn't been built. The script stops and says so now.
* **Pictures:** all 102 graphics checks pass. Two of them had to change first. They counted the flat, bright yellow and orange of the old models, and feathers and fur have shade in them. Stellum still needs as much gold as before, counting the shaded gold. Claude is measured on his face alone now, and needs 1,500 there. The old check was counting some of his cushion. The first run was on a copy of 0.997 by mistake. It's been done again on this version, and the script has to be told which folder now.
* **Flashing:** 141 places, and nothing flashes.
* **Seeing the traveler:** all five parts of the visibility survey passed.
* **Old journeys:** 99 of the recorded routes give exactly the same steps as in 0.997. `friends` differs, because the animals behave differently. `finish` can't be compared by itself in either version, since it carries on from `start`.
* **Words and deeds:** a new permanent check, `wordsAndDeeds`, says hello to each of them until it has heard everything, and checks that they're doing what the words say.
* **Moods:** the animals' check now covers jumping up and down, naps, and every mood they have.
* **ARMv7, under emulation:** all 101 packaged replays, 190 of 190 routes and checks, the old saves and the sound all pass.

| Middle frame, `friends` route | 0.997 | 0.9975 |
|---|---:|---:|
| Big room, triangles | 14,518 | 14,860 |
| Big room, the most in any frame | 20,364 | 22,174 |
| Back yard, triangles | 15,897 | 16,811 |
| Back yard, the most in any frame | 18,554 | 19,310 |

No child has tried this release yet.

The package's SHA-256 is `bc8c0ecf84236e901b6669c484ca860cce92e2acf9520a30fef081c6d216d363`. The handheld program's is `f72f410e55d1e5bc8fd93a8d01765d05d3d73b316903ff2c088c66444008b7b2`.

**No physical test.** The handhelds are still unplugged, at the owner's request. Nothing here has been measured on a Tekko, and there are no frame rates to report. The big room and the yard, close to the animals, are the things to measure first.

## 0.997 · Four New Friends

The owner asked for four animals, with special care over how they look, move and behave, and for a bigger cottage to put them in. Nothing was removed.

![Stellum, Claude, Sasha and Andarna](shots/pets/friends.jpg)
![The big room, the yard, a walk and a page in the Friends book](shots/pets/home.jpg)

* **The big room and the back yard,** through a new door in the cottage with a sign and a trail of paw prints.
* **Stellum** flies between five perches, talks, dances, hangs upside down and rides on your shoulder.
* **Claude** follows the sun round the room and then the fire, washes, flops and comes to be brushed.
* **Sasha** has a dog house, a bowl, a ball she brings back and a lead for walks.
* **Andarna** sits on the Glass Coast and teaches three lessons.
* **Everybody comes close for a conversation,** at their own height. Four new pages in the Friends book, two notices, two floor plans and four new sounds.

There's one new record. Format 29 stays, and profiles from earlier versions load.

### Found while testing

* **When the tide was in, the sea covered the place where you'd stand to talk to Andarna.** She was moved up the beach, and a check now walks all the way round her at both tides.
* Her notice on the board pointed at Hearthvale on the world map. The permanent check that every notice leads somewhere found it.
* The new door first stood where the reading chair goes.
* The big room's plan claimed to have a south door. It has a west one and an east one.
* The Friends book didn't know about any of the four.
* Claude's first words describe his blue eyes, and he had them shut.
* Four animals with every whisker drawn cost more than they needed to from across a room. They have fewer sides at a distance now. The middle frame of the big room went from 19,545 triangles to 14,518, and the yard from 16,583 to 15,897. Brindlewick outdoors is about 39,000 on the same route.

### Checks

All on a desktop computer. The ARM results are the handheld's own program run under emulation, not on a handheld.

- 190 routes and checks pass three times over: natively, with the address and undefined-behavior sanitizers, and as an ARM program. `check5` and `check71` failed at first, for the reasons above, and pass since the fixes. After the last change, to Claude's eyes, the native and ARM runs were done again in full, and the sanitizer run was repeated for the four checks that cover the pets.
- All 101 packaged replays pass in the packaged version.
- 91 earlier routes play out exactly as they did in 0.996. Eight differ: `anotherdawn`, `fardoors`, `glasscoast`, `kingsrest`, `meeting`, `neighbors`, `odyssey` and `treasures`. All eight still finish with everything they set out to do. `friends` is new.
- The flashing detector is clean in 141 places, including the two new places, every mood of the three animals at home, and Andarna on her rock.
- Every picture check passes, with a new one that looks for each animal's own colors. Every visibility route matches full geometry. The first run of that didn't, because the program it compares with was out of date.
- The four new noises can each be heard, and none is loud enough to make anybody jump.

No child has tried this release yet.

`First-Light.tar.gz` is 30,313,275 bytes, SHA-256 `dae7ef20a9ed182e6cc44d176adc7b21f36cb88874dfb6c667ce20c08943b7ed`. The ARM program inside is `385c28e59f538b61d310414c9f8232a830a959e8111c7ed4006d12d8fd53c421`.

**No physical test.** The handhelds are still unplugged, at the owner's request. Nothing here has been measured on a Tekko, and there are no frame rates to report. The yard with Sasha close by is the thing to measure first.

## 0.996 · Whatever the Weather

The owner asked for more music, and weather that changes how a place looks and sounds. A later request added a bell sound for the waybells. Nothing was removed.

![A week of weather](shots/weather/week.jpg)
![The musical box](shots/weather/box.jpg)

* **Snow, fog, wind and far-off thunder,** on a calendar of fifteen days, with their own versions by the sea, in the woods, in the gully and in King's Rest.
* **Izzy Barr's weather station:** a book of seven skies, a hen with a true forecast, a bench for waiting on, a snowman and an umbrella.
* **Fifteen new tunes,** 56 in all and a little over 85 minutes, and a musical box that plays the ones you've heard.
* **Snow lies on the ground, the roofs and the trees,** and you leave footprints in it.
* **Every waybell rings,** three times, and no two neighboring stops share a note. The one where you arrive answers.
* **Two more notices** on the board and the Side page.

There are four new records. Format 29 stays, and profiles from earlier versions load.

### Found while testing

* Izzy's first words were too long for the speech box.
* The snow tune began before there was any snow lying.
* A page for thunder could be filled before the thunder was heard.
* **Walking about with no idea that Izzy existed gave you experience for the weather.** That changed the totals in 18 older tests, and they were right. Skies seen early are still kept for the book, and the reward comes with the umbrella.
* The heap of snow is only there in snow, so the check that every place can be reached has to look on a snowy day.
* The waybells borrowed one low note from the village bell, and it was easy to miss.
* Snow lay on the ground and not on anything else.

### Checks

All on a desktop computer. The ARM results are the handheld's own program run under emulation, not on a handheld.

- 188 routes and checks pass three times over: natively, with the address and undefined-behavior sanitizers, and as an ARM program. `check84` failed the first native and sanitizer runs, and both pass since the fix.
- All 100 packaged replays pass in the packaged version.
- 96 of 98 earlier routes play out exactly as they did in 0.995. `odyssey` and `sail` differ, because Saltwake has its own weather now, and both still finish. `weatherbook` is new.
- The flashing detector is clean in 136 places. All 56 tunes, about 85 minutes of them, pass the sound check, natively and on ARM.
- Every picture check passes. They found a real fault first: umbrellas stayed up in close conversations and covered faces. They come down for a chat now.
- Two color tests moved a little, because it rains and clouds over in the wood now. A moth's wings and a pig's back are each a shade grayer than in the dry. Both still have to cover the same area as before.
- `tests/shard.py` is new. It runs the picture checks in parts, side by side, with nothing left out.
- Nine ARM checks aborted the first time because the computer's temporary disk was full. All nine passed when run again.

No child has tried this release yet.

`First-Light.tar.gz` is 30,227,184 bytes, SHA-256 `e7e0105cc4c5b7beda8ba6e50e081b76bce176380be5aef43b0407f1d9cbbdb1`. The ARM program inside is `46a10fe8dc008a1aa776aadac3f6e13cdf1c71d27eae20b7ddd243326534afce`.

**No physical test.** The handhelds are still unplugged, at the owner's request. Nothing here has been measured on a Tekko, and there are no frame rates to report. Snowy days use three extra shader programs, which is the first thing to measure when one comes back.

## 0.995 · Finders Keepers

The owner asked for weapons, unique items and collections worth hunting for, and then for the room that shows them to live up to its name. Nothing was removed.

![The Treasure Cellar](shots/treasures/hall.jpg)
![The four arches](shots/treasures/arches.jpg)
![Hiding places](shots/treasures/hunt.jpg)
![Socks](shots/treasures/socks.jpg)

* **The Treasure Cellar.** A hall under the cottage with twelve stands, four arches, a bell tree, a sock line, a fountain, Velvet and visitors.
* **Twelve treasures** in twelve places, each with its own small gift.
* **Four weapons**, one of each kind, each at the end of a trail of three clues. The old four are as good as they were, and both stay in the pack.
* **Three collections of eight**, each with something to see at home when it's finished.
* **Frost, Glow and the bell maul have work to do outside a fight.** The maul's quick swing comes round a little sooner too.
* **Six more notices**, a floor plan and marks on the maps.

There are three new records. Format 29 stays, and profiles from earlier versions load.

### Found while testing

* **Some chapters lost their way indoors.** From Owlhold, and from the older rooms, later chapters only said "Explore the valley". Now all 45 chapters are asked for a direction from every place, at six stages of the story, on every test run.
* A small pool in Saltwake lay across a guided road. The guides go round pools now.
* A post that wants walking round stood too close to a wall, and another place for it blocked a road.
* A pool on the Glass Coast lay across the way to the raft.
* **The chalk pictures were inside their stones.** The game said "There's a picture" and there wasn't. Every test had passed. Now the drawing floats off the stone, and a check looks at each hiding place from where a child would stand.
* A full stand still said "An empty stand".
* The hatch and the ferry ticket had two colors on one surface and would have flashed. The detector looks at all of these now, and fails if the old ticket is put back.

### Checks

* All 186 routes and check groups passed on the plain build, under ASan and UBSan and on ARMv7 under QEMU, with all 99 packaged replays. Migration, sound, assets, conversations, poses and storage failures passed too.
* **Two new recorded routes.** One goes under the rug for the first time. The other finds all four weapons, all twelve treasures and all twenty-four small things, and brings them home. A third check walks a full cellar.
* **Every hiding place** can be reached, opened and seen from where a child would stand. None is across a road.
* **Chapters know the way from everywhere.** About 14,300 directions are checked on every run.
* Of the 95 earlier recorded routes, 77 behave exactly as in 0.994. The other 18 walk round the new pools, rocks and stones.
* All picture checks passed, every visibility route matched full geometry, and `flicker` found nothing flashing in 129 places.

No child has tried this release yet.

The package is 30,143,393 bytes, SHA-256 `88ca30528e02e1139ab054670a00f248d2d7944967ef953981054d21f0ad07c8`. The ARM executable is `50f0adc5eb5994bc7ee8f9d9ba25738ab37abf9aae9998cf81cf59867fa88e02`.

**No physical test.** The handhelds were unplugged while this was made, at the owner's request. Nothing here has been measured on a Tekko, and there are no frame rates to report. The full cellar draws up to about 32,000 triangles, which is less than the busiest places outdoors. That's a desktop count and not a promise about speed.

## 0.994 · Wild Things

The owner asked for more kinds of wildlife, more of it, and more hostile creatures where they belong. Nothing was removed.

![Eight wild neighbors](shots/wild/neighbors.jpg)
![Snaffle Gully](shots/wild/gully.jpg)
![Afterwards](shots/wild/supper.jpg)

* **Eight new animals** in 33 places, each with one thing it does, a page in the book and a frame at Ivi's.
* **Thirty more of the older ones**, some in regions that had none.
* **Snaffle Gully.** Four new opponents, one of them a boss, behind a signed gate off the road. One hot supper settles it with nobody hurt.
* **A bigger notice board.** Chapters and side notices have a 64-bit word each. It was full.
* **A 28th waybell**, a stop on the world map, a floor plan, two side adventures and twelve pages in the book.

There are ten new records. Format 29 stays, and profiles from earlier versions load.

### Found while testing

* Inside the gully the story's needle pointed at somebody in Brindlewick, with no way shown. It points at whatever's next in the gully now, or the way out.
* Ma threw her socks from wherever she stood, so she hardly ever walked under the washing. The one trick in the fight seldom worked. She comes after you now.
* Pocket stood behind a rock nobody could walk through.
* Ivi's frames blocked the path past the house. They have their own stand now.
* The Snaffles' tents had two colors on one surface and would have flashed. `flicker` caught it.
* An older check looked for every owl, goose and ibex in Hearthvale. It follows each one to its own region now, and is stricter for it.

### Checks

* All 182 routes and check groups passed on the plain build, under ASan and UBSan and on ARMv7 under QEMU, with all 97 packaged replays. Migration, sound, assets, conversations, poses and storage failures passed too.
* **Three new routes.** One meets all eight neighbors. One goes into the gully with no sword and one trout. One fights its way to Ma, drops a sheet on her and sends everything home.
* **Nothing crosses the gold line** in 30 seconds of trying, at three places in all three modes, and nothing can be hit from behind it.
* Each sheet catches whoever's under it and nobody else. The twins come once. Losing costs nothing. A full bag loses nothing. Nothing pays twice.
* Every page, notice, map and bell in the game was checked again by the permanent discovery test.
* Of the 92 earlier recorded routes, 86 have exactly the same input as in 0.993. The other six walk past Ivi's house and step round the new frames.
* All picture checks passed. All 46 visibility routes matched full geometry, and `flicker` found nothing flashing in 102 places.

No child has tried this release yet.

The package is 29,283,647 bytes, SHA-256 `a2d671d2a2625a3289d41cd4d0aca1c77af15c461308ae6e224d2443b1f7356e`. The ARM executable is `c3a95c4eac78f5abf166aa779e860cf7036adfcfe546750853b4a37bb11a1004`.

### Physical 0.994

On the original Tekko, from staging, with temporary profiles. 480×360 world, 640×480 interface. Times are in milliseconds, for frames in play. The first row is a whole recorded journey, from a new traveler to an empty heap. The rest are turning round on the spot.

| Place | Frames | Median | p95 | p99 | Worst | FPS | Over 50 ms | Peak memory |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [The whole supper route](../benchmarks/tekko/0.994-supperwalk-480.csv.gz) | 2,449 | 18.15 | 36.32 | 37.07 | 42.06 | 47.62 | 0 | 48,812 KiB |
| [Snaffle Gully, among the Snafflers](../benchmarks/tekko/0.994-fight-480.csv.gz) | 797 | 18.14 | 18.37 | 19.07 | 29.34 | 55.09 | 0 | 47,916 KiB |
| [Snaffle Gully, after supper](../benchmarks/tekko/0.994-supper-480.csv.gz) | 797 | 18.14 | 18.31 | 19.00 | 19.23 | 55.14 | 0 | 47,852 KiB |
| [The White Spine, by the ibex](../benchmarks/tekko/0.994-spine-480.csv.gz) | 797 | 18.14 | 18.52 | 25.00 | 36.32 | 54.62 | 0 | 47,680 KiB |
| [Greywater, by the frogs](../benchmarks/tekko/0.994-frogs-480.csv.gz) | 797 | 18.14 | 36.19 | 36.37 | 37.27 | 51.21 | 0 | 47,920 KiB |
| [King's Rest, by the pigeons](../benchmarks/tekko/0.994-crowns-480.csv.gz) | 797 | 18.14 | 18.34 | 19.11 | 24.53 | 55.11 | 0 | 47,724 KiB |

The journey averages 41 FPS in Hearthvale and Windmere, and 55 in the gully and on the Spine. Its longest save took 2.0 ms. The fight with Ma and most of the new animals haven't been played through on the handheld.

0.994 was then installed. The unit was idle and its saves were backed up first. All 101 packaged files matched, every save was identical afterwards, and 0.993 is kept under `.pre-0994`.

## 0.993 · Nobody Ever Knocks

The second half of the doors the owner asked for: three each in Emberfall, Hushwater and King's Rest, with people, purpose and no plain rooms. Nothing was removed.

![Signs in Emberfall, Hushwater and King's Rest](shots/visits/signs.jpg)
![Nine rooms](shots/visits/rooms.jpg)
![Five books with moons on](shots/visits/books.jpg)
![Nibble's counter](shots/visits/kitchen.png)

* **Nine furnished rooms**, each with somebody in it, its own colors and one thing to do as often as you like.
* **Seven things to work out.** Four of them move by themselves: a toaster, seven bubbles, an old newt's eye and three wind-up toys. None can be lost. Each pays 20 coins once.
* **A portrait of whoever's playing**, with their own hair, skin and coat.
* **Three more shops to own part of**, at the same counter as the first three.
* **A picture sign and a mat at each door.** The notice waits for each town in turn. The Side page, the maps and the needle all know about them.

There are four new records. Format 29 stays, and profiles from earlier versions load.

### Found while testing

* Two of the doors in Emberfall were on the backs of their houses, with the sign on a blank wall. Every map and rule had been happy with that. A picture wasn't. They're at the front now.
* A pillar under the warm pipe in King's Rest stood in front of the Chocolate Tap. The pillars are spaced differently.
* Old Moss could catch somebody twice with one look, if they picked the next blanket up straight away. He looks away now.
* The notice board has room for 64 chapters and side adventures, and there are now exactly 64. It has to be made bigger before anything else goes on it. That's the first job in 0.994.

### Checks

* All 177 routes and check groups passed on the plain build, under ASan and UBSan and on ARMv7 under QEMU, with all 94 packaged replays. Migration, sound, assets, conversations, poses and storage failures passed too.
* **One new route** goes through the story as far as King's Rest and finishes all nine rooms by the front door. It pulls the toast too soon and fidgets on the cross first.
* **Every pair of things to do in each room** was tried in turn, before and after. Every line fits its box and nothing is paid for twice.
* The toaster was tried at every stage, the toys in both orders, and every bubble comes within reach. Standing still in front of Old Moss is always safe.
* Every door leads out onto open ground. All nine rooms were flooded for dead ends.
* All 92 earlier recorded routes have exactly the same input as in 0.992.
* All picture checks passed. All 43 visibility routes matched full geometry, and `flicker` found nothing flashing in 101 places. The fullest new room drew 11,089 triangles on its route.

No child has tried this release yet.

The package is 28,519,979 bytes, SHA-256 `e338e83eb4a42cde96052d5953d7c659cd8734c8b9608e5fdc0f47d6d62b1c5a`. The ARM executable is `f408f252d08eae9831716ca45fcdbd645288b52c217614b0bd0cefc1ad565b71`.

### Physical 0.993

On the original Tekko, from staging, with temporary profiles, turning round on the spot. 480×360 world, 640×480 interface. Times are in milliseconds, for frames in play.

| Place | Frames | Median | p95 | p99 | Worst | FPS | Over 50 ms | Peak memory |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [Emberfall](../benchmarks/tekko/0.993-ember-480.csv.gz) | 787 | 18.14 | 18.34 | 18.99 | 19.09 | 55.13 | 0 | 47,712 KiB |
| [Hushwater](../benchmarks/tekko/0.993-hush-480.csv.gz) | 787 | 18.14 | 18.30 | 19.04 | 25.78 | 55.10 | 0 | 47,764 KiB |
| [King's Rest](../benchmarks/tekko/0.993-city-480.csv.gz) | 787 | 18.14 | 18.30 | 19.14 | 31.14 | 55.08 | 0 | 47,860 KiB |
| [Hats for Chimneys](../benchmarks/tekko/0.993-hat-480.csv.gz) | 787 | 18.14 | 18.25 | 18.98 | 19.09 | 55.13 | 0 | 48,020 KiB |
| [The Newt Nursery](../benchmarks/tekko/0.993-newt-480.csv.gz) | 787 | 18.14 | 18.26 | 19.01 | 19.16 | 55.13 | 0 | 47,824 KiB |

These are short looks round, not walks. The new doors and puzzles haven't been walked through on the handheld, and no save was timed. The display proof passed.

0.993 was then installed. The unit was idle and its saves were backed up first. All 98 packaged files matched, every save was identical afterwards, and 0.992 is kept under `.pre-0993`.

## 0.992 · Do Come In

The owner asked for more of the buildings to open, with people inside, something to do and no plain rooms. Seven do, four in Saltwake and three in Bellbough's Common Tree. Nothing was removed.

![Four painted signs in Saltwake](shots/callers/signs.jpg)
![Six of the seven rooms](shots/callers/rooms.jpg)
![Round doors in the Common Tree](shots/callers/bellbough.jpg)
![Madder's counter](shots/callers/bakery.png)

* **Seven furnished rooms**, each with somebody in it, its own colors and one thing to do as often as you like.
* **Five small puzzles**: a knot, three fussy crabs, a cat and a tide, three lost echoes and a tune on four bells. Each pays 20 coins once. A wrong answer costs nothing.
* **Two more shops to own part of.** They share the Sugar Mouse's counter and its rules. A jar fills while the traveler is out.
* **A painted sign over each door**, lamps and a mat. The notice board, the Side page, the maps and the needle all know about them.

There are three new records. Format 29 stays, and profiles from earlier versions load.

### Found while testing

* A story nobody had begun could put its map star one place short of where it leads. It depended on how many areas the game has, so seven more rooms gave it away. It stops at the right place now.
* The new rooms' own maps showed the words and symbols from the brass vault. Each has its own sheet, and a test names any room that hasn't.
* The first signs hung behind a lantern, a window and a soup pot. All the tests had passed. The doors in the tree moved, and the signs went up over the doors.
* The flashing check never looked at Saltwake's houses or the Common Tree, and it measured every other country against Hearthvale's ground. It covers both now and uses the right ground. A fault painted onto the door mats on purpose was caught at all seven.
* The migration test used area 70 to stand for a place from a later version. That's a bakery now. It works out the next unused number for itself.

### Checks

* All 175 routes and check groups passed on the plain build, under ASan and UBSan and on ARMv7 under QEMU, with all 93 packaged replays. Migration, sound, assets, conversations, poses and storage failures passed too.
* **Two new routes** start on a first morning. One walks to Saltwake and one to Bellbough, and they finish every puzzle through the front door, wrong answers first.
* **Every pair of things to do in each room** was tried in turn, before and after its puzzle. Every line fits its box and nothing is paid for twice.
* Every door leads out onto open ground, facing away from the wall. All seven rooms were flooded for dead ends.
* The four doors in Saltwake were reached on foot by the needle from Brindlewick.
* The recorded routes have the same input as in 0.991, except `sail` and `odyssey`, which pass more rows on a longer list.
* All picture checks passed in one run. All 42 visibility routes matched full geometry, and `flicker` found nothing flashing in any room or beside any door. The fullest new room drew 11,900 triangles on its route.

No child has tried this release yet.

The package is 28,032,136 bytes, SHA-256 `df7081d06cfcaadb97430c69d37bc90e0408b8554c66afeb724f1319586516fc`. The ARM executable is `908b4c46b4cb8896f538777657a5fa9b93111fdf1681fccf66ff1222e47759c5`.

### Physical 0.992

On the original Tekko, from staging, with temporary profiles. 480×360 world, 640×480 interface. Times are in milliseconds, for frames in play.

| Route | Frames | Median | p95 | p99 | Worst | FPS | Over 50 ms | Peak memory |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [Inside the Common Tree, turning round](../benchmarks/tekko/0.992-bough-480.csv.gz) | 787 | 18.14 | 19.07 | 36.21 | 43.67 | 53.61 | 0 | 47,652 KiB |
| [Saltwake square, turning round](../benchmarks/tekko/0.992-salt-480.csv.gz) | 787 | 18.14 | 18.36 | 19.20 | 36.24 | 54.78 | 0 | 47,448 KiB |
| [The Second Bowl, turning round](../benchmarks/tekko/0.992-bowl-480.csv.gz) | 487 | 18.14 | 18.31 | 19.01 | 19.36 | 55.13 | 0 | 47,728 KiB |
| [The Right Shell, turning round](../benchmarks/tekko/0.992-shell-480.csv.gz) | 487 | 18.14 | 18.30 | 18.99 | 19.02 | 55.13 | 0 | 48,128 KiB |
| [From a first morning to three doors in Bellbough](../benchmarks/tekko/0.992-tree-480.csv.gz) | 3,546 | 18.14 | 36.15 | 36.35 | 37.52 | 51.83 | 0 | 49,040 KiB |

In the last route, Bellbough's paths averaged 47.4 FPS, Blackroot 49.2 and all three rooms 55.1. The longest save took 1.39 ms and the display proof passed.

0.992 was then installed. The unit was idle and its saves were backed up first. All 97 packaged files matched, every save was identical afterwards, and 0.991 is kept under `.pre-0992`.

## 0.991 · Quick Ways Round

The owner asked for four things: stop the flashing round the porch, travel quickly between places already found, make the rooms worth looking at, and be certain that nothing to do can go missing from the lists and maps. Nothing was removed.

![A waybell on its post in Brindlewick](shots/bells/waybell.jpg)
![Ring for where?](shots/bells/ring.png)
![Six rooms](shots/bells/rooms.jpg)
![The Side page in the quest list](shots/bells/side.png)

* **Twenty-seven waybells**, one for each place on the world map. Find a place once, then ring any bell to go there. The traveler has to be standing at a bell.
* **A Side page** in the quest list with every side adventure, open and finished. Each open one has a place on the map and a needle to it.
* **Six furnished rooms** in Brindlewick, with wallpaper, coats, plants, moving things and one more thing to do in each: mix a bag, taste the stew, visit the paper village, wave the feather, try on a hat and sit down for tea.
* **No more flashing.** The porch and the wheelbarrow had surfaces lying in exactly the same place. So did other things nobody had reported.
* **Less work for each corner drawn**, everywhere in the game.

There's one new record. Format 29 stays, and profiles from earlier versions load.

### Found while testing

* Looking for flashing across the whole game found it well beyond the porch. The depth buffer now has 24 bits as well.
* Pools of lamplight hid each other where they crossed. You could see the edge of one on Tor's floor. They add up properly now.
* The first bell in Brindlewick stood on three work stops, so **A** rang it when somebody wanted to deliver a parcel. It was moved.
* The way in to the Low Crypt was blocked for somebody arriving by bell.
* A side adventure could be on the notice board with nowhere to go on the map. The new check found it.

### Checks

* All 172 routes and check groups passed on the plain build, under ASan and UBSan and on ARMv7 under QEMU, with all 91 packaged replays. Migration, sound, assets, conversations, poses and storage failures passed too.
* **Every bell to every other bell**, 702 journeys, each ending on open ground with a way to walk on. A place that hasn't been found refuses.
* **Nothing goes missing.** For every side adventure the check looks at the notice board, the Side page, the needle and the map, and fails with the name of whatever can't be found. It's part of the ordinary tests from now on.
* **`flicker`** looks for surfaces sharing a plane in the village, the cottage, the club, the landmarks and every room. It's part of the ordinary tests too, and 0.999 runs it over everything again.
* The six rooms were flooded from the door in three states, so nothing in them can trap anybody or block a thing to do.
* The recorded routes have the same input as in 0.99, except `listener`, `sail` and `odyssey`, which pass one more row on a longer list.
* All picture checks passed. All 40 visibility routes matched full geometry. Two picture limits moved. The six rooms may now draw 20,000 triangles instead of the 14,000 set while they were bare; the fullest draws 17,700. The goose's shadow is measured two pixels higher up the wall.

No child has tried this release yet.

The package is 27,830,534 bytes, SHA-256 `5461ccba5618e1d910cfafaff9ac15e2ce1601bddfa7d95f1e071378ab3cf081`. The ARM executable is `f91bb28a4e4b8452c3fd49c8e4c795e1deb67773ad79adfb40f16e350c8c5467`.

### Physical 0.991

On the original Tekko, from staging, with temporary profiles. 480×360 world, 640×480 interface. Times are in milliseconds, for frames in play.

| Route | Frames | Median | p95 | p99 | Worst | FPS | Over 50 ms | Peak memory |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [Around a finished cottage](../benchmarks/tekko/0.991-yard-480.csv.gz) | 1,075 | 18.18 | 36.33 | 37.06 | 37.31 | 44.80 | 0 | 47,536 KiB |
| [Turning round east of the green](../benchmarks/tekko/0.991-spin-480.csv.gz) | 787 | 18.18 | 36.30 | 36.89 | 37.30 | 45.29 | 0 | 47,616 KiB |
| [Ring in Brindlewick, arrive in Blackroot, look round](../benchmarks/tekko/0.991-ring-480.csv.gz) | 573 | 18.16 | 36.30 | 36.47 | 45.28 | 46.90 | 0 | 47,672 KiB |
| [The sweet shop, turning round](../benchmarks/tekko/0.991-shop-480.csv.gz) | 564 | 18.14 | 18.34 | 18.99 | 19.12 | 55.13 | 0 | 47,576 KiB |
| [The cat hotel, turning round](../benchmarks/tekko/0.991-hotel-480.csv.gz) | 564 | 18.14 | 18.29 | 19.00 | 19.19 | 55.13 | 0 | 47,752 KiB |

The first route is the same input as in [0.99](#physical-099), where it ran at 42.77 FPS. The second is the busiest view in the village. [0.99 on the same day](../benchmarks/tekko/0.991-spin-before-480.csv.gz) managed 43.56 there. With the graphics chip timed on its own, the middle frame went from 22.4 to 21.1 ms. Brindlewick still can't hold 55. In the ring route, the 64 frames beside the bell averaged 36.4 FPS and Blackroot 48.7.

The longest save took 1.14 ms and the display proof passed.

0.991 was then installed. The unit was idle and its saves were backed up first. All 95 packaged files matched, every save was identical afterwards, and 0.99 is kept under `.pre-0991`.

## 0.99 · Muddy Knees

The owner asked for gardening, hunting and prospecting to be real skills. Burdock has started a club that teaches all three, a minute's walk from where the game begins. Nothing was removed.

![Four beds, with a row of laughing gourds](shots/trades/patch.jpg)
![A rock with two numbers on it](shots/trades/knock.png)
![A hare beside the path](shots/trades/hare.jpg)

* **Gardening.** Four beds and five plants, each with something it likes that you have to work out.
* **Prospecting.** Six rocks, each a small puzzle in counting steps, and twelve odd treasures.
* **Tracking.** Five trails of footprints to match against the club book. Whoever made them is standing at the end. Nobody is ever hurt.
* **Three things to make, a book to fill and an election.** The three trades have ranks under Skills, once you've joined.
* The notice board has a card for the club, and it's on the village map from the first morning.

There are five new records. Format 29 stays, and profiles from earlier versions load.

### Found while testing

* The rock over the river was five steps from a hollow wolf. It's now more than 15 m from any of them.
* The gourds were laughing with their backs to you.
* The beds followed the slope of the hill, and the soil went through the planks. They're level now.
* A hare who was supposed to be watching wasn't drawn at all. Everybody at the end of a trail is there now, and stays until you walk on.

### Checks

* All 170 routes and check groups passed on the plain build, under ASan and UBSan and on ARMv7 under QEMU, with all 91 packaged replays. Migration, sound, assets, conversations, poses and storage failures passed too.
* **`muddyknees`** joins with an empty purse on the first morning, plants two beds, opens a rock, follows the hare and sells what she left, all with the buttons.
* The checks beside it grow all five plants both ways, open every rock three days running, walk every trail to the end, take wrong turns with and without soft boots, make all three things and win the election.
* Five knocks are enough to find the hollow wherever it is, for somebody who thinks about each one. The check tries all 24 places.
* Saves that couldn't have happened are refused, such as a marrow grown by somebody who couldn't have bought the seeds.
* The recorded routes have the same input as in 0.98, except that `sail` and `odyssey` press down again on a longer list of places.
* All picture checks passed, with a new one for the club. All 40 visibility routes matched full geometry.

### What the club costs to draw

Triangles in each frame while turning around on the spot, on Linux.

| Where | 0.98 | 0.99 |
|---|---:|---:|
| Where the game begins, average | 32,604 | 33,150 |
| Where the game begins, busiest frame | 49,676 | 49,676 |
| Beside the four beds, all full, average | 27,598 | 30,871 |
| Beside the four beds, all full, busiest frame | 44,269 | 47,575 |

No child has tried this release yet.

The package is 27,795,326 bytes, SHA-256 `000c305c75fb2b77aca03572db2c9dd4774d6364ee99524ccfb71732511cc176`. The ARM executable is `c4422dc8de4bc873e38dce3a7fa84485c0d456ef803d2be60482788e07df8ca8`.

### Physical 0.99

On the original Tekko, from staging, with temporary profiles. 480×360 world, 640×480 interface. Times are in milliseconds, for frames in play.

| Route | Frames | Median | p95 | p99 | Worst | FPS | Over 50 ms | Peak memory |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [Around a finished cottage](../benchmarks/tekko/0.99-yard-480.csv.gz) | 1,075 | 18.18 | 36.34 | 37.20 | 37.42 | 42.77 | 0 | 47,596 KiB |
| [Turning around beside the four beds, all full](../benchmarks/tekko/0.99-patch-480.csv.gz) | 549 | 18.15 | 36.33 | 37.05 | 37.18 | 46.85 | 0 | 47,596 KiB |
| [`muddyknees`](../benchmarks/tekko/0.99-muddyknees-480.csv.gz) | 879 | 18.16 | 36.27 | 37.01 | 44.06 | 48.24 | 0 | 47,624 KiB |

The first route is the same input as in [0.97](#physical-097), where it ran at 43.45 FPS. Three people, their belongings and the club have cost 0.7 FPS there, even after the lighter drawing in 0.98. The middle of the green wasn't measured again. The longest save took 1.36 ms and the display proof passed.

0.99 was then installed, going straight past 0.98. The unit was idle and its saves were backed up first. All 95 packaged files matched, every save was identical afterwards, and 0.97 is kept under `.pre-099`.

## 0.98 · Room for Two

The owner asked for somebody to marry who'd live at the cottage and help with the garden, by way of a small, funny side story. Three newcomers have moved to Brindlewick. Nothing was removed.

![A party on the green](shots/newcomers/party.jpg)
![A goose with a rolling pin](shots/newcomers/gooseCaught.jpg)
![Juniper beside the kitchen garden](shots/newcomers/garden.jpg)

* **Nine favors** for three people: pies, a goose, a torn map, three flags, a tune on three pedals and an audience.
* **One question, asked either way.** "Get married" and "best friends" lead to the same party and the same help.
* **A party in six pages** with Orrin, Marn, Talla, Fen, Len, the other two newcomers and Tor in a chair with very big wheels.
* **A housemate** who picks and plants the garden at sunrise, talks, and has something small for you once a day.
* The notice board has a card for them once the bell is mended, and all three are on the village map from the start.
* **Weather you can look at.** A rainbow stands over the northern hills for about an hour after a daytime shower. On breezy days petals and leaves drift across the road. Both follow the clock, so nothing new is saved.
* **A lighter Brindlewick.** People, hares and trees use plainer shapes at a distance, and trunks too far away to cover a pixel are skipped.

![A rainbow over the watchtower after the rain](shots/newcomers/rainbow.jpg)

There's one new record. Format 29 stays, and profiles from earlier versions load.

### Found while testing

* The goose, the map corners and the flags disappeared as soon as you talked to them, because the favor was over. They stay until the page is closed.
* You could walk through the pie cart, the desk and the horn. They're solid now, and nobody's daily walk goes through them.
* The three newcomers had pushed the ways out off the bottom of the village map. People come first there now, and the ways out are last again.
* A hare on the far side of the green cost more to draw than a person. It has a plain shape beyond nine steps.

### Checks

* All 168 routes and check groups passed on the plain build, under ASan and UBSan and on ARMv7 under QEMU, with all 90 packaged replays. Migration, sound, assets, conversations, poses and storage failures passed too.
* **`newcomers`** plays eight of the nine favors with the buttons, from the first morning with no coins.
* The checks beside it do the ninth, then ask the question of all three people both ways, prepare the party, turn its pages and check the next morning: a ripe garden, an unripe one and a full pantry. Saves that couldn't have happened are refused.
* The recorded routes have the same input as in 0.97, except that `sail` and `odyssey` press down a few more times on a longer list of places.
* All picture checks passed, with a new one for the newcomers and the party. All 39 visibility routes matched full geometry.

### What the village costs to draw

Triangles in each outdoor frame, from the same two recorded inputs on Linux. The handheld starts missing its screen refresh somewhere above 38,000.

| Where | 0.97 | 0.98 |
|---|---:|---:|
| Long Road, average | 23,329 | 22,649 |
| Long Road, busiest frame | 45,680 | 45,365 |
| Turning around on the south lane, average | 36,500 | 35,549 |
| Turning around in the square, average | 39,700 | 40,015 |

So the lane and the road are a little lighter and the square is about the same, with three more people and their things in it. Frame rates have to come from a Tekko.

This release never ran on a Tekko. The original went straight from 0.97 to [0.99](#physical-099). There are no frame rates for the party on real hardware, and no child has tried it.

The package is 27,771,462 bytes, SHA-256 `7bb1d0877a4e29617a813efa98e3343227cec6f4aa867078fa2b3df9f15203fd`. The ARM executable is `bcba46a57366130f8104c7e73bfe4b5f58f4b1f069228c4bb65b089dca67a69e`.

## 0.97 · Room to Grow

The cottage was the same small house from the day Orrin handed over the key. Now Talla has plans for it. Nothing was removed, and a cottage nobody has built on looks exactly as it did.

![Talla's plans, with a sky blue wall and a plum roof](shots/cottage/plans.png)
![The porch, the swing, the flower boxes and the lamps](shots/cottage/porch.jpg)
![The loft](shots/cottage/loft.jpg)
![The sunroom](shots/cottage/sunroom.jpg)

* **Seven pieces of work**, 610 coins in all: window boxes, paint, path lamps, a weathervane, a porch, a loft and a sunroom. Each asks before it takes any money.
* **Twelve colors.** Six for the walls and six for the roof, free to change once the paint is bought.
* **The loft** has a telescope, a bed that bounces and ten hooks for something from each big opponent.
* **The sunroom** has four pots. Three waterings grow a plant, and a grown one gives something small each day.
* The drawing on the plans shows a piece of work before it's paid for.
* The notice board points at the plans once the traveler has the cottage. Both rooms have maps.

There's one new record. Format 29 stays, and profiles from earlier versions load.

### Found while testing

* The cottage's new drawing was first uploaded in the middle of a walk. The check that nothing is loaded on a road caught it. It's now prepared with the village while the game loads.
* A missing header in the sunroom's drawing got past the desktop compiler. The ARM one refused it.
* The easel stood close enough to the door to answer **A** for somebody on the way out. It was moved.

### Checks

* All 166 routes and check groups passed on the plain build, under ASan and UBSan and on ARMv7 under QEMU, with all 89 packaged replays. Migration, sound, assets, conversations, poses and storage failures passed too.
* **`roomtogrow`** plays from the first morning to a new cottage with 61 coins. It buys the paint, earns ten coins from Pip's breakfast machine and comes back for the window boxes.
* The checks beside it buy all seven with the buttons, save after each, climb to the loft, sit on the swing and water four pots for four days. Saves that couldn't have happened are refused.
* The cottage door, the garden and the forge can still be reached with everything built. Nobody's daily walk goes through the porch.
* The recorded routes have the same input as in 0.96, except that `odyssey` presses a button once more on a list with one more notice.
* All picture checks passed, with a new one for the cottage. All 38 visibility routes matched full geometry.

No child had tried it when it was released.

The package is 27,738,183 bytes, SHA-256 `f2699713ec7967f8e7f004ea7d6c6caa0e53e9dcb3c3cc3a47838ee73d4de925`. The ARM executable is `b707a6089d37c6a946f1d0d8040ad330cb9dd0145ecf6f777bf24eab66cb11b9`.

### Physical 0.97

On the original Tekko, from staging, with temporary profiles. 480×360 world, 640×480 interface. Times are in milliseconds, for frames in play.

| Route | Frames | Median | p95 | p99 | Worst | FPS | Over 50 ms | Peak memory |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [Around a finished cottage](../benchmarks/tekko/0.97-yard-480.csv.gz) | 1,075 | 18.18 | 36.33 | 37.12 | 37.39 | 43.45 | 0 | 47,756 KiB |
| [`roomtogrow`](../benchmarks/tekko/0.97-roomtogrow-480.csv.gz) | 3,662 | 18.15 | 36.31 | 37.01 | 49.46 | 47.21 | 0 | 47,732 KiB |

In `roomtogrow` the rooms ran at 55.1 FPS and Brindlewick outdoors at 42.2. The longest save took 1.55 ms. The display proof passed.

0.97 was then installed on two units. Each was idle and its saves were backed up first. All 93 packaged files matched, and every save was identical afterwards.

* **The original** came from 0.94, kept under `.pre-097`. That takes it past the [save fault](#0951--a-bow-and-a-needle).
* **The second** came from 0.76, kept under `.pre-097` beside `.pre-068` and `.pre-076`. It has the same hardware, so it only had the installation checked and no routes run.

The third still has 0.94 and needs this or a later version.

## 1.05 · The Book of Everybody

A page for everybody you say hello to.

![Eighteen portraits in ink and watercolor, each in a round window](shots/everybody/faces.jpg)

### What's new

* **87 pages** in the bestiary: 78 people and nine animals. Each has a portrait, a line for when you've met, a clue for when you haven't and something you only learn by knowing them.
* **Six sections of people,** a page that lists all sixteen sections with how many you've got, and an index that scrolls. Before this, a section with more than eight pages ran off the bottom.
* **A shadow** for anybody you haven't met, once you've been where they live. **A** points the needle at them.
* **A notice from Una,** which takes you round them one after another. Sixty finishes it, and gives you a stand for the book in the cottage.

The save gains tags `0x200026` to `0x20002d` and furniture `0x60023`. Format 29 stays. Old saves open unchanged, and anybody they can prove they've talked to is already in the book. An older version won't open a save with new friends in it, and won't write over it either.

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What a real Tekko did is [below](#physical-105).

* **Every route and check: 203 of 203,** and 203 of 203 with the memory and arithmetic checkers on. Two are new: a check on every page, and `sayhello`, a journey that finds somebody new in the book, follows the needle to her and gets to know her.
* **The new check** makes sure that everybody with news or stories has a page, that no two clues are the same and none gives the name away, that the needle finds all 87 of them, that nobody is forgotten after saving, and that every page can be reached from the stand in the cottage.
* **It found something first.** The stand was in the cottage, but nobody could walk up to it.
* **Words:** 11,270 lines read, no slips. It reads the new pages too.
* **Pictures:** all the graphics checks, with one new one, all six parts of the visibility survey, and a proof of all 170 plates. That proof measures the words on each person's page as well.
* **Packaged journeys:** 107 of 107 play from start to finish with their rewards checked.
* **Flashing:** nothing flashes in any of them.
* **Old saves:** every layout since the first opens. A save from a newer game, with somebody in it who hasn't moved in yet, is left alone. In a copy of two real saves, 27 and 8 people were in the book already.
* **Mashing buttons:** 107 pretend children, two minutes each, found nothing.
* **ARMv7, under emulation:** 203 of 203 routes and checks, the old saves and the sound. The old-save test failed the first time, because its idea of a damaged save was wrong, and passed when it was put right.

The package is 32.8 MB, SHA-256 `0a3f9a87992fc0a83b2aff36481bc2b0c2870dcd1a0fcdefd328e01abae46ce5`.

### Physical 1.05

The original Tekko, plugged in, at 480 wide with sound on. The village walk is the eleven seconds from 1.04, in the crowd by the bell, run in the order 1.04, 1.05, 1.05, 1.04.

| | Per second | Median | 95th | 99th | Worst |
|---|---|---|---|---|---|
| [The crowd by the bell, 1.04](../benchmarks/tekko/1.05-bell-with-1.04-480.csv.gz) | 43.8, 44.2 | 18.2 | 36.4 | 37.1 | 37.4 |
| [The crowd by the bell, 1.05](../benchmarks/tekko/1.05-bell-with-1.05-480.csv.gz) | 44.3, 44.1 | 18.2 | 36.3 | 37.2 | 37.4 |
| [`sayhello`, playing](../benchmarks/tekko/1.05-sayhello-480.csv.gz) | 49.4 | 18.1 | 36.3 | 36.4 | 37.4 |
| `sayhello`, in the menus and the book | 52.6 | 18.1 | 26.5 | 36.2 | 41.4 |

Times are in milliseconds.

* **Turning to a new portrait takes about 3 ms,** 4.5 at the most, and no page missed a frame.
* **Saving** took 20 ms at the most, and memory stayed under 50 MB.
* `sayhello` finished with its new friend, and she was still there after it was loaded again.
* **Installed.** The saves were copied off first and tried in 1.05 on the desktop. On the handheld they're the same, byte for byte, after installing and starting. It starts in 3.2 seconds. 1.04 is kept at `.pre-105`.
* **Still to do by hand:** whether the shadows are friendly enough, and whether the clues are too hard or too easy.

### The third Tekko

It went from 0.94 straight to 1.05 on 24 December. Its saves were copied off first, and they're the same, byte for byte, after installing and starting. It starts in 3.5 seconds. 0.94 is kept at `.pre-105`. This was the last handheld with the [save fault](#0951--a-bow-and-a-needle).

## 1.06 · Never Lost

Ask what to do next, follow the lights, and play with one thumb if you like.

![Five ideas for what to do next, lights along a path in Brindlewick, a list of places to ring a bell, change clothes and buy sweets, and two small gold lights on the way to the smith](shots/lost/next.jpg)

### What's new

* **What shall I do next?** Click either stick, or press **H**. Five ideas, and **X** for more. **Where can I...?** and **Where's...?** are the next two pages.
* **Lights** down both sides of the path. They stay where they are while you walk past them.
* **Running** by holding, by pressing once or always, and a camera that turns itself. Both are off until somebody turns them on.
* **The needle goes indoors,** into the cottage and the Copper Kettle.

A traveler's save hasn't changed. The settings file has three new lines, written only when they're used. An older version that reads them goes back to its usual settings and leaves the travelers alone.

### Old faults, now mended

| | What happened | Since |
|---|---|---|
| P1 | Look inside or underneath the great bell in the Drowned March before touching the front, and nothing would save until you did. The last good save was safe, and the game said so, but anything after it could be lost | 0.76 |
| P1 | Ring a waybell to the Looking Rooms with the tide in, and nothing would save until you left | 0.991 |
| P2 | The needle couldn't get into the cottage or the Copper Kettle | 0.95 |
| P2 | Leaving the cottage for the first time put the needle out | The first version |
| P3 | The notice about six kittens came down as soon as it went up | 0.96 |
| P3 | Nim's page in the Book of Everybody led nowhere | 1.05 |

The first was found by one of the pretend children who press everything. So now there are nosy ones as well. Every time a journey saves something, three of them set out from that moment and look at whatever they can walk to, in a shuffled order. With the first fault put back on purpose, they find it. They found the second by themselves.

### What was missed

`make test` stops at the first thing that fails. From 1.03 to 1.05 it stopped at `build/poses`, and the notes for those versions didn't say so.

* **The poses.** 1.03 stopped drawing faces that are turned away, so a hare close by got lighter, and the test for a hare far away compared the two. The game was right. The test now compares it with the whole model.
* **`build/flicker`,** which looks for two colors in the same place, crashed. It has no graphics memory, and 1.03 began to use some. It's mended, and it now looks at the twelve spare chairs and everything for the corners of the cottage as well. 222 places, and nothing flashes. The other flashing check, which watches every journey, was working all along.
* Everything after those two in the list has been run for 1.06, and passes.

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What a real Tekko did is [below](#physical-106).

* **Every route and check: 205 of 205,** and 205 of 205 with the memory and arithmetic checkers on. Two are new: a check on every idea, and `whatnow`, a journey that asks, follows the lights and finds Talla.
* **The new check** follows the needle for 345 ideas, and to 110 people and places door by door. It reads every name in order, tries the ways in, plays with one thumb and makes sure the lights are there when you ask and not before.
* **Nosy children:** about 300,000 things looked at in any order, from 6,200 moments in 108 journeys, twice with a different shuffle. The first time found the waybell fault. The second, with everything mended, found nothing.
* **Words:** 11,323 lines read, no slips.
* **Pictures:** all the graphics checks, with one new one, all six parts of the visibility survey, and a proof that every idea fits on its card.
* **Packaged journeys:** 108 of 108 play from start to finish with their rewards checked.
* **Old saves:** every layout since the first opens. In copies of five real travelers from two handhelds, everything's still there after opening and saving again.
* **Flashing:** nothing flashes, in 24,974 looks at every journey.
* **Mashing buttons:** 108 pretend children, two minutes each. One found the bell, and after it was mended nobody found anything. They press the new button too.
* **ARMv7, under emulation:** 205 of 205 routes and checks, the old saves and the sound.

The package is 32.8 MB, SHA-256 `85dda520d8ea3896e84e4363916a803d4208bb52ff9398b91ce07c54eca7427b`.

### Physical 1.06

The original Tekko, plugged in, at 480 wide with sound on. The village walk is the eleven seconds from 1.04, in the crowd by the bell, run in the order 1.05, 1.06, 1.06, 1.05.

| | Per second | Median | 95th | 99th | Worst |
|---|---|---|---|---|---|
| [The crowd by the bell, 1.05](../benchmarks/tekko/1.06-bell-with-1.05-480.csv.gz) | 43.8, 44.3 | 18.2 | 36.4 | 37.2 | 46.5 |
| [The crowd by the bell, 1.06](../benchmarks/tekko/1.06-bell-with-1.06-480.csv.gz) | 44.1, 44.1 | 18.2 | 36.4 | 37.2 | 37.6 |
| [`whatnow`, playing, lights and all](../benchmarks/tekko/1.06-whatnow-480.csv.gz) | 49.6 | 18.1 | 36.3 | 36.5 | 40.7 |
| `whatnow`, in the menus | 50.4 | 18.1 | 36.2 | 42.9 | 45.1 |

Times are in milliseconds.

* **Saving** took 56 ms at the most, once, while going through a door. Memory stayed under 50 MB.
* **Both stick clicks** are in the controller's own list. Nobody has pressed one for this yet.
* **Installed.** On the handheld the saves are the same, byte for byte, after installing and starting. It starts in 3.2 seconds. 1.05 is kept at `.pre-106`.
* **Still to do by hand:** whether small hands like the two new settings, whether the lights are bright enough outdoors on the panel, and whether clicking a stick is easy or happens by accident.

## 1.07 · In Motion

Everybody turns, waves, fidgets and talks with their hands, and nobody spins on the spot.

![Strips of film, eight frames each: Nod lifts a hand and waves, Dilly talks with both hands and looks into the distance, a hare sits up, and an owl turns its head](shots/motion/film.jpg)

### What's new

* **Everybody in the newer towns.** About sixty people were drawn the simple way. They faced you the moment you came close, and never moved a hand or their lips. Now they look first and then turn, a step at a time, with one boot planted. They wave the first time you come by, with an open hand. They put their weight on one leg and then the other. Each has three habits out of seven, like a stretch or a hand on the chin.
* **The first villagers** take steps when they turn, and wave with an open hand rather than a fist.
* **You** look about when you've stopped for a few seconds.
* **Wild animals** turn their heads to watch you. Hares sit up, geese flap, lambs shake and goats toss their horns.
* **One thing runs into the next.** If somebody's hands were on their hips when you said hello, they lower them. They used to be in one place and then in another.

All of this is only drawing. Nobody's day goes any differently, and saves haven't changed.

### Old faults, now mended

| | What happened | Since |
|---|---|---|
| Later townspeople | Spun round to face you, up to half a turn between two frames | The first of them, at Bellwater |
| Wick, owls | The same | They arrived |
| Brass, the lantern bird | Turned to face whichever way you were facing each time you rang him on | He arrived |
| The big wolf | Her tail thrashed about as she calmed down after a fuss | She arrived |
| Sasha, waybells, tank fish, a windsock, some bells, five opponents | The same mistake: the time was multiplied by something that was changing | Each arrived |

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What a real Tekko did is [below](#physical-107).

* **Every route and check: 205 of 205,** and 205 of 205 with the memory and arithmetic checkers on.
* **Filming:** the new check walks up to everybody who has news, talks to them and walks away. 67 people, and nobody's hand, boot or head goes further than 13 centimeters in a tick. The other eight aren't built like people. It's part of `make test`.
* **Jumps:** the other new check follows everything with joints, except you, through all 108 journeys: 7,476,481 movements. Nothing jumps by its own size. With the old Wick put back, it finds him.
* **Pictures:** all the graphics checks and all six parts of the visibility survey. They found that a resting arm hid the light in the blue cup, so the cup hangs lower now.
* **Packaged journeys:** 108 of 108 play from start to finish with their rewards checked.
* **Words:** 11,323 lines read, no slips.
* **Old saves:** every layout since the first opens.
* **Flashing:** nothing flashes, in 24,974 looks at every journey.
* **Mashing buttons and nosy children:** 108 of each, and nobody found anything.
* **ARMv7, under emulation:** 205 of 205 routes and checks, the old saves and the sound.

The package is 32.8 MB, SHA-256 `23d172afade0890c5b510188d560934043f1d72e6dcadcf9e9b627586c63142d`.

### Physical 1.07

The original Tekko, plugged in, at 480 wide with sound on. The village walk is the eleven seconds from 1.04, in the crowd by the bell, run in the order 1.06, 1.07, 1.07, 1.06.

| | Per second | Median | 95th | 99th | Worst |
|---|---|---|---|---|---|
| [The crowd by the bell, 1.06](../benchmarks/tekko/1.07-bell-with-1.06-480.csv.gz) | 43.3, 44.1 | 18.2 | 36.4 | 37.1 | 43.5 |
| [The crowd by the bell, 1.07](../benchmarks/tekko/1.07-bell-with-1.07-480.csv.gz) | 43.3, 44.0 | 18.2 | 36.4 | 37.2 | 38.2 |
| [`sayhello`, playing](../benchmarks/tekko/1.07-sayhello-480.csv.gz) | 49.3 | 18.1 | 36.3 | 36.5 | 59.7 |
| [`wild`, playing, with the animals](../benchmarks/tekko/1.07-wild-480.csv.gz) | 51.2 | 18.1 | 36.2 | 36.4 | 43.3 |

Times are in milliseconds. All the new movement costs nothing that shows.

* **Saving** took 55 ms at the most. Memory stayed under 50 MB.
* **Installed on the original.** On the handheld the saves are the same, byte for byte, after installing and starting. It starts in 3.2 seconds. 1.06 is kept at `.pre-107`.
* **Installed on the second,** straight from 1.03, with only the short check. Its saves are the same, byte for byte, after installing and starting. It starts in 3.4 seconds. 1.03 is kept at `.pre-107`.
* **Still to do by hand:** whether people feel friendlier or fussier, and whether anybody waves too often.

## 1.08 · Big and Beautiful

The first places we made had become the plainest. Now they've had their turn.

![Three spots in Brindlewick, before and after: the sweet shop has spots and flowers, the inn has roof windows and a stony square, and your cottage has a rose growing up it](shots/big/before-after.jpg)

### What's new

* **Brindlewick.** All nine houses have stone footings and windows in the roof, and most have something growing up them. Each has a touch of whoever lives there: spots on the sweet shop, flowers painted by somebody who can't leave a wall alone, iron at the forge, umbrellas, paw prints and brass cogs. Worn stones cross the square to the shop, the forge and the inn.
* **Your cottage** has roses and roof windows, in whatever color you've painted it. Flower boxes, the porch and the rest are still up to you and Talla.
* **Both mills,** the inn at Bellwater, the snowy cabins, the weighhouse and the courtyard at the High Watch.
* **Six things to walk to,** in places where there was only grass: half an arch and some hay in Windmere, a watchtower in the woods at Bellwater, an igloo and an arch of ice on the White Spine, and a ring of mushrooms in Blackroot that shine at night. None of them is on a path, and you can't get stuck in them.

![A broken stone arch among pink trees, an igloo with a lit window, a ring of spotted mushrooms glowing in a dark wood, and a stack of hay bales with a red flag on top](shots/big/landmarks.jpg)

Saves haven't changed.

### Paying for it

The first try cost the Tekko nearly two frames a second in the village crowd. Then we noticed it was drawing all four walls of every house, when the house itself always hides at least two. Now each wall is kept by itself, and the ones you can't see are left out. Sixty pictures taken from all over the village are the same, dot for dot, with that switched on and off.

That still wasn't enough. The check on how much a busy view asks of the handheld said no in Brindlewick, Windmere, Bellwater and on the White Spine. So the small things on a village house, like flowers, vines and stone footings, are only drawn from 28 meters or nearer. Windows round the back of the bigger buildings are plainer, and a few vines and barrels went. No limit was raised. Bellwater fits with 29 triangles to spare and Windmere with 59, so whatever comes next there has to pay its own way.

### Found on the way

* **The igloo** was on top of a hare's front door, and the ice arch was on a fox's way home. The tests noticed. Both moved.
* **Too much in one place.** Windmere and Blackroot are nearly as full as the handheld allows. At first the new things didn't fit, and the game left out a patch of ground rather than saying so. Now they fit, and on a desktop computer the game stops if that ever happens, so a test can't miss it.

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What a real Tekko did is [below](#physical-108).

* **Every route and check: 205 of 205,** and 205 of 205 with the memory and arithmetic checkers on. The trimming came after these. It only changed drawing, which they don't include, and everything below that looks at a picture was run again afterwards.
* **Pictures:** all 109 graphics checks and all six parts of the visibility survey.
* **Busy views:** all seven places are inside their limits. This is the check that said no.
* **Flashing:** nothing flashes, in 24,974 looks at every journey and 222 places around the village.
* **Filming and jumps:** 67 people, none of them moving badly, and nothing jumps in 7,476,481 movements.
* **Packaged journeys:** 108 of 108 play from start to finish with their rewards checked.
* **Words:** 11,324 lines read, no slips.
* **Old saves:** every layout since the first opens.
* **Mashing buttons and nosy children:** 108 of each, and nobody found anything. The nosy ones looked at 301,994 things.
* **ARMv7, under emulation:** 205 of 205 routes and checks, the old saves and the sound, also before the trimming.

The package is 32.8 MB, SHA-256 `e1bc443041301bad0767c3a732934ad02771c1e9fd639b4e190dcee2d372baac`.

### Physical 1.08

The original Tekko, plugged in, at 480 wide with sound on. The village walk is the eleven seconds from 1.04, in the crowd by the bell, run in the order 1.07, 1.08, 1.08, 1.07.

| | Per second | Median | 95th | 99th | Worst |
|---|---|---|---|---|---|
| [The crowd by the bell, 1.07](../benchmarks/tekko/1.08-bell-with-1.07-480.csv.gz) | 43.7, 43.6 | 18.2 | 36.4 | 37.1 | 38.0 |
| [The crowd by the bell, 1.08](../benchmarks/tekko/1.08-bell-with-1.08-480.csv.gz) | 43.5, 43.2 | 18.2 | 36.4 | 37.2 | 37.5 |
| [`trail`, playing](../benchmarks/tekko/1.08-trail-480.csv.gz) | 49.1 | 18.1 | 36.3 | 36.5 | 42.6 |
| [`wardens`, playing, through three of the far places](../benchmarks/tekko/1.08-wardens-480.csv.gz) | 53.3 | 18.1 | 19.1 | 36.3 | 41.9 |

Times are in milliseconds. The dressed-up village costs about a third of a frame a second.

* **Saving** took 33 ms at the most. Memory stayed under 53 MB. Both journeys still had their rewards after reloading.
* **The original still has 1.07 installed.** These runs used a copy beside it, with their own temporary saves. It was unplugged before the last desktop checks were done.
* **Installed on the second,** over 1.07, and **on the third,** straight from 1.05. Both had only the short check. Their saves were copied off first, and they're the same, byte for byte, after installing and starting. They start in 3.3 and 3.4 seconds. What they had before is kept at `.pre-108`.
* **Still to do by hand:** whether the village feels cozier or just busier, and whether anybody finds the six new things without being told.

## 1.09 · A World That's Busy

Avarra had plenty of people standing about. Now some of them are going somewhere.

![Six small surprises: a goose leading seven goslings, somebody running after a red hat, a cat sailing a boat, four people with lanterns in a dark wood, three snails racing past a table, and somebody in a floating washtub](shots/busy/outings.jpg)

### What's new

* **Twelve comings and goings,** in seven parts of the map. Each keeps its own hours, and where it's got to depends on the time of day. Stand in the way and they'll wait politely, then catch up. None of them wants anything.
* **I spy,** a new page in Ivi's book. Look at one for a moment and it's yours. There are clues for the rest, with the hours to look and a light to follow, and a notice on the board that's finished at eight.
* **Sasha** has a proper walk, a trot and a gallop.
* **Stellum** holds on to your real shoulder, and moves when you do.
* **Claude's** coat is finer, longer and lies flat, and it goes all the way round.

![Sasha galloping in four steps, Claude from two sides with a long smooth coat, Stellum landing with wings wide, and Stellum on a shoulder with Sasha behind](shots/busy/pets.jpg)

A save has one new thing in it, which is what you've spotted. Older saves open with nothing spotted.

### What was wrong with the pets

One player told us that Sasha sometimes just floats, that Stellum hangs in midair, and that Claude looks rough from some sides. All three were true.

* **Sasha's legs** went round at a speed that was guessed, so her feet slid along the ground. She was slow to get up, too, and set off still sitting. And flat out, she never reached her gallop. Now each step is worked out from how far she's really gone.
* **Everybody froze if you talked to somebody else.** The pets only moved while you were walking about or talking to them, so Sasha stopped in the middle of a step, and Stellum in the middle of the room. Now they finish what they're doing.
* **Stellum rode on a spot near your shoulder,** and it stayed where it was when the shoulder leaned, turned or ran.
* **Claude's tail** began outside him, so from behind there was a cut-off end. His coat was made of a few big diamonds, and there was a bald patch at the back.

There's a check for it now that runs with all the others. It takes Sasha for a stroll, a walk and a run, and says no if a paw on the ground slides, if she moves without her legs or if they move without her. It also opens other pages while Stellum is flying, to be sure of a landing.

### Paying for it

The hay cart was too much for Windmere, which had almost no room left. Looking for some, we found that every landmark in the far countries was being drawn even when it was behind you. Now it isn't. Bellwater and the White Spine got lighter than they were before, by 2,500 and 3,700 triangles in a busy view, and nothing looks different. No limit was raised.

### Found on the way

* **The cart walked through a tree,** the washtub sat on the bottom of the river and the cat sailed down a street. A test that walks every route found the first one, and pictures found the others. All three have new ways to go.
* **Two walkers spun on their heels.** At the end of their road, the shepherd and whoever was carrying the parcels turned right round in a single frame. The check for jumps caught it, and now they turn like people.

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What a real Tekko did is [below](#physical-109).

* **Every route and check: 206 of 206,** and 206 of 206 with the memory and arithmetic checkers on.
* **Pictures:** all 109 graphics checks and all six parts of the visibility survey.
* **Busy views:** all seven places are inside their limits, and no limit moved.
* **Flashing:** nothing flashes, in 24,974 looks at every journey and 222 places around the village.
* **Filming and jumps:** 67 people, none of them moving badly, and nothing jumps in 7,570,525 movements.
* **Packaged journeys:** 108 of 108 play from start to finish with their rewards checked.
* **Words:** 11,385 lines read, no slips.
* **Old saves:** every layout since the first opens.
* **Mashing buttons and nosy children:** 108 of each, and nobody found anything. The nosy ones looked at 301,994 things.
* **ARMv7, under emulation:** 206 of 206 routes and checks, the old saves and the sound.

The package is 32.8 MB, SHA-256 `a88b8e953720ef58956234347c1892cf39f3156af7524e90de3853f52b681db4`.

### Physical 1.09

The second Tekko, plugged in, at 480 wide with sound on. This is the finished build. The village walk is the eleven seconds from 1.04, in the crowd by the bell, run in the order 1.08, 1.09, 1.09, 1.08.

| | Per second | Median | 95th | 99th | Worst |
|---|---|---|---|---|---|
| [The crowd by the bell, 1.08](../benchmarks/tekko/1.09-bell-with-1.08-480.csv.gz) | 43.2, 43.4 | 18.2 | 36.4 | 37.1 | 37.8 |
| [The crowd by the bell, 1.09](../benchmarks/tekko/1.09-bell-with-1.09-480.csv.gz) | 43.6, 43.2 | 18.2 | 36.4 | 37.1 | 37.4 |
| [`trail`, playing](../benchmarks/tekko/1.09-trail-480.csv.gz) | 49.2 | 18.1 | 36.3 | 36.5 | 42.2 |
| [`wardens`, playing, through three of the far places](../benchmarks/tekko/1.09-wardens-480.csv.gz) | 53.3 | 18.1 | 19.1 | 36.3 | 41.9 |

Times are in milliseconds. The village runs the same as it did.

* **Saving** took 52 ms at the most. Memory stayed under 54 MB. Both journeys still had their rewards after reloading.
* **Installed on the second and the third,** over 1.08. Their saves were copied off first, and they're the same, byte for byte, after installing and starting. They start in 3.2 and 3.3 seconds. What they had before is kept at `.pre-109`.
* **The original was unplugged.** It still has 1.07, and gets the newest build when it's back.
* **Still to do by hand:** whether Sasha, Stellum and Claude look right to the people who know them, and whether anybody spots all twelve.

## 1.10 · Safe and Sound

Nothing new to find. Every tenth version or so is for looking after what's already here.

### What's better

* **Drawing people is less work.** Everybody with arms and legs goes through one function, `drawModel`. It now does four sums at a time. The picture is the same to the last bit: 822,863 faces in 3,000 poses, and none of them differ.
* **A console that's left on for days.** Everybody's movements are worked out from a clock that starts with the game, and a big number has less room for small steps. After many hours at a stretch, people would have started to judder. The clock now starts again when you go through a door, once an hour has gone by. A new check leaves the game on for days and looks.

### Spoiled saves

A handheld gets its battery pulled out, and memory cards wear out. The new check, `tests/battered.c`, takes the save from the end of every journey and spoils it.

* **Spoiled:** 170,364 saves with bytes changed, cut short, joined together or filled with nothing. Every one was refused, and the other copy of the save opened instead.
* **Forged:** 181,340 saves with something wrong inside and a correct signature, which wear alone can't do. 155,030 were refused. The other 26,310 still made sense, and each was played for a while with the memory checker on. Nothing crashed.

It runs with `make test`, and `make check-battered` runs more of it. No real saves were used.

### What was wrong with the tests

`make headless` runs every journey and check with `tests/run.sh`. When the checks were split into parts, they were all given the same folder to save in, and some of them found each other's saves. So that one step failed, even though each check passed on its own. The results in earlier notes came from running each one in a folder of its own, and they stand. Now `tests/run.sh` does that too, four at a time. It takes 45 seconds.

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What a real Tekko did is [below](#physical-110).

* **Every route and check: 206 of 206,** and 206 of 206 with the memory and arithmetic checkers on.
* **Pictures:** all 109 graphics checks and all six parts of the visibility survey.
* **Busy views:** all seven places are inside their limits, and no limit moved.
* **Flashing:** nothing flashes, in 24,974 looks at every journey and 222 places around the village.
* **Filming and jumps:** 67 people, none of them moving badly, and nothing jumps in 7,570,525 movements.
* **Packaged journeys:** 108 of 108 play from start to finish with their rewards checked.
* **An hour without stopping, on the desktop:** 66 minutes of play, and memory stays level from the seventh time round.
* **Words:** 11,386 lines read, no slips.
* **Old saves:** every layout since the first opens.
* **Mashing buttons and nosy children:** 108 of each, and nobody found anything. The nosy ones looked at 301,994 things.
* **ARMv7, under emulation:** 206 of 206 routes and checks, the old saves and the sound.

The package is 32.8 MB, SHA-256 `e874e2075cf6804ae507d331e6510fdc35634b25790ca216c06d274024a2440b`.

### Physical 1.10

The second Tekko, plugged in, at 480 wide with sound on. This is the finished build. The village walk is the eleven seconds from 1.04, in the crowd by the bell, run in the order 1.09, 1.10, 1.10, 1.09, 1.10, 1.09.

| | Per second | Median | 95th | 99th | Worst |
|---|---|---|---|---|---|
| [The crowd by the bell, 1.09](../benchmarks/tekko/1.10-bell-with-1.09-480.csv.gz) | 42.5, 43.3, 43.0 | 18.2 | 36.4 | 37.1 | 38.0 |
| [The crowd by the bell, 1.10](../benchmarks/tekko/1.10-bell-with-1.10-480.csv.gz) | 43.8, 44.5, 44.3 | 18.2 | 36.4 | 37.1 | 37.5 |
| [`odyssey`, playing, 68 minutes in one go](../benchmarks/tekko/1.10-odyssey-480.csv.gz) | 51.4 | 18.1 | 36.2 | 36.4 | 65.3 |
| [`whatnow`, playing, on the original](../benchmarks/tekko/1.10-original-whatnow-480.csv.gz) | 48.5 | 18.1 | 36.3 | 37.0 | 226.1 |
| [`onehotsupper`, playing, on the original](../benchmarks/tekko/1.10-original-onehotsupper-480.csv.gz) | 52.2 | 18.1 | 35.3 | 36.4 | 44.2 |

Times are in milliseconds.

* **More than an hour without stopping.** `odyssey` ran for 210,352 frames. Four frames of play in the whole time took longer than 50 ms. It ended with its rewards, and still had them after reloading.
* **Saving:** 1,490 times in that hour, 185 ms at the slowest. On the original one save took 216 ms, and that's its worst frame.
* **Memory** went from 48 MB to 55 MB over the hour as new places were visited, and was level for the last third.
* **Installed on all three,** the second and the third over 1.09, the original over 1.07. Their saves were copied off first, and they're the same, byte for byte, after installing and starting. What they had before is kept at `.pre-110`.
* **They start** in 3.2 to 3.4 seconds.
* **Still to do by hand:** nothing in this one needs a new pair of eyes.

## 1.11 · Home Sweet Home

One player asked for good reasons to stay at home: a fire you can light, a table you can sit at, puzzles to do, and a bigger cottage from outside. This is that.

![The back of the cottage by day and at night, with a tall round tower, a blue roof and smoke from the chimney](shots/home/tower.jpg)

### What's new

* **The Snug,** a room behind the bookcase in the big room. It has a fire that's lit in three goes and burns until sunrise, armchairs to sit in, and six friends who take turns to come round when it's lit.
* **Three games** at the round table: sixteen jigsaws made from the pictures in Story so far, pairs, and four apples in a row against three different players.
* **The book of colors.** Six each for the front door, the tower's flag, the wallpaper, the curtains and the chairs.
* **A tower and a parlor** on the back of the cottage, with smoke when the fire's in.

![A jigsaw half done, the same one finished, a game of apples and the book of colors](shots/home/games.jpg)

A save has two new things in it: the Snug, and what's been won there. Older saves open with the room not found yet, a sea green door and no pictures up.

### How the games were tested

* **Every jigsaw can be earned and finished,** and getting up in the middle never loses anything.
* **A sensible player beat Claude 60 times out of 60, Pip 51 and Velvet 32.** Velvet used to win every single time, so now they lose track now and then. Nobody takes longer than a tenth of a millisecond to think.
* **Anybody who saved the game where the tower is now** wakes up on the grass close by, on foot or on Barley. Every spot under it was tried.
* **A new journey, `eveningin`,** goes in, lights the fire, plays everything, chooses colors and goes out to look at the smoke.

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What a real Tekko did is [below](#physical-111).

* **Every route and check: 207 of 207,** and 207 of 207 with the memory and arithmetic checkers on.
* **Pictures:** all 110 graphics checks and all six parts of the visibility survey.
* **Busy views:** all seven places are inside their limits, and no limit moved.
* **Flashing:** nothing flashes, in 25,046 looks at every journey and 225 places. It found two things first: the back of an armchair, and somebody's hair when the view was inside their head. Both are fixed.
* **Filming and jumps:** 67 people, none of them moving badly, and nobody jumps.
* **Packaged journeys:** 109 of 109 play from start to finish with their rewards checked.
* **Spoiled saves:** 148,273 of them, and none opened. 157,625 forged ones: 134,614 were refused and 23,011 made sense and were played safely.
* **Words:** 11,516 lines read, no slips.
* **Old saves:** every layout since the first opens.
* **Mashing buttons and nosy children:** 109 of each, and nobody found anything. The nosy ones looked at 307,750 things.
* **ARMv7, under emulation:** all 208 routes and checks, the old saves and the sound.

The package is 32.9 MB, SHA-256 `cccd2248e3e554a84605efde8ff5fb3f6ff9e0518f9372392f401e3b7c39d4e1`.

### Physical 1.11

Two real Tekkos, plugged in, at 480 wide with sound on. This is the finished build. The village walk was on the second, for eleven seconds in the crowd by the bell, in the order 1.10, 1.11, 1.11, 1.10, 1.11, 1.10.

| | Per second | Median | 95th | 99th | Worst |
|---|---|---|---|---|---|
| [The crowd by the bell, 1.10](../benchmarks/tekko/1.11-bell-with-1.10-480.csv.gz) | 44.4, 44.2, 44.2 | 18.2 | 36.4 | 37.1 | 37.4 |
| [The crowd by the bell, 1.11](../benchmarks/tekko/1.11-bell-with-1.11-480.csv.gz) | 43.8, 43.7, 43.6 | 18.2 | 36.3 | 37.1 | 37.4 |
| [`eveningin`, playing, on the original](../benchmarks/tekko/1.11-original-eveningin-480.csv.gz) | 49.4 | 18.1 | 36.3 | 36.5 | 48.6 |
| [`eveningin`, playing, on the second](../benchmarks/tekko/1.11-second-eveningin-480.csv.gz) | 49.3 | 18.1 | 36.3 | 36.5 | 40.7 |

Times are in milliseconds.

* **Saving** took 56 ms at the most. Memory stayed under 50 MB. The journey still had its rewards after reloading, on both.
* **Installed on the original and the second,** over 1.10. Their saves were copied off first, and they're the same, byte for byte, after installing and starting. They start in 3.2 to 3.3 seconds. What they had before is kept at `.pre-111`.
* **The third was unplugged.** It still has 1.10, and gets the newest build when it's back.
* **Still to do by hand:** whether anybody sits down by the fire without being told to, and whether four apples in a row is hard enough.

## 1.12 · The Second Hunt Book

A pass just for hunting, as asked for: more to track, signs to read, new bosses that are clearly signed, keepsakes worth having and another kind of gentle magic. Still never an animal.

![Four strange things: a plow in a straw hat, a green pump with a worried face, seven scarves going round with nobody in them, and a harp with roots](shots/second/four.jpg)

### What's new

* **Four trails** of three clues each, in Windmere, Bellwater, the White Spine and Blackroot. The needle follows them, and they're on the maps, the notice board and in the journal.
* **Four hollows,** each with a red sign, a gold line, a safe lamp and somewhere to look for something nice.
* **Four things to settle.** Each has one good answer to it, and an ordinary sword still gets there in the end.
* **Dot's song,** L1 and A. It sends anything tired to sleep, and works on nearly everything in the game that's hostile.
* **Four keepsakes and four pages** in the bestiary, each with a drawing.

A save has two new things in it. Older saves open with Dot's book not read yet.

### What the checks found before anybody else did

* **A traveler with both the Snug and Dot's book couldn't have saved.** The two were written in the wrong order. They're in order now, and a check saves somebody who's done everything.
* **Old Harrow couldn't be sung to sleep,** the Spout and the Draught kept too far away to be led anywhere, and one clue was inside a tree.
* **The new notice hid two older ones** from the board. A check makes sure that it can't again.
* **The needle left Old Harrow out** for anybody who hadn't been to Windmere. Now it leads there, last of the four.

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What a real Tekko did is [below](#physical-112).

* **Every route and check: 210 of 210,** and 210 of 210 with the memory and arithmetic checkers on.
* **Pictures:** all 111 graphics checks and all six parts of the visibility survey.
* **Busy views:** all seven places are inside their limits, and no limit moved.
* **Flashing:** nothing flashes, in 25,671 looks at every journey and 249 places.
* **Filming and jumps:** 67 people, none of them moving badly, and nobody jumps. 8,100 poses for whoever you're up against. That one found the Draught's scarf going through the floor, and it's fixed.
* **Packaged journeys:** 110 of 110 play from start to finish with their rewards checked.
* **Spoiled saves:** 152,451 of them, and none opened. 162,075 forged ones: 138,407 were refused and 23,668 made sense and were played safely.
* **Words:** 11,670 lines read, no slips.
* **Old saves:** every layout since the first opens.
* **Mashing buttons and nosy children:** 110 of each, and nobody found anything. The nosy ones looked at 316,460 things.
* **ARMv7, under emulation:** all 210 routes and checks, the old saves and the sound.

The package is 33.3 MB, SHA-256 `2a1a4174fecd61d11ab1811fdef829f3ea7a840f9452d18b6ddae15a83cfc8fe`.

### Physical 1.12

One real Tekko, the second, plugged in, at 480 wide with sound on. This is the finished build, played from a folder of its own before it was installed. Nobody's own traveler was used.

| | Per second | Median | 95th | 99th | Worst |
|---|---|---|---|---|---|
| [`dotsbook`, playing, on the second](../benchmarks/tekko/1.12-second-dotsbook-480.csv.gz) | 54.3 | 18.1 | 18.9 | 36.2 | 48.9 |

Times are in milliseconds.

* **All four trails and all four of Dot's things,** from the first page to the last, with the rewards still there after reloading.
* **Saving** took 42 ms at the most. Memory stayed under 53 MB.
* **Installed on the second,** over 1.11. Its saves had been copied off first, and they're the same, byte for byte, after installing and starting. It starts in 3.2 seconds. What it had before is kept at `.pre-112`.
* **The original and the third were unplugged.** They have 1.11 and 1.10, and get the newest build when they're back.
* **Still to do by hand:** whether the clues are easy enough to follow, and whether anybody uses the song without being told to.

## 1.13 · Loose Threads

Small stories that answer questions the game already asks.

![Mabel's bottom drawer with eight labels in it, and then with five balls of wool where some of the labels were](shots/threads/drawer.jpg)

### What's new

* **A chest at Lost Property,** and a drawer with eight labels in it.
* **Eight errands,** each from somebody who has a thing to somebody who has missed it. All sixteen places were already in the game but one: a small round pond in Thistle's camp.
* **What's left behind.** There's a new sock on the peg, six pairs of shoes on the shelf, a ball of wool in the drawer for each, and at the end a blanket on the cottage bed.
* **On the notice board, in the journal and on the maps,** and the needle does the whole of it.

A save has one new thing in it. Older saves open with the drawer shut.

### What the checks found before anybody else did

* **"What next?" could leave a notice out for good.** With some numbers of notices on the board, one of them never came up, however often anybody asked. Each page now carries on from where the last one stopped, and a check asks until it has seen them all.
* **The pond was inside the tent.** A picture found that.
* **The board at Owlhold hid the hunt book.** Stand in one spot, and the camera ended up behind the board. It keeps to the front now, and a check walks all the way round to make sure.

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What a real Tekko did is [below](#physical-113).

* **Every route and check: 212 of 212,** and 212 of 212 with the memory and arithmetic checkers on.
* **Pictures:** all five parts of the graphics checks, 112 different pictures among them, and all six parts of the visibility survey.
* **Busy views:** all seven places are inside their limits, and no limit moved.
* **Flashing:** nothing flashes, in 27,010 looks at every journey and 265 places.
* **Filming and jumps:** 67 people, none of them moving badly, and nobody jumps. 8,100 poses for whoever you're up against.
* **Packaged journeys:** 111 of 111 play from start to finish with their rewards checked.
* **Rough handling:** 160,672 spoiled saves, and none of them opened. 170,850 forged ones: 146,097 were refused and 24,753 played safely.
* **111 children** pressing everything for ten minutes each, with nothing found wrong, and 333,936 things looked at in any order.
* **Words:** 11,716 lines read, no slips.
* **Old saves:** every layout since the first opens.
* **ARMv7, under emulation:** all 212 routes and checks, the old saves and the sound.

The package is 34.0 MB, SHA-256 `9c06f5bda7753a131a42aadcb900de489aacf9325d991cd2f1a872bd3a379265`.

### Physical 1.13

One real Tekko, the second, plugged in, at 480 wide with sound on. This is the finished build, played from a folder of its own before it was installed. Nobody's own traveler was used.

| | Per second | Median | 95th | 99th | Worst |
|---|---|---|---|---|---|
| [`loosethreads`, playing, on the second](../benchmarks/tekko/1.13-second-loosethreads-480.csv.gz) | 54.0 | 18.1 | 19.0 | 36.3 | 52.7 |

Times are in milliseconds.

* **The whole campaign and then the drawer,** all the way to most of the lost things going home, with the rewards still there after reloading.
* **Saving and memory:** the slowest save took 45 ms, and it never used as much as 54 MB.
* **Installed over 1.12,** with the saves the same to the last byte, and 1.12 kept beside it at `.pre-113`. It started in 3,245 ms.
* **The original and the third were unplugged.** They have 1.11 and 1.10, and get the newest build when they're back.
* **Still to do by hand:** whether the eight clues are easy enough to follow, and whether anybody goes back to look at what they gave.

## 1.14 · Four Seasons

A year that goes round, once you've given it a push.

![Hearthvale's square and Windmere's windmill in spring, summer, autumn and winter](shots/year/four.jpg)

### What's new

* **The wheel,** three things to find for it, a wedge, and eight things to do, two in each season.
* **Autumn, winter and spring** in Hearthvale, Windmere and Bellwater. The colors are worked out from the ones already there, so they add no triangles.
* **Favorite seasons** for seven vegetables and twenty fish.
* **A close-up of Izzy Barr,** who had never had one.
* **On the notice board, in the journal and on the maps.**

A save has one new thing in it. Older saves open in summer, and stay there until the wheel is pushed.

### What the checks found before anybody else did

* **Snow fell on the ground in Windmere and Bellwater, and on nothing else.** Trees and roofs hold it now.
* **A big tree with snow on it was a flat white shape.** The snow keeps some of the light that was there.
* **Izzy's notice was two letters too long for its paper.** It's shorter now.

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What a real Tekko did is [below](#physical-114).

* **Every route and check: 214 of 214,** and 214 of 214 with the memory and arithmetic checkers on.
* **Pictures:** all five parts of the graphics checks, 113 different pictures among them, and all six parts of the visibility survey.
* **One picture check was corrected.** It asks how bright a snowy tree is, and the shading that was added to the snow on purpose made it a little darker than the old number allowed. The number is 185 now, and it was 205. Snow that's missing altogether still fails it.
* **Busy views:** all seven places are inside their limits, and no limit moved.
* **Flashing:** nothing flashes, in 27,301 looks at every journey and 398 places.
* **Filming and jumps:** 67 people, none of them moving badly, and nobody jumps. 8,100 poses for whoever you're up against.
* **Packaged journeys:** 112 of 112 play from start to finish with their rewards checked.
* **Rough handling:** 162,426 spoiled saves, and none of them opened. 172,725 forged ones: 147,678 were refused and 25,047 played safely.
* **112 children** pressing everything for ten minutes each, with nothing found wrong. These are pretend children, made by a program.
* **Words:** 11,790 lines read, no slips.
* **Old saves:** every layout since the first opens.
* **ARMv7, under emulation:** all 214 routes and checks, the old saves and the sound.

The package is 34.2 MB, SHA-256 `8c47d700b4bca0611ba71949d88a7e1c2f48fda497c66f78510c2b2c8023f12b`.

### Physical 1.14

One real Tekko, the second, plugged in, at 480 wide with sound on. This is the finished build, played from a folder of its own before it was installed. Nobody's own traveler was used.

| | Per second | Median | 95th | 99th | Worst |
|---|---|---|---|---|---|
| [`fourseasons`, playing, on the second](../benchmarks/tekko/1.14-second-fourseasons-480.csv.gz) | 52.0 | 18.1 | 36.1 | 36.4 | 42.9 |

Times are in milliseconds.

* **All four seasons,** snow and blossom included, with the rewards still there after reloading.
* **Saving and memory:** the slowest save took 44 ms. An earlier try-out of the same journey, before the build was finished, had one save of 187 ms. It didn't happen again, and nobody has found out why. The most memory it used was 54,668 KB.
* **Installed over 1.13,** with the saves the same to the last byte, and 1.13 kept beside it at `.pre-114`. It started in 3,217 ms.
* **The original and the third weren't used.** They have 1.11 and 1.10, and get the newest build when they're back.
* **Still to do by hand:** whether the snow is bright enough to be pretty and dark enough to see in, and whether anybody finds the wedge.

## 1.15 · A Song for Everyone

A bandstand, and something to do on it.

![A concert on the bandstand in the rain, with Orrin, Marn and Talla at the back, and Quaver conducting under an umbrella](shots/band/concert.jpg)

### What's new

* **Quaver, a bandstand and eight tunes,** each from somebody who was in the game already.
* **Six instruments,** and a page where every button is a note that goes with all the others.
* **A concert,** as often as you like. The eight players are the people themselves. The ones who live in Hearthvale leave where they were and come, and the needle follows them.
* **Three new pieces of music:** the concert, one for autumn and one for spring.
* **On the notice board, in the journal, in the Book of Everybody and on the maps.**

A save has one new thing in it. Older saves open with nobody on the bandstand but Quaver.

### What the checks found before anybody else did

* **The bandstand was next door to a stone hound.** A picture found that, and it's on the green now.
* **Quaver stood exactly where you land when you come home by bell.** They've moved, and a check keeps that spot clear.
* **You could walk in through the front of the bandstand.** It had been built square by mistake.
* **After the concert there was no way to just play something.** Quaver will always hand it over now.
* **Orrin's arrow pointed off the map during the concert.** It points at the bandstand, because that's where he is.
* **If Len stopped beside Reed's burrow, A always chose the rabbit.** Whoever the arrow is sending you to comes first now, if you're close and looking at them. That one is older than this release.
* **Hearthvale was too heavy.** With a bandstand on the green, the busiest view of the village sent 44,340 triangles, and the limit's 44,000. Things that moved sent 9,807, and theirs is 9,700. The limits stayed where they were. The diamonds over people's heads are simpler, and notches, pots and spokes that are too far off to see aren't drawn until you're closer.

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What a real Tekko did is [below](#physical-115).

* **Every route and check: 216 of 216,** and 216 of 216 with the memory and arithmetic checkers on.
* **Pictures:** all five parts of the graphics checks, 114 different pictures among them, and all six parts of the visibility survey.
* **Busy views:** all seven places are inside their limits, and no limit moved. The first try didn't pass: the bandstand put Hearthvale 340 triangles over. It was made simpler, not the limit bigger.
* **Flashing:** nothing flashes, in 27,467 looks at every journey and 410 places.
* **Filming and jumps:** 67 people, none of them moving badly, and nobody jumps. 8,100 poses for whoever you're up against.
* **Packaged journeys:** 113 of 113 play from start to finish with their rewards checked.
* **Rough handling:** 163,635 spoiled saves, and none of them opened. 174,000 forged ones: 148,733 were refused and 25,267 played safely.
* **113 children** pressing everything for ten minutes each, with nothing found wrong. These are pretend children, made by a program.
* **Looking at everything within reach,** from every moment of every journey: PASS. 343,257 things looked at in any order, from 6,960 moments in 113 journeys
* **Words:** 11,837 lines read, no slips.
* **Old saves:** every layout since the first opens.
* **ARMv7, under emulation:** all 216 routes and checks, the old saves and the sound.

The package is 34.4 MB, SHA-256 `a90ec4e587466c3751a8443db0dc663510b7a8182d22b68f19d2fea71eb46ffd`.

### Physical 1.15

One real Tekko, the second, plugged in, at 480 wide with sound on. This is the finished build, played from a folder of its own before it was installed. Nobody's own traveler was used.

| | Per second | Median | 95th | 99th | Worst |
|---|---|---|---|---|---|
| [`onesong`, playing, on the second](../benchmarks/tekko/1.15-second-onesong-480.csv.gz) | 51.0 | 18.1 | 35.9 | 36.4 | 43.5 |

Times are in milliseconds.

* **Eight tunes and a concert,** with the rewards still there after reloading.
* **Saving and memory:** the slowest save took 49 ms. The most memory it used was 52,580 KB.
* **Installed over 1.14,** with the saves the same to the last byte, and 1.14 kept beside it at `.pre-115`. It started in 3,222 ms.
* **The original and the third weren't used.** They have 1.11 and 1.10, and get the newest build when they're back.
* **Still to do by hand:** whether the notes sound right through a real speaker, and whether the tunes are easy enough to remember.

## 1.16 · More Open Doors

Eight doors that had always been shut.

![Eight new rooms: a windmill with a hundred jars, a sock mill, a bakery, a lute maker's, a dyer's, a bookbinder's, a show with three buckets and a house with a red door in the middle of it](shots/doors/rooms.jpg)

### What's new

* **Eight rooms, eight people and eight games,** and none of them can be lost.
* **Eight pages in the Book of Everybody,** which has 96 in it now.
* **On the notice board, in the journal and on the maps.** The marks on Blackroot's map say the same names as the rooms.
* **A view for each game.** The picture moves so your own back isn't in the way of a scale, a pie or a crab.

A save has one new thing in it. Older saves open with every door shut and nothing else changed.

### What the checks found before anybody else did

* **Asking the map about a door with nobody at it stopped the game.** That was in the new wording, and it never left this computer.
* **The arrow for playing again was inside a millstone,** and the comfy chair was inside its own cushion.
* **The mouse's scale tipped too fast to see.**
* **The signs at Blackroot were too much for the wood to carry.** They're only drawn when you're near.
* **The Bandstand's own journey, from 1.15, had been left off the list the handheld uses.** It's on it now, in 1.15 as well.

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What a real Tekko did is [below](#physical-116).

* **Every route and check: 218 of 218,** and 218 of 218 with the memory and arithmetic checkers on.
* **Pictures:** all five parts of the graphics checks, 115 different pictures among them, and all six parts of the visibility survey.
* **Busy views:** all seven places are inside their limits, and no limit moved.
* **Flashing:** nothing flashes, in 27,766 looks at every journey and 426 places. The check of the places stopped early at first. It was collecting every painted face it saw and never putting any back, so it ran out of room. That was the check and not the game. It's been corrected, and it gets to the end.
* **Filming and jumps:** 67 people, none of them moving badly, and nobody jumps. 8,100 poses for whoever you're up against.
* **Packaged journeys:** 114 of 114 play from start to finish with their rewards checked.
* **Rough handling:** 165,112 spoiled saves, and none of them opened. 175,625 forged ones: 149,960 were refused and 25,665 played safely.
* **114 children** pressing everything for ten minutes each: nothing found wrong. These are pretend children, made by a program.
* **Looking at everything within reach,** from every moment of every journey: PASS. 346,192 things looked at in any order, from 7,025 moments in 114 journeys
* **Words:** 12,056 lines read, no slips.
* **Old saves:** every layout since the first opens.
* **ARMv7, under emulation:** all 218 routes and checks, the old saves and the sound.

The package is 34.7 MB, SHA-256 `9a7e07e2b9835773dbd61805c68d45341e534899ba60637bd11bedaa7c533b1d`.

### Physical 1.16

One real Tekko, the second, plugged in, at 480 wide with sound on. This is the finished build, played from a folder of its own before it was installed. Nobody's own traveler was used.

| | Per second | Median | 95th | 99th | Worst |
|---|---|---|---|---|---|
| [`eightdoors`, playing, on the second](../benchmarks/tekko/1.16-second-eightdoors-480.csv.gz) | 54.2 | 18.1 | 18.9 | 36.2 | 42.0 |

Times are in milliseconds.

* **All eight doors and the game behind each one,** with the rewards still there after reloading.
* **Saving and memory:** the slowest save took 44 ms. The most memory it used was 51,340 KB.
* **Installed over 1.15,** with the saves the same to the last byte, and 1.15 kept beside it at `.pre-116`. It started in 3,270 ms.
* **The original and the third weren't used.** They have 1.11 and 1.10, and get the newest build when they're back.
* **Still to do by hand:** whether the eight games are easy to follow for somebody who hasn't read the guide.

## 1.17 · Better Together

Somebody to walk with, and three animals who'll do nearly anything for a treat.

![Stellum hanging upside down, Claude giving a high paw, Sasha giving her paw, and Sasha jumping through a gold striped hoop](shots/together/circus.jpg)

### What's new

* **Walks for two,** with any of the three people who can share the cottage.
* **Six good places to sit,** with something different said at each by all three, and the view to look at.
* **A chime on the porch** that fills up.
* **Nine tricks, each with its own movement,** and a circus in six acts with an audience.
* **On the notice board, in the journal and on the maps.**

A save has one new thing in it. Older saves open with the hats on the peg and nothing else changed.

### What the checks found before anybody else did

* **The circus stopped the game when the audience arrived.** One of them can only be drawn behind her own counter. She's let somebody else have the seat.
* **If you stopped and turned round to talk, they walked off behind you again.** Now they stay where they are.
* **Claude's high paw was the wrong movement,** and no paw went up. He has a proper one.
* **Stellum went upside down behind the words,** so the view drops to keep that beak in the picture.
* **The view in the snow was from inside a snowdrift.**

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What a real Tekko did is [below](#physical-117).

* **Every route and check: 220 of 220,** and 220 of 220 with the memory and arithmetic checkers on.
* **Pictures:** all five parts of the graphics checks, 116 different pictures among them, and all six parts of the visibility survey.
* **Busy views:** all seven places are inside their limits, and no limit moved.
* **Flashing:** nothing flashes, in 27,907 looks at every journey and 442 places.
* **Filming and jumps:** 67 people, none of them moving badly, and nobody jumps. 8,100 poses for whoever you're up against.
* **Packaged journeys:** 115 of 115 play from start to finish with their rewards checked.
* **Rough handling:** 166,738 spoiled saves, and none of them opened. 177,350 forged ones: 151,330 were refused and 26,020 played safely.
* **115 children** pressing everything for ten minutes each: nothing found wrong. These are pretend children, made by a program.
* **Looking at everything within reach,** from every moment of every journey: PASS. 351,426 things looked at in any order, from 7,094 moments in 115 journeys
* **Words:** 12,169 lines read, no slips.
* **Old saves:** every layout since the first opens.
* **ARMv7, under emulation:** all 220 routes and checks, the old saves and the sound.

The package is 34.7 MB, SHA-256 `852694f404118cd9f887c0fad939beec3678811719eca548fe2b905050da85d8`.

### Physical 1.17

One real Tekko, the second, plugged in, at 480 wide with sound on. This is the finished build, played from a folder of its own before it was installed. Nobody's own traveler was used.

| | Per second | Median | 95th | 99th | Worst |
|---|---|---|---|---|---|
| [`smallcircus`, playing, on the second](../benchmarks/tekko/1.17-second-smallcircus-480.csv.gz) | 51.1 | 18.1 | 36.3 | 36.5 | 69.6 |

Times are in milliseconds.

* **Six good places for two, nine tricks and one very small circus,** with the rewards still there after reloading.
* **Saving and memory:** the slowest save took 64 ms. The most memory it used was 48,588 KB.
* **Installed over 1.16,** with the saves the same to the last byte, and 1.16 kept beside it at `.pre-117`. It started in 3,261 ms.
* **The original and the third weren't used.** They have 1.11 and 1.10, and get the newest build when they're back.
* **Still to do by hand:** whether teaching a pet a trick feels like teaching a pet a trick.

## 1.18 · Osier Comes Home

The village at the bottom of the lake gets a new one on top.

![Nell arriving by boat, standing on the boards with Veil, Jory and Eda, and eight lanterns floating on the lake](shots/osier/home.jpg)

### What's new

* **A new place,** with three houses that go up when you ask and rooms inside all of them.
* **Seven wishes,** each a different thing to do.
* **A rowing boat** that you paint and name, on a lake you can row all the way round.
* **A goose.**
* **An ending in six pictures,** and somebody new to visit afterwards.
* **A tune of its own, five new pages in the Book of Everybody,** a bell to travel by, and its place on the notice board, in the journal and on the maps.

A save has one new thing in it. Older saves open with nobody having been to Osier yet.

### What the checks found before anybody else did

* **The game wouldn't save inside the new houses.** An older rule thought they were eight different houses that hadn't been opened. There's a check for all three now.
* **If you arrived with no money, you could get stuck** waiting for timber. The wishes pay for the houses now, and the check does it with empty pockets.
* **The boat could only be tied up in one place,** the whole way round the lake from the far side. She'll let you off anywhere dry.
* **The bell you chose to hang at the old landing was missing** if you'd never mended the waterworks. That one's older than this release.
* **The name list in What Next held 96 people,** and there are 101.
* **One release's rule about the last word of the Book of Everybody** would have refused the 97th person. It asks about each page now.
* **A lit lamp said it wasn't.**

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What a real Tekko did is [below](#physical-118).

* **Every route and check: 222 of 222,** and 222 of 222 with the memory and arithmetic checkers on.
* **Pictures:** all five parts of the graphics checks, 117 different pictures among them, and all six parts of the visibility survey.
* **Busy views:** all seven places are inside their limits, and no limit moved.
* **Flashing:** nothing flashes, in 28,386 looks at every journey and 466 places.
* **Filming and jumps:** 67 people, none of them moving badly, and nobody jumps. 8,100 poses for whoever you're up against.
* **Packaged journeys:** 116 of 116 play from start to finish with their rewards checked.
* **Rough handling:** 7,203 moments from 116 journeys. 169,228 saves spoiled, and none opened. 180,075 forged with the sums done properly: 153,708 refused, and 26,367 played safely.
* **116 children** pressing everything for ten minutes each: nothing found. These are pretend children, made by a program.
* **Looking at everything within reach,** from every moment of every journey: 358,590 things from 7,203 moments, all fine.
* **Words:** 12,375 lines read, no slips.
* **Old saves:** every layout since the first opens.
* **ARMv7, under emulation:** all 222 routes and checks, the old saves and the sound.

The package is 35.1 MB, SHA-256 `bb493e5d237408535e631f8d6a044cc996c4daa3a846b2a968272677ff9cf474`.

### Physical 1.18

One real Tekko, the second, plugged in, at 480 wide with sound on. This is the finished build, played from a folder of its own before it was installed. Nobody's own traveler was used.

| | Per second | Median | 95th | 99th | Worst |
|---|---|---|---|---|---|
| [`sevenwishes`, playing, on the second](../benchmarks/tekko/1.18-second-sevenwishes-480.csv.gz) | 53.7 | 18.1 | 19.0 | 36.3 | 53.4 |

Times are in milliseconds.

* **Seven wishes, three houses and a boat you built yourself,** with the rewards still there after reloading.
* **Saving and memory:** the slowest save took 44 ms. The most memory it used was 52,420 KB.
* **Installed over 1.17,** with the saves the same to the last byte, and 1.17 kept beside it at `.pre-118`. It started in 3,255 ms.
* **The original and the third weren't used.** They have 1.11 and 1.10, and get the newest build when they're back.
* **Still to do by hand:** whether rowing feels like rowing, and whether the lake is easy to find.

## 1.19 · Made by Hand

A gate at the back of the yard, and a fair on the other side of it.

![Three travelers in the snow: one in a red coat and a holly crown, one in a gold coat and a bee bonnet, and one in a lilac coat with silver feelers](shots/fair/sets.jpg)

### What's new

* **The Midwinter Fair,** with three games, six lanterns, a table and a tree.
* **The Making Shed,** with twelve things to make in three sets, and somebody small who follows you when you wear a whole one.
* **Simpler pages for the shops.** They say what you'd have afterwards.
* **Two new notices on the board,** five new pages in the Book of Everybody, and a tune.

A save has two new things in it. Older saves open with the gate there and nobody having been through it.

### What the checks found before anybody else did

* **The journey was buying things with money nobody had given it.** The game couldn't play it back, which is how it was found. It goes to Vico's with its own pocket money now, and it has to have supper before it can afford a coat.
* **Anybody who read the first page of supper slowly saw the guests vanish.** They wait now, however long it takes.
* **Asking about a coat you hadn't made** only said where it came from. It points the needle at the fair now.
* **A bakery in Blackroot said "Dead level!"** That went into 1.16 as "Perfectly level!"
* **The goat's portrait** was of the back of the goat.

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What a real Tekko did is [below](#physical-119).

* **Every route and check: 224 of 224,** and 224 of 224 with the memory and arithmetic checkers on.
* **Pictures:** all five parts of the graphics checks, 118 different pictures among them, and all six parts of the visibility survey.
* **Busy views:** all seven places are inside their limits, and no limit moved.
* **Flashing:** nothing flashes, in 28,594 looks at every journey and 484 places.
* **Filming and jumps:** 67 people, none of them moving badly, and nobody jumps. 8,100 poses for whoever you're up against.
* **Packaged journeys:** 117 of 117 play from start to finish with their rewards checked.
* **Rough handling:** 7,301 moments from 117 journeys. 171,561 spoiled saves and none of them opened. Of 182,525 forged ones, 155,685 were refused and 26,840 opened and played safely.
* **117 children** pressing everything for ten minutes each: nobody found a crash, a trap or a broken save. These are pretend children, made by a program.
* **Looking at everything within reach,** from every moment of every journey: 360,473 things, from 7,301 moments.
* **Words:** 12,593 lines read, no slips.
* **Old saves:** every layout since the first opens.
* **ARMv7, under emulation:** all 224 routes and checks, the old saves and the sound.

The package is 35.3 MB, SHA-256 `67bebae96142ffc7036aa11a873fcb6a533f838df610733b92a577a918e22c9d`.

### Physical 1.19

One real Tekko, the second, plugged in, at 480 wide with sound on. This is the finished build, played from a folder of its own before it was installed. Nobody's own traveler was used.

| | Per second | Median | 95th | 99th | Worst |
|---|---|---|---|---|---|
| [`midwinter`, playing, on the second](../benchmarks/tekko/1.19-second-midwinter-480.csv.gz) | 51.6 | 18.1 | 36.2 | 36.4 | 61.7 |

Times are in milliseconds.

* **A fair, a shed and a supper at midwinter,** with the rewards still there after reloading.
* **Saving and memory:** the slowest save took 70 ms. The most memory it used was 48,116 KB.
* **Installed over 1.18,** with the saves the same to the last byte, and 1.18 kept beside it at `.pre-119`. It started in 3,286 ms.
* **The original and the third weren't used.** They have 1.11 and 1.10, and get the newest build when they're back.
* **Still to do by hand:** whether the hoops are too hard, too easy or just right.

## 1.20 · The Flying Teapot

The first of a new set of chapters among the sky islands.

![The Flying Teapot in four pictures: a striped cozy rising off a blue and white teapot, the teapot flying through rings of steam, a cloud sheep trotting into a round fold, and a star with a smile popping out of a sheep suit](shots/teapot/teapot.jpg)

### What's new

* **Chapter 47,** with a teapot, a flight you can't crash, seven sheep and the fifth star, which goes up and stays up.
* **Two new places,** Halfway Rock and the inside of the teapot, and a waybell called Tinkle.
* **Two new pages in the Book of Everybody,** two pictures in The Story So Far, three tunes and a hat.

A save has three new things in it. Older saves open with Nought still keeping the secret.

### What the checks found before anybody else did

* **The fifth star went up inside the cozy,** where nobody could have seen it. It goes up from beside Nought now.
* **Sheep walked straight at the fence** if they started behind it. They go round.
* **The hammock, the cozy and a tea leaf would have flickered.** Their tops and undersides were in exactly the same place.
* **Mizzle said a few words too many** to fit in the box.
* **You couldn't see Mizzle or Rumble while they talked.** You were standing in front of them.

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What a real Tekko did is [below](#physical-120).

* **Every route and check: 226 of 226,** and 226 of 226 with the memory and arithmetic checkers on.
* **Pictures:** all five parts of the graphics checks, 119 different pictures among them, and all six parts of the visibility survey.
* **Busy views:** all seven places are inside their limits, and no limit moved.
* **Flashing:** nothing flashes, in 29,909 looks at every journey and 501 places.
* **Filming and jumps:** 67 people, none of them moving badly, and nobody jumps. 8,100 poses for whoever you're up against.
* **Packaged journeys:** 118 of 118 play from start to finish with their rewards checked.
* **Rough handling:** 7,628 moments from 118 journeys. 179,421 spoiled saves and none of them opened. Of 190,700 forged ones, 162,866 were refused and 27,834 opened and played safely.
* **118 children** pressing everything for ten minutes each: nobody found a crash, a trap or a broken save. These are pretend children, made by a program.
* **Looking at everything within reach,** from every moment of every journey: 335,513 things from 6,830 moments, and none of them caused any trouble.
* **Words:** 12,768 lines read, no slips.
* **Old saves:** every layout since the first opens.
* **ARMv7, under emulation:** all 226 routes and checks, the old saves and the sound.
* **The first full run stopped early.** The test that plays the whole campaign still expected it to end in the village, and now it ends at Nought's. Nothing in the game was wrong. Every picture was taken again afterward.

The package is 36.1 MB, SHA-256 `61c4bb26f5ea52ab346d8ec77015d462574424dc66601095004a4f4bdf672558`.

### Physical 1.20

One real Tekko, the second, plugged in, at 480 wide with sound on. This is the finished build, played from a folder of its own before it was installed. Nobody's own traveler was used.

| | Per second | Median | 95th | 99th | Worst |
|---|---|---|---|---|---|
| [`flyingteapot`, playing, on the second](../benchmarks/tekko/1.20-second-flyingteapot-480.csv.gz) | 54.1 | 18.1 | 18.9 | 36.3 | 48.4 |

Times are in milliseconds.

* **Three things for tea, a flight in a teapot and nine cloud sheep,** with the rewards still there after reloading.
* **Saving and memory:** the slowest save took 208 ms. The most memory it used was 54,192 KB.
* **Installed over 1.19,** with the saves the same to the last byte, and 1.19 kept beside it at `.pre-120`. It started in 3,296 ms.
* **The original and the third weren't used.** They have 1.11 and 1.10, and get the newest build when they're back.
* **Still to do by hand:** whether steering the teapot feels nice, and whether the sheep are findable.

## 1.21 · The Sea That Fell Up

The first of the four arrows.

![The Sea That Fell Up in four pictures: a town with the sea for a ceiling and a waterspout in the middle, a reef with five jellyfish in a row, a star looking out of a striped lighthouse, and a very large round fish with a worried face](shots/sea/sea.jpg)

### What's new

* **Chapter 48,** with the sixth star at the end of it.
* **Two new places,** Drip End and High Tide, and a waybell called Splash. The big spoon asks where you'd like to go.
* **The Plug,** and the Splots. There's a way past without fighting.
* **Four new people** in the Book of Everybody, two pages in the fieldbook, two pictures in The Story So Far, three tunes and a yellow umbrella.

A save has one new thing in it. Older saves open with Nought still wondering.

### What the checks found before anybody else did

* **The journal went round in circles.** It works out the end of a chapter by walking there in its head, and it didn't know a spoon could go to two places. It said "Take the big spoon" when it meant the waterspout.
* **Somebody couldn't get home from Nought's.** Only in the tests. The walker didn't know about the three jumps.
* **There was no loose page** to lead from the last chapter to this one.
* **Both maps were too big for the page,** and covered up their own names. A map can't do that any more.
* **Dabble's portrait was taken in the middle of a blink.**
* **The front page said there were 87 people.** There are 112. It's counted from the game now.

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What a real Tekko did is [below](#physical-121).

* **Every route and check: 228 of 228,** and 228 of 228 with the memory and arithmetic checkers on.
* **Pictures:** all five parts of the graphics checks, 120 different pictures among them, and all six parts of the visibility survey.
* **Busy views:** all seven places are inside their limits, and no limit moved.
* **Flashing:** nothing flashes, in 31,196 looks at every journey and 509 places.
* **Filming and jumps:** 67 people, none of them moving badly, and nobody jumps. 8,460 poses for whoever you're up against.
* **Packaged journeys:** 119 of 119 play from start to finish with their rewards checked.
* **Rough handling:** 7,961 moments from 119 journeys. 187,211 spoiled saves and none of them opened. Of 199,025 forged ones, 170,240 were refused and 28,785 opened and played safely.
* **119 children** pressing everything for ten minutes each: nobody found a crash, a trap or a broken save. These are pretend children, made by a program.
* **Looking at everything within reach,** from every moment of every journey: 395,642 things from 7,961 moments, and none of them caused any trouble.
* **Words:** 12,933 lines read, no slips.
* **Old saves:** every layout since the first opens.
* **ARMv7, under emulation:** all 228 routes and checks, the old saves and the sound.

The package is 36.9 MB, SHA-256 `f1de09cb2e3982d0fd92614c7a84e6e4d71e4b25c8fe5d847afa3d99afeb8687`.

### Physical 1.21

One real Tekko, the second, plugged in, at 480 wide with sound on. This is the finished build, played from a folder of its own before it was installed. Nobody's own traveler was used.

| | Per second | Median | 95th | 99th | Worst |
|---|---|---|---|---|---|
| [`fellup`, playing, on the second](../benchmarks/tekko/1.21-second-fellup-480.csv.gz) | 54.1 | 18.1 | 18.9 | 36.3 | 45.1 |

Times are in milliseconds.

* **An umbrella, three gutters, five jellyfish and a fish with hiccups,** with the rewards still there after reloading.
* **Saving and memory:** the slowest save took 206 ms. The most memory it used was 54,084 KB.
* **Installed over 1.20,** with the saves the same to the last byte, and 1.20 kept beside it at `.pre-121`. It started in 3,321 ms.
* **The original and the third weren't used.** They have 1.11 and 1.10, and get the newest build when they're back.
* **Still to do by hand:** whether the jellyfish feel bouncy, and whether the gutters can be worked out.

## 1.22 · The Longest Playtime

The second of the four arrows.

![The Longest Playtime in four pictures: a red brick school with a bell tower and small clouds playing, the clouds standing in a line on chalk circles, a seesaw by the tower, and a cross-looking wind in gold glasses in a school hallway](shots/dawdle/dawdle.jpg)

### What's new

* **Chapter 49,** with the seventh star at the end of it.
* **Two new places,** Dawdle and the Long Hallway, and a waybell called Five More Minutes.
* **The Headwind,** and the paper darts. There's a way past without fighting.
* **Four new pages** in the Book of Everybody, two in the fieldbook, two pictures in The Story So Far, three tunes and a paper crown.

A save has one new thing in it. Older saves open with Nought still listening.

### What the checks found before anybody else did

* **The Headwind never shouted.** It only shouted at people it could see, and the way to win is to hide behind a desk. Now it knows you're there.
* **The small clouds looked like rocks,** and the school had walls so thick that they'd swallowed the roof.
* **The seesaw sent you higher than the tower.** It's gentler now.
* **A paper dart had nothing on it.** It has a face, and some spelling.
* **All 720 ways** of asking six small clouds in turn get you a line in the end.

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What a real Tekko did is [below](#physical-122).

* **Every route and check: 230 of 230,** and 230 of 230 with the memory and arithmetic checkers on.
* **Pictures:** all five parts of the graphics checks, 121 different pictures among them, and all six parts of the visibility survey.
* **Busy views:** all seven places are inside their limits, and no limit moved.
* **Flashing:** nothing flashes, in 32,543 looks at every journey and 517 places.
* **Filming and jumps:** 67 people, none of them moving badly, and nobody jumps. 8,820 poses for whoever you're up against.
* **Packaged journeys:** 120 of 120 play from start to finish with their rewards checked.
* **Rough handling:** 8,316 moments from 120 journeys. 195,501 spoiled saves and none of them opened. Of 207,900 forged ones, 178,141 were refused and 29,759 opened and played safely.
* **120 children** pressing everything for ten minutes each: nobody found a crash, a trap or a broken save. These are pretend children, made by a program.
* **Looking at everything within reach,** from every moment of every journey: 383,847 things from 7,727 moments, and none of them caused any trouble.
* **Words:** 13,114 lines read, no slips.
* **Old saves:** every layout since the first opens.
* **ARMv7, under emulation:** all 230 routes and checks, the old saves and the sound.
* **Found later, and still in this build:** the edge of the grass in Dawdle can flicker beside the waybell, from a few places near it. These journeys never looked from one of them, and a 1.25 journey did. The hatch on Grub's kitchen is squashed, too. Both are put right in 1.25.

The package is 37.7 MB, SHA-256 `dbb1edf19b71bbc57df40d342b12f8c4317cc6a325a4c191fc056bff7d6744e3`.

### Physical 1.22

One real Tekko, the second, plugged in, at 480 wide with sound on. This is the finished build, played from a folder of its own before it was installed. Nobody's own traveler was used.

| | Per second | Median | 95th | 99th | Worst |
|---|---|---|---|---|---|
| [`playtime`, playing, on the second](../benchmarks/tekko/1.22-second-playtime-480.csv.gz) | 54.1 | 18.1 | 18.9 | 36.2 | 59.6 |

Times are in milliseconds.

* **A playtime, six small clouds in a line, and a wind with glasses on,** with the rewards still there after reloading.
* **Saving and memory:** the slowest save took 53 ms. The most memory it used was 52,880 KB.
* **Installed over 1.21,** with the saves the same to the last byte, and 1.21 kept beside it at `.pre-122`. It started in 3,295 ms.
* **The original and the third weren't used.** They have 1.11 and 1.10, and get the newest build when they're back.
* **Still to do by hand:** whether the clues for lining up are fair, and whether it all feels like playtime.

## 1.23 · The Other Way Up

The third of the four arrows, which was right all along.

![The Other Way Up in four pictures: a town hanging from a stone ceiling at sunset, the same town the right way up with a teapot overhead, a lantern with a face, and a cross Chandelier in a ballroom with four small candles](shots/topsy/topsy.jpg)

### What's new

* **Chapter 50,** with the eighth star at the end of it.
* **Two new places,** which are the same place. There's a waybell called Gnod.
* **The Chandelier,** and the candlewicks. There's a way past without fighting.
* **Three new people** in the Book of Everybody, two of them upside down. Two pages in the fieldbook, two pictures in The Story So Far, three tunes and a boot for your head.

A save has one new thing in it. Older saves open with number seven hanging by its knees.

### What the checks found before anybody else did

* **There was a Tumble already.** The shoemaker had borrowed the name from somebody who washes socks. The shoemaker's called Upsy now.
* **Number eight vanished in the middle of talking to you.** It waits till it's finished.
* **Uncle Loft was standing on his armchair.**
* **All 24 ways to have supper** end in supper, and the arrow never sends you back to a lantern you've already looked at.

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What a real Tekko did is [below](#physical-123).

* **Every route and check: 232 of 232,** and 232 of 232 with the memory and arithmetic checkers on.
* **Pictures:** all five parts of the graphics checks, 122 different pictures among them, and all six parts of the visibility survey.
* **Busy views:** all seven places are inside their limits, and no limit moved.
* **Flashing:** nothing flashes, in 33,921 looks at every journey and 524 places.
* **Filming and jumps:** 67 people, none of them moving badly, and nobody jumps. 9,180 poses for whoever you're up against.
* **Packaged journeys:** 121 of 121 play from start to finish with their rewards checked.
* **Rough handling:** 8,681 moments from 121 journeys. 204,040 spoiled saves and none of them opened. Of 217,025 forged ones, 186,251 were refused and 30,774 opened and played safely.
* **121 children** pressing everything for ten minutes each: nobody found a crash, a trap or a broken save. These are pretend children, made by a program.
* **Looking at everything within reach,** from every moment of every journey: 432,963 things from 8,681 moments, and none of them caused any trouble.
* **Words:** 13,298 lines read, no slips.
* **Old saves:** every layout since the first opens.
* **ARMv7, under emulation:** all 232 routes and checks, the old saves and the sound.
* **One part was run twice.** The computer the checks run on ran out of room partway, and some pictures came out cut short. That was the computer and not the game. Every one of those parts was run again from the start, with room, and passed.
* **Found later, and still in this build:** the edge of the grass in Dawdle can flicker beside the waybell, from a few places near it. These journeys never looked from one of them, and a 1.25 journey did. The hatch on Grub's kitchen is squashed, too. Both are put right in 1.25.

The package is 38.6 MB, SHA-256 `0779c3cf16bc6470000deddd16702b3335a07a6be1723eab00f45e6b638a3b22`.

### Physical 1.23

One real Tekko, the second, plugged in, at 480 wide with sound on. This is the finished build, played from a folder of its own before it was installed. Nobody's own traveler was used.

| | Per second | Median | 95th | 99th | Worst |
|---|---|---|---|---|---|
| [`topsy`, playing, on the second](../benchmarks/tekko/1.23-second-topsy-480.csv.gz) | 54.1 | 18.1 | 18.9 | 36.2 | 54.5 |

Times are in milliseconds.

* **A supper eaten backward, seven lanterns and a dance with a Chandelier,** with the rewards still there after reloading.
* **Saving and memory:** the slowest save took 60 ms. The most memory it used was 53,812 KB.
* **Installed over 1.22,** with the saves the same to the last byte, and 1.22 kept beside it at `.pre-123`. It started in 3,332 ms.
* **Installed on the original too,** without the journey, since it's the same hardware. It had gone from 1.11 to 1.22 earlier the same day. Its saves were copied off first both times, and were the same to the last byte after installing and starting. It started 1.23 in 3,387 ms, and keeps 1.11 and 1.22 at `.pre-122` and `.pre-123`.
* **The third wasn't used.** It has 1.10, and gets the newest build when it's back.
* **Still to do by hand:** whether being upside down is fun or just muddling, and whether backward supper is fair.

## 1.24 · On the Tip of My Tongue

The last of the four arrows. It's the one with nothing on it.

![Um in four pictures: a gray island with big blue cards standing on it, a hill going green with three kites over it, the whole island in color, and the inside of an enormous cupboard with two ears sticking up from under a rug](shots/um/um.jpg)

### What's new

* **Chapter 51,** with the ninth star at the end of it. That's all of them.
* **Two new places,** Um and the back of a cupboard, with a waybell called Er.
* **The Dust Bunny,** and three bits of fluff. There's a way past without fighting.
* **Three new people** in the Book of Everybody. Two pages in the fieldbook, two pictures in The Story So Far, three tunes and a propeller cap.

A save has one new thing in it. Older saves open with one arrow still empty.

### What the checks found before anybody else did

* **You could go round the back of the cards and look.** Now they're the same on both sides until you turn them over.
* **The color waited for people to stop talking.** Somebody shouted "KITES!" at a gray hill. Now it spreads while they're shouting, and you get a good view.
* **The Dust Bunny gave up after one go,** and nobody had been bumped. It hides three times now.
* **Um was drawn on top of somewhere else** on the big map.

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What a real Tekko did is [below](#physical-124).

* **Every route and check: 234 of 234,** and 234 of 234 with the memory and arithmetic checkers on.
* **Pictures:** all five parts of the graphics checks, 123 different pictures among them, and all six parts of the visibility survey.
* **Busy views:** all seven places are inside their limits, and no limit moved.
* **Flashing:** nothing flashes, in 35,371 looks at every journey and 532 places.
* **Filming and jumps:** 67 people, none of them moving badly, and nobody jumps. 9,540 poses for whoever you're up against.
* **Packaged journeys:** 122 of 122 play from start to finish with their rewards checked.
* **Rough handling:** 9,072 moments from 122 journeys. 213,167 spoiled saves and none of them opened. Of 226,800 forged ones, 194,972 were refused and 31,828 opened and played safely.
* **122 children** pressing everything for ten minutes each: nobody found a crash, a trap or a broken save. These are pretend children, made by a program.
* **Looking at everything within reach,** from every moment of every journey: 446,399 things from 9,072 moments, and none of them caused any trouble.
* **Words:** 13,477 lines read, no slips.
* **Old saves:** every layout since the first opens.
* **ARMv7, under emulation:** all 234 routes and checks, the old saves and the sound.
* **One part was run twice.** The storybook has more pictures in it now than that check had been told about. The check was put right, and then it passed.
* **Found later, and still in this build:** the edge of the grass in Dawdle can flicker beside the waybell, from a few places near it. These journeys never looked from one of them, and a 1.25 journey did. The hatch on Grub's kitchen is squashed, too. Both are put right in 1.25.

The package is 39.4 MB, SHA-256 `de148018050dc71cec550f644f138add26550b8f5131fc62b9abe64d6341cb0f`.

### Physical 1.24

One real Tekko, the second, plugged in, at 480 wide with sound on. This is the finished build, played from a folder of its own before it was installed. Nobody's own traveler was used.

| | Per second | Median | 95th | 99th | Worst |
|---|---|---|---|---|---|
| [`um`, playing, on the second](../benchmarks/tekko/1.24-second-um-480.csv.gz) | 54.2 | 18.1 | 18.9 | 36.2 | 66.6 |

Times are in milliseconds.

* **Eight cards, one very big cupboard and a rabbit with its name back,** with the rewards still there after reloading.
* **Saving and memory:** the slowest save took 56 ms. The most memory it used was 54,912 KB.
* **Installed over 1.23,** with the saves the same to the last byte, and 1.23 kept beside it at `.pre-124`. It started in 3,387 ms.
* **Installed on the original too,** without the journey, since it's the same hardware. Its saves were copied off first, and were the same to the last byte after installing and starting. It started in 3,349 ms, and keeps 1.23 at `.pre-124`.
* **The third wasn't used.** It has 1.10, and gets the newest build when it's back.
* **Still to do by hand:** whether the pairs are findable, and whether the gray island looks forgotten and not broken.

## 1.25 · Here I Come

The finale of the Starless Isles.

![The finale in four pictures: friends gathered round Nought's stool, hiding behind a rock from three stars with lights, joining up nine stars into a cat, and the same cat in the night sky over Brindlewick](shots/skyful/skyful.jpg)

### What's new

* **Chapter 52.** Five friends to invite, a turn at hiding, and counting to ten.
* **Your own constellation.** Nine stars, sixteen names, and it's in the sky over Brindlewick.
* **The Dark Bit,** behind Nought's house, with the Shush and three whispers past a gold line. There's a way past without fighting.
* **A sky with everybody in it.** Two pages in the fieldbook, two pictures in The Story So Far, three tunes and a starry nightcap.

A save has three new things in it. Older saves open with the gap still there.

### What the checks found before anybody else did

* **One of the stars walked straight through a rock** on its way round. It goes round now.
* **The sky waited for the shouting to stop.** Now it comes out in the middle of HERE I COME.
* **Something from past the gold line** showed up in the middle of hide-and-seek. Nothing over there bothers you while you're hiding.
* **"The whole sky" was about thirty stars.** It's a lot more than that now.
* **The grass in Dawdle flickered beside the waybell.** The edge of it was exactly as high as the bell's foot. It has been like that since 1.22, and this is the first journey to look from the right place. The grass stops sooner now.
* **Grub's hatch was squashed flat against the kitchen.** It has a proper counter now.

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What a real Tekko did is [below](#physical-125).

* **Every route and check: 236 of 236,** and 236 of 236 with the memory and arithmetic checkers on.
* **Pictures:** all five parts of the graphics checks, 124 different pictures among them, and all six parts of the visibility survey.
* **Busy views:** all seven places are inside their limits, and no limit moved.
* **Flashing:** nothing flashes, in 36,926 looks at every journey and 539 places.
* **Filming and jumps:** 67 people, none of them moving badly, and nobody jumps. 9,900 poses for whoever you're up against.
* **Packaged journeys:** 123 of 123 play from start to finish with their rewards checked.
* **Rough handling:** 9,489 moments from 123 journeys. 222,889 spoiled saves and none of them opened. Of 237,225 forged ones, 204,319 were refused and 32,906 opened and played safely.
* **123 children** pressing everything for ten minutes each: nobody found a crash, a trap or a broken save. These are pretend children, made by a program.
* **Looking at everything within reach,** from every moment of every journey: 471,297 things from 9,489 moments, and none of them caused any trouble.
* **Words:** 13,616 lines read, no slips.
* **Old saves:** every layout since the first opens.
* **ARMv7, under emulation:** all 236 routes and checks, the old saves and the sound.
* **All of it was run twice.** The first time, two journeys looked at the waybell in Dawdle from just the right place, and saw the edge of the grass flicker. That grass has been there since 1.22. It was put right, and so was the squashed hatch on Grub's kitchen. Then everything was run again from the start, and it all passed.

The package is 40.2 MB, SHA-256 `1bc425e99653d50b49180c448c1f59efe6fea7b26a5f7bb6cf211869851323df`.

### Physical 1.25

One real Tekko, the second, plugged in, at 480 wide with sound on. This is the finished build, played from a folder of its own before it was installed. Nobody's own traveler was used.

| | Per second | Median | 95th | 99th | Worst |
|---|---|---|---|---|---|
| [`hereicome`, playing, on the second](../benchmarks/tekko/1.25-second-hereicome-480.csv.gz) | 54.2 | 18.1 | 18.8 | 36.2 | 51.4 |

Times are in milliseconds.

* **Everybody home, a very loud count to ten and a picture made of stars,** with the rewards still there after reloading.
* **Saving and memory:** the slowest save took 63 ms. The most memory it used was 55,440 KB.
* **Installed over 1.24,** with the saves the same to the last byte, and 1.24 kept beside it at `.pre-125`. It started in 3,358 ms.
* **Installed on the original too,** without the journey, since it's the same hardware. Its saves were copied off first, and were the same to the last byte after installing and starting. It started in 3,376 ms, and keeps 1.24 at `.pre-125`.
* **The third wasn't used.** It has 1.10, and gets the newest build when it's back.
* **Still to do by hand:** whether hiding feels fair, whether the dark is cozy and not scary, and whether nine stars are easy to choose.

## 1.26 · Everybody Heard

What everybody thought about the sky.

![Four pictures from the day out: Mizzle in the snow beside a cloud being a snowman, Mrs. Overhead under the hanging houses of Bellbough, Nought in a tall blue nightcap by the cottage, and Pip saying what the new stars are called](shots/dayout/dayout.jpg)

### What's new

* **Seventy-five new things to say,** some of them with the name you picked.
* **Nine visitors, one to a town,** and then Nought, at your house.
* **A paper star** by every town's spare chair, lit when it's dark.
* **All four pets** have something to say about it at night.
* **Two notices,** both on the board, in the quest list and on the maps.

A save has three new words in it. Older saves open as they were.

### What the checks found before anybody else did

* **The visitors were in the way before they'd arrived.** You could have walked into somebody who wasn't there yet.
* **Arriving at Um sent 413 KB of island in one frame.** That has been there since 1.24. It's spread over a few frames now, and the check that weighs busy views plays this journey as well as the old one.

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What a real Tekko did is [below](#physical-126).

* **Every route and check: 238 of 238,** and 238 of 238 with the memory and arithmetic checkers on.
* **Pictures:** all five parts of the graphics checks, 125 different pictures among them, and all six parts of the visibility survey.
* **Busy views:** all seven places are inside their limits, and no limit moved.
* **Flashing:** nothing flashes, in 38,624 looks at every journey and 539 places.
* **Filming and jumps:** 67 people, none of them moving badly, and nobody jumps. 9,900 poses for whoever you're up against.
* **Packaged journeys:** 124 of 124 play from start to finish with their rewards checked.
* **Rough handling:** 9,919 moments from 124 journeys. 232,935 spoiled saves and none of them opened. Of 247,975 forged ones, 213,896 were refused and 34,079 opened and played safely.
* **124 children** pressing everything for ten minutes each: nobody found a crash, a trap or a broken save. These are pretend children, made by a program.
* **Looking at everything within reach,** from every moment of every journey: 488,677 things from 9,919 moments, and none of them caused any trouble.
* **Words:** 13,749 lines read, no slips.
* **Old saves:** every layout since the first opens.
* **ARMv7, under emulation:** all 238 routes and checks, the old saves and the sound.
* **Three of the five parts of the graphics checks were run twice.** The computer ran out of room for the pictures the first time. Nothing was changed, and they passed.

The package is 41.0 MB, SHA-256 `b3a914f959bb13802286d03987b1369e06d9fb325a6290ece0a52e42f79f3f43`.

### Physical 1.26

One real Tekko, the original, plugged in, at 480 wide with sound on. This is the finished build, played from a folder of its own before it was installed. Nobody's own traveler was used.

| | Per second | Median | 95th | 99th | Worst |
|---|---|---|---|---|---|
| [`dayout`, playing, on the original](../benchmarks/tekko/1.26-original-dayout-480.csv.gz) | 54.1 | 18.1 | 18.9 | 36.2 | 66.7 |

Times are in milliseconds.

* **Nine visitors, a view about a constellation and somebody for supper,** with the rewards still there after reloading.
* **Saving and memory:** the slowest save took 59 ms. The most memory it used was 57,072 KB.
* **Installed over 1.25,** with the saves the same to the last byte, and 1.25 kept beside it at `.pre-126`. It started in 3,456 ms.
* **Installed on the original too,** which is the one that played the journey. Its saves were copied off first, and were the same to the last byte after installing and starting. It started in 3,407 ms, and keeps 1.25 at `.pre-126`.
* **The third wasn't used.** It has 1.10, and gets the newest build when it's back.
* **Still to do by hand:** whether anybody notices who has come to visit, and whether they go back to look.

## 1.27 · Flying Lessons

Up, Fetch, and Mind the Curtains.

![Four pictures from the lessons: Cinder gliding through a dandelion clock, Cinder holding a turnip instead of some glasses, Cinder puffing at a hilltop lamp, and a much bigger Cinder in the village at night](shots/hophill/hophill.jpg)

### What's new

* **Hop Hill,** over the stile in the back yard, with a flying school on it.
* **Three lessons,** and a flight you steer.
* **Cinder, big or little,** whenever you like.
* **Something nice, most days,** a longer glide, and a warm glow after dark.
* **Auntie Billow** has a page in the bestiary. The notice is on the board, in the quest list and on the maps.

A save has one new word in it. Older saves open as they were.

### What the checks found before anybody else did

* **The pilot went round and round for ever.** Cinder couldn't turn tightly enough to come back for a clock, and with all five she wouldn't come down. She turns quicker now, and lands by herself after the fifth.
* **The button for big or little was the button for the next page.** It's R2 now.
* **A grown-up Cinder hid behind her own notice** at the measuring post.
* **Four places had maps that nobody could open.** In Osier, the Midwinter Fair, the Copper Kettle's cellar and here on the hill, the map button showed Brindlewick. The first three had been like that since they were built. All 117 places are checked now.
* **Three tunes would have turned into other tunes.** A save remembers what you've heard by its number, and the new tune had been put in the middle of the list. It's on the end now, and the build stops if one ever moves.

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What a real Tekko did is [below](#physical-127).

* **Every route and check: 240 of 240,** and 240 of 240 with the memory and arithmetic checkers on.
* **Pictures:** all five parts of the graphics checks, 126 different pictures among them, and all six parts of the visibility survey.
* **Busy views:** all seven places are inside their limits, and no limit moved.
* **Flashing:** nothing flashes, in 38,826 looks at every journey and 550 places.
* **Filming and jumps:** 67 people, none of them moving badly, and nobody jumps. 9,900 poses for whoever you're up against.
* **Packaged journeys:** 125 of 125 play from start to finish with their rewards checked.
* **Rough handling:** 10,009 moments from 125 journeys. 235,030 spoiled saves and none of them opened. Of 250,225 forged ones, 215,720 were refused and 34,505 opened and played safely.
* **125 children** pressing everything for ten minutes each: nobody found a crash, a trap or a broken save. These are pretend children, made by a program.
* **Looking at everything within reach,** from every moment of every journey: 495,265 things from 10,009 moments, and none of them caused any trouble.
* **Words:** 13,836 lines read, no slips.
* **Old saves:** every layout since the first opens.
* **ARMv7, under emulation:** all 240 routes and checks, the old saves and the sound.
* **The full run was started twice.** One of the new checks used the wrong name for a place and wouldn't compile. It was put right and everything ran from the beginning.
* **The last test stopped itself at first.** The one that looks at everything within reach picks things in a shuffled order. 1.27 has new places to visit, and that made its shuffle go round and round the same few. It noticed and wouldn't start. The shuffle was mended and the whole test run again. Nothing in the game had to change.

The package is 41.1 MB, SHA-256 `010ae59639d447e7e08b1bb5e9b6df50e19a9437bbe4ed8ca180f9575ad21fc5`.

### Physical 1.27

One real Tekko, the second, plugged in, at 480 wide with sound on. This is the finished build, played from a folder of its own before it was installed. Nobody's own traveler was used.

| | Per second | Median | 95th | 99th | Worst |
|---|---|---|---|---|---|
| [`flyinglessons`, playing, on the second](../benchmarks/tekko/1.27-second-flyinglessons-480.csv.gz) | 51.5 | 18.1 | 36.2 | 36.5 | 78.7 |

Times are in milliseconds.

* **All three flying lessons, seven lamps lit from the air and one very grown-up dragon,** with the rewards still there after reloading.
* **Saving and memory:** the slowest save took 99 ms. The most memory it used was 51,832 KB.
* **Installed over 1.26,** with the saves the same to the last byte, and 1.26 kept beside it at `.pre-127`. It started in 3,450 ms.
* **Installed on the original too,** without the journey, since it's the same hardware. Its saves were copied off first, and were the same to the last byte after installing and starting. It started in 3,394 ms, and keeps 1.26 at `.pre-127`.
* **The third wasn't used.** It has 1.10, and gets the newest build when it's back.
* **Still to do by hand:** whether gliding feels good in small hands, and whether anybody keeps her little.

## 1.28 · The Old Post Roads

Six letters, slightly late.

![Four pictures from the story: a snail in a blue post cap on a counter, Cinder and the traveler by a dark lamp with a paper moth asleep on it, Hettie reading a letter about a very long towel, and a row of lamps coming on a long way off in the dark](shots/postroads/postroads.jpg)

### What's new

* **A new campaign,** the 53rd story, with two story cards and two tunes.
* **The Sorting Office** and **the old post road,** both on the maps.
* **Six letters to sort,** nine lamps to light, and six people to find.
* **Express** has a page in the bestiary. The notice is on the board and in the journal.
* **More room** for story cards and people, so the rest of the Dragon Roads will fit.

A save has one new word in it, and up to eight more once the bestiary needs them. Older saves open as they were.

### What the checks found before anybody else did

* **The needle pointed at a place you couldn't get to yet,** if the lessons or Rime were still to come. It goes to whichever has to come first now.
* **The needle pointed back out of the door** for anybody with a different story picked. In here it's always the next step.
* **The new story pushed in at the top of the notice board,** in front of the long story's next chapter. It waits its turn now.
* **You could see into Express's shell** from the front of the counter. It has two sides now.
* **The far lamps were hard to see,** and they're what the whole story is for. They're bigger, and they come on one at a time.
* **Cinder spun round in one go** if she turned to look at a lamp while she was still on her way to it. She looks where she's going now, and then at the lamp.

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What a real Tekko did is [below](#physical-128).

* **Every route and check: 242 of 242,** and 242 of 242 with the memory and arithmetic checkers on.
* **Pictures:** all five parts of the graphics checks, 127 different pictures among them, and all six parts of the visibility survey.
* **Busy views:** all seven places are inside their limits, and no limit moved.
* **Flashing:** nothing flashes, in 39,372 looks at every journey and 564 places.
* **Filming and jumps:** 67 people, none of them moving badly, and nobody jumps. 9,900 poses for whoever you're up against.
* **Packaged journeys:** 126 of 126 play from start to finish with their rewards checked.
* **Rough handling:** 10,237 moments from 126 journeys. 240,362 spoiled saves and none of them opened. Of 255,925 forged ones, 220,658 were refused and 35,267 opened and played safely.
* **126 children** pressing everything for ten minutes each: nobody found a crash, a trap or a broken save. These are pretend children, made by a program.
* **Looking at everything within reach,** from every moment of every journey: 501,275 things from 10,237 moments, and none of them caused any trouble.
* **Words:** 13,956 lines read, no slips.
* **Old saves:** every layout since the first opens.
* **ARMv7, under emulation:** all 242 routes and checks, the old saves and the sound.
* **The full run was started twice.** The first one caught Cinder spinning on the spot on the old road, when you stopped while she was puffing at a lamp. She was being turned twice at once. It was put right and everything ran from the beginning.

The package is 41.4 MB, SHA-256 `524fe06f7a4a1e87e12d8b58e7c09a6e2c5babcbf1fd29b7fe243c1b45efd8b3`.

### Physical 1.28

One real Tekko, the original, plugged in, at 480 wide with sound on. This is the finished build, played from a folder of its own before it was installed. Nobody's own traveler was used.

| | Per second | Median | 95th | 99th | Worst |
|---|---|---|---|---|---|
| [`postroads`, playing, on the original](../benchmarks/tekko/1.28-original-postroads-480.csv.gz) | 51.9 | 18.1 | 35.6 | 36.4 | 81.0 |

Times are in milliseconds.

* **The whole of the old post road:** the Sorting Office, a very fast snail, nine lamps and six letters, with the rewards still there after reloading.
* **Saving and memory:** the slowest save took 98 ms. The most memory it used was 54,756 KB.
* **Installed over 1.27,** with the saves the same to the last byte, and 1.27 kept beside it at `.pre-128`. It started in 3,385 ms.
* **Installed on the original too,** which is the one that played the journey. Its saves were copied off first, and were the same to the last byte after installing and starting. It started in 3,410 ms, and keeps 1.27 at `.pre-128`.
* **The third wasn't used.** It has 1.10, and gets the newest build when it's back.
* **Still to do by hand:** whether the road is too dark for anybody, and whether the sums over the pigeonholes are the right size.

## 1.29 · Warm Rock

It was only meant to be for the evening.

![Four pictures of Warm Rock after dark: the round valley with a big golden dragon, three very small dragons on their mats, Cinder beside a silver dragon in the bath, and six dragons in a row looking at nine little lamps](shots/warmrock/warmrock.jpg)

### What's new

* **A new place and the 54th story,** with two story cards and two tunes.
* **Six post dragons,** each the color of the keepsake it left behind.
* **Three baths, five eggs and three lessons.**
* **Three new pages in the bestiary.** The notice is on the board, and the story is in the journal.

A save has one new word in it. Older saves open as they were.

### What the checks found before anybody else did

* **Warm Rock's map showed Brindlewick.** So did four other places' maps, which is why [1.27](#127--flying-lessons) has that fix.
* **The paving flickered,** because some of the stones overlapped. They've been laid again.
* **Three caves were inside the rock,** where nobody could see them.
* **Cinder didn't come in with you.** She does now.
* **The slate stood in front of the best view in the valley.** It's moved to one side.

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What a real Tekko did is [below](#physical-129).

* **Every route and check: 244 of 244,** and 244 of 244 with the memory and arithmetic checkers on.
* **Pictures:** all five parts of the graphics checks, 128 different pictures among them, and all six parts of the visibility survey.
* **Busy views:** all seven places are inside their limits, and no limit moved.
* **Flashing:** nothing flashes, in 39,878 looks at every journey.
* **Filming and jumps:** 67 people, none of them moving badly, and nobody jumps. 9,900 poses for whoever you're up against.
* **Packaged journeys:** 127 of 127 play from start to finish with their rewards checked.
* **Rough handling:** 10,451 moments from 127 journeys. 245,356 spoiled saves and none of them opened. Of 261,275 forged ones, 225,255 were refused and 36,020 opened and played safely.
* **127 children** pressing everything for ten minutes each: nobody found a crash, a trap or a broken save. These are pretend children, made by a program.
* **Looking at everything within reach,** from every moment of every journey: 516,790 things from 10,451 moments, and none of them caused any trouble.
* **Words:** 14,076 lines read, no slips.
* **Old saves:** every layout since the first opens.
* **ARMv7, under emulation:** all 244 routes and checks, the old saves and the sound.
* **It took more than one go.** Two checks were still counting the stories from before, and one name in the bestiary was too long for its page. The long journey through every story was still expecting the one before to be the last. Those four were put right. The pictures, the jumps, the filming and the flashing were then all run again from the start, and everything passed.

The package is 41.7 MB, SHA-256 `50cb8462fc160d9e5cadd912a349a5d52028f8cfce8fb80a9a69289039a3b3b1`.

### Physical 1.29

One real Tekko, the second, plugged in, at 480 wide with sound on. This is the finished build, played from a folder of its own before it was installed. Nobody's own traveler was used.

| | Per second | Median | 95th | 99th | Worst |
|---|---|---|---|---|---|
| [`warmrock`, playing, on the second](../benchmarks/tekko/1.29-second-warmrock-480.csv.gz) | 52.3 | 18.1 | 27.5 | 36.4 | 80.1 |

Times are in milliseconds.

* **A whole evening at Warm Rock:** three baths, five eggs, three lessons and six dragons looking out, with the rewards still there after reloading.
* **Saving and memory:** 230 saves, 44 ms in the middle, 72 at the 95th and 80 at worst. 107 took over 60 ms and 0 over 100, and the picture waits for each one. The most memory it used was 54,732 KB.
* **Installed on the third, over 1.28**, without playing the journey, since it's the same hardware. Its saves were copied off first. The saves were the same to the last byte after installing and starting. It started in 3,404 ms, and keeps 1.28 at `.pre-129`.
* **Installed on the original, over 1.28**, without playing the journey, since it's the same hardware. Its saves were copied off first. The saves were the same to the last byte after installing and starting. It started in 3,462 ms, and keeps 1.28 at `.pre-129`.
* **The second wasn't plugged in when this was installed.** It has 1.28, and gets the newest build when it's back.
* **Still to do by hand:** whether the baths are easy to get right, whether the lessons go at a good speed, and whether it feels as warm as it should.

## 1.30 · Safe and Sound Again

There's no new story in this one. It's all things that were already there, working better.

![Six people talking to you, close up: Fathom fishing, Mumble in the library, Dab the painter, Teasel by the lake, Bodge at the fair, and Velvet the mole](shots/faces/faces.jpg)

### Moving about, and things with some shape to them

![Four pictures: running with the sword streaming out behind, a sword cut with a gold trail, Hop Hill with tufts of grass and daisies, and three small dragons on fat round cushions](shots/faces/sword.jpg)

* **The sword is held properly.** Running, it used to stick out sideways, flat, like a tray. Now it hangs low at your side when you walk, and streams out behind you when you run, with the edge down. It stays there through a jump or a roll, and comes round to the front for the first cut.
* **The staff stays clear of your boots** when you run.
* **Wildflowers have petals.** The ones by the road in Hearthvale were flat triangles. Now they have five petals in a cup, a heart and a stalk. Leaves on the wind are folded down the middle, and turn over.
* **Hop Hill has more on it.** Tufts of grass, daisies in drifts, humps of turf, half-buried stones, an edge to the path, molehills, and lilies on the pond.
* **Warm Rock has thicker paving,** and the three little ones each have a fat cushion with a button and tassels.
* **There's a new test for how a sword is carried.** It follows a walk, a run, a jump, a roll, a stop, and a cut straight from a run. The blade can't lie flat, touch the ground or change direction in a jump.

### What was wrong, and isn't now

* **You couldn't see who was talking.** About forty people were behind your own head, or a boat, or a tree trunk. That was most of the shopkeepers upstairs, everybody in Osier and everybody at the fair. A new check walks up to 114 people from every side there's room to stand, and makes sure that you can see all of them.
* **Rewards went by without a word.** Since [The Sea That Fell Up](#121--the-sea-that-fell-up), each story has ended with a line like "+100 XP, +80 coins", and the last thing anybody said was written over the top of it. The coins were always paid, but nobody ever saw it say so. The tin whistle and Fathom's float had the same trouble. Notices wait until everybody's finished talking now.
* **The game started slowly.** Nearly half of it was spent waiting for the sound to wake up.
* **The village was full.** A busy view of Hearthvale was 36 triangles under its limit. It's 1,258 under now, because fields that are a long way off are drawn more simply. In the 32 views that were compared, 32 pixels at most had changed.
* **Two lists were nearly full.** The notice board had room for 64 stories and the save had room for 96 tunes. Both would have filled up in the next few releases.

### Starting up, on a real Tekko

| From | 1.23 | 1.30 |
| --- | --- | --- |
| Nothing at all in memory | 4,474 ms | 3,060 and 3,035 ms |

These were short runs from a test folder on the second Tekko, before the release was finished. The finished one is [below](#physical-130).

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What a real Tekko did is [below](#physical-130).

* **Every route and check: 245 of 245,** and 245 of 245 with the memory and arithmetic checkers on.
* **Pictures:** all five parts of the graphics checks, 128 different pictures among them, and all six parts of the visibility survey.
* **Busy views:** all seven places are inside their limits, and no limit moved.
* **Flashing:** nothing flashes, in 39,878 looks at every journey.
* **Filming and jumps:** 67 people, none of them moving badly, and nobody jumps. 9,900 poses for whoever you're up against.
* **Packaged journeys:** 127 of 127 play from start to finish with their rewards checked.
* **Rough handling:** 10,451 moments from 127 journeys. 245,356 spoiled saves and none of them opened. Of 261,275 forged ones, 225,255 were refused and 36,020 opened and played safely.
* **127 children** pressing everything for ten minutes each: nobody found a crash, a trap or a broken save. These are pretend children, made by a program.
* **Looking at everything within reach,** from every moment of every journey: 516,790 things from 10,451 moments, and none of them caused any trouble.
* **Words:** 14,076 lines read, no slips.
* **Old saves:** every layout since the first opens.
* **ARMv7, under emulation:** all 245 routes and checks, the old saves and the sound.
* **Holding a sword:** the new check follows it through a walk, a run, a jump, a roll, a stop and a cut straight from a run, and it's never flat or on the ground.
* **Talking to people:** all 114 who can talk are in view when they do.
* **It took more than one go.** The first full run found something flashing in one journey, and it was an old fault. In the room over the kitchen, the painted hills outside the window overlapped at exactly the same distance. They're one in front of the other now, and that journey was looked at 2,213 times without a flash. One picture check was still looking for Pocket's raincoat where it used to be, behind your head. The pictures, the jumps, the filming and the flashing were then all run again from the start.

The package is 41.7 MB, SHA-256 `7b09b6cee25ac25e63e2de508dd77f43adefbce4ff51c21dc8c87881fda5f4d9`.

### Physical 1.30

One real Tekko, the original, plugged in, at 480 wide with sound on. This is the finished build, played from a folder of its own before it was installed. Nobody's own traveler was used.

| | Per second | Median | 95th | 99th | Worst |
|---|---|---|---|---|---|
| [`snaffles`, playing, on the original](../benchmarks/tekko/1.30-original-snaffles-480.csv.gz) | 53.8 | 18.1 | 19.0 | 36.3 | 59.9 |

Times are in milliseconds.

* **The scuffle in Snaffle Gully,** because it's a few minutes of running about with a sword, with the rewards still there after reloading.
* **Saving and memory:** 84 saves, 13 ms in the middle, 44 at the 95th and 53 at worst. 0 took over 60 ms and 0 over 100, and the picture waits for each one. The most memory it used was 55,312 KB.
* **Installed on the third, over 1.29**, without playing the journey, since it's the same hardware. Its saves were copied off first. The saves were the same to the last byte after installing and starting. It started in 1,901 ms, and keeps 1.29 at `.pre-130`.
* **Installed on the original, over 1.29**, which is the one that played the journey. Its saves were copied off first. The saves were the same to the last byte after installing and starting. It started in 1,925 ms, and keeps 1.29 at `.pre-130`.
* **The second wasn't plugged in when this was installed.** It has 1.28, and gets the newest build when it's back.
* **Still to do by hand:** whether running with a sword feels as good as it looks, on a small screen in somebody's hands.

## 1.31 · Six Kinds of Dragon

Sit very still.

![Four pictures of dragons: a black one lighting a lamp in the forest, a silver one with a row of gold buttons, a pale blue one counting knots in the snow, and all six in a row on a hill with somebody behind an easel](shots/sixkinds/sixkinds.jpg)

### What's new

* **The 55th story,** with two story cards and a tune.
* **Four new dragons with names,** and all six out visiting.
* **Eighteen things to see them do.** Three are only for that kind.
* **Four new pages in the bestiary.** The notice is on the board, and the story is in the journal.

A save has one new word in it. Older saves open as they were.

### What the checks found before anybody else did

* **Saving failed.** The new word was written just before an older one, and a save has to be in order. Two older kinds of word had the same mistake, waiting for the 129th page and the 97th tune. All three are in order now.
* **Nobody was there.** The dragons were drawn with the Starless Isles, so you couldn't see them unless you'd finished that first. A journey played from the very beginning found it.
* **The list of everybody stopped at 128 people.** There are 131 now, and room for more.
* **Cinder stood in front of Bluebell.** The view looks round her.
* **The leaves flickered** in Rusty's pile. They don't touch now.

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What a real Tekko did is [below](#physical-131).

* **Every route and check: 247 of 247,** and 247 of 247 with the memory and arithmetic checkers on.
* **Pictures:** all five parts of the graphics checks, 129 different pictures among them, and all six parts of the visibility survey.
* **Busy views:** all seven places are inside their limits, and no limit moved.
* **Flashing:** nothing flashes, in 40,571 looks at every journey.
* **Filming and jumps:** 67 people, none of them moving badly, and nobody jumps. 9,900 poses for whoever you're up against.
* **Packaged journeys:** 128 of 128 play from start to finish with their rewards checked.
* **Rough handling:** 10,746 moments from 128 journeys. 252,159 spoiled saves and none of them opened. Of 268,650 forged ones, 231,597 were refused and 37,053 opened and played safely.
* **128 children** pressing everything for ten minutes each: nobody found a crash, a trap or a broken save. These are pretend children, made by a program.
* **Looking at everything within reach,** from every moment of 44 of the 128 journeys: 217,333 things from 4,511 moments, and none of them caused any trouble. From this release it plays everything new, and a different third of the rest each time with a new shuffle. Three releases in a row cover them all.
* **Words:** 14,201 lines read, no slips.
* **Old saves:** every layout since the first opens.
* **ARMv7, under emulation:** all 247 routes and checks, the old saves and the sound.
* **Talking to people:** all 118 who can talk are in view when they do.
* **It took more than one go.** The first full run saw Rusty's leaves and Fizz's towel flashing. Each had a front and a back painted in exactly the same place. The leaves are folded and pointed now, the towel is thicker, and the pictures, the jumps, the filming and the flashing were all run again from the start.

The package is 42.0 MB, SHA-256 `e87a2a629c2007b8ca4b4b6efbb3a84a9cb6f26b941ddf6bb6eaaa23a03296e8`.

### Physical 1.31

One real Tekko, the second, plugged in, at 480 wide with sound on. This is the finished build, played from a folder of its own before it was installed. Nobody's own traveler was used.

| | Per second | Median | 95th | 99th | Worst |
|---|---|---|---|---|---|
| [`sixkinds`, playing, on the second](../benchmarks/tekko/1.31-second-sixkinds-480.csv.gz) | 52.4 | 18.1 | 20.9 | 36.4 | 81.2 |

Times are in milliseconds.

* **All six kinds of dragon,** eighteen things to write down and one picture, with the rewards still there after reloading.
* **Saving and memory:** 289 saves, 12 ms in the middle, 72 at the 95th and 100 at worst. 106 took over 60 ms and 0 over 100, and the picture waits for each one. The most memory it used was 55,692 KB.
* **Installed on the third, over 1.30**, without playing the journey, since it's the same hardware. Its saves were copied off first. The saves were the same to the last byte after installing and starting. It started in 1,945 ms, and keeps 1.30 at `.pre-131`.
* **Installed on the original, over 1.30**, without playing the journey, since it's the same hardware. Its saves were copied off first. The saves were the same to the last byte after installing and starting. It started in 1,940 ms, and keeps 1.30 at `.pre-131`.
* **The second wasn't plugged in when this was installed.** It has 1.28, and gets the newest build when it's back.
* **Still to do by hand:** whether it's fun to sit still, and whether anybody guesses a kind before the book says.

**Reading the timings.** The table covers only rows marked `play`. Across all 34,218 frames the maximum was 141.226 ms. Frame 5,012 was a transition, with 99.739 ms inside `finishSave` and 106.032 ms between presentations. Of the 106 intervals with more than 60 ms of save work, 56 were transitions, 41 were play and nine were menu. The timer includes the notice board update after the durable write. The CSV aggregates calls within a frame. The second unit ran the isolated trace before the installation phase and kept 1.28.

## 1.32 · Wings and Weather

On top of all the cloud.

![Four pictures: a silver dragon flying through a ring of cloud, a red dragon over a hedgehog picnic on a drifting blanket, a smiling cloud in glasses and an apron, and a round blue door in the side of an enormous cloud](shots/wings/wings.jpg)

### What's new

* **The 56th story,** with two story cards and two tunes.
* **Flying, properly.** Seven dragons who each fly differently, a loop, and a way of being taken anywhere if you'd rather sit back.
* **A race, three rescues and a new place,** the Airing Cupboard.
* **You can choose the weather,** for a day at a time.
* **Four new pages in the bestiary.** The notice is on the board, the story is in the journal, and the new places are on the maps.

The optional Weather Round record adds a tag and one data word to format 29. Older saves open as they were.

### What the checks found before anybody else did

* **The journal gave up in the cupboard.** If you were following any other story, it didn't say how to get out. It does now.
* **A test tool had stopped building.** The one that looks for flashing had a name in it that 1.30 also used. It's put right in 1.30 and 1.31 as well, before either of them had their full run.
* **Double sheets.** The goose's wings and the washing were each drawn twice in one place, and could have flickered.

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What a real Tekko did is [below](#physical-132).

* **Every route and check: 248 of 248,** and 248 of 248 with the memory and arithmetic checkers on.
* **Pictures:** all five parts of the graphics checks, 130 different pictures among them, and all six parts of the visibility survey.
* **Busy views:** all seven places are inside their limits, and no limit moved.
* **Flashing:** nothing flashes, in 41,267 looks at every journey.
* **Filming and jumps:** 67 people, none of them moving badly, and nobody jumps. 9,900 poses for whoever you're up against.
* **Packaged journeys:** 129 of 129 play from start to finish with their rewards checked.
* **Rough handling:** 11,040 moments from 129 journeys. 258,990 spoiled saves and none of them opened. Of 276,000 forged ones, 237,910 were refused and 38,090 opened and played safely.
* **Automated input stress** ran 129 ten-minute simulations without a reported failure. Human playtesting is still open.
* **Looking at everything within reach,** in a rotating sample of 44 of the 129 journeys: 222,906 things from 4,654 moments, and none of them caused any trouble.
* **Words:** 14,339 lines read, no slips.
* **Old saves:** every layout since the first opens.
* **ARMv7, under emulation:** all 248 routes and checks, the old saves and the sound.
* **Talking to people:** all 122 who can talk are in view when they do.
* **It took more than one go.** The board on Hop Hill has a little cap on one of its posts, and the top of the cap was exactly level with the top of the post, so it flashed. It's a bit higher now, and the pictures, the jumps, the filming and the flashing were all run again from the start.

The package is 42.3 MB, SHA-256 `dfb8719ddf19ebab2d1143da71085dad7d4b452f69fa3a02aa08034e9691e84e`.

### Physical 1.32

The original Tekko ran an automated controller replay at 480 wide with sound, from an isolated folder before installation. It used a disposable traveler. The table covers the 29,844 frames marked `play`. The Weather Round itself is grouped with menu frames in this build.

| | Per second | Median | 95th | 99th | Worst |
|---|---|---|---|---|---|
| [`wings`, playing, on the original](../benchmarks/tekko/1.32-original-wings-480.csv.gz) | 52.5 | 18.1 | 20.7 | 36.4 | 89.7 |

Times are in milliseconds.

* **The Weather Round** covered four labels, the goose race, four matching hooks, the odds drawer and a day of snow. The rewards survived reloading.
* **Saving and memory.** 319 frames with save work, 14 ms in the middle, 75 at the 95th and 95 at worst. 106 took over 60 ms and 0 over 100, and the picture waits for each one. Peak RSS was 56,048 KiB. Across all 38,024 frames the worst interval was 147.697 ms. The longest save was in transition frame 9,350 (94.983 of 100.775 ms).
* **Installed on the third, over 1.31**, with a startup check only. Its saves were copied off first. The saves were the same to the last byte after installing and starting. It started in 1,957 ms, and keeps 1.31 at `.pre-132`.
* **Installed on the original, over 1.31**, after the isolated test. Its saves were copied off first. The saves were the same to the last byte after installing and starting. It started in 1,924 ms, and keeps 1.31 at `.pre-132`.
* **The second wasn't plugged in when this was installed.** It has 1.28, and gets the newest build when it's back.
* **Still to do by hand:** whether flying feels good in small hands, and whether anybody's thumbs get tired.
* A fresh host build also completed `wings` at 271 coins and 2,933 XP. The separate navigation survey passed 98,304 trips with a maximum of 2,814 search nodes and 92 turns.

## 1.33 · The Grumbling Peak

It's bigger every night.

![Four pictures: a dragon and rider flying up to a dark twisting squall with roof tiles going round in it, a storm towering over a mountain with one pale opening, five clouds lit up in a row to count the thunder by, and a carved wooden post on a green hill with a new pale notch beside each name](shots/peak/peak.jpg)

### What's new

* **The 57th story,** with two story cards and two tunes.
* **A real fight in the sky,** against five squalls and the storm behind them, with hail, lightning and rings of thunder. Every part of it can be ridden out instead.
* **The storm post on Hop Hill,** which tells you how it's done, and ends up with your name on it.
* **A village that's worried.** The wind's up in Hearthvale until the storm's gone.
* **Two new pages in the bestiary,** for the five squalls and for Dudgeon. The notice is on the board, the story is in the journal, and the new places are on the maps.
* **A storm you can let out,** for a day at a time.

This was a much sillier story to begin with. The game needed a serious one, so it was written again.

A save has one new word in it. Older saves open as they were.

### What the checks found before anybody else did

* **You could fly straight through the mountain.** Now you slide round it, and round Dudgeon.
* **It could be beaten in seven seconds.** Sitting close to it stopped it attacking, and you could still breathe on it. Now it's one or the other.
* **The flat top of the storm hung low enough to fly into.** It's higher up now.
* **Three names were too long for their pages in the bestiary.** One was in 1.29 and two were in 1.32. All of them were put right before those came out.

### Checks

On a desktop computer. The ARM results are the handheld's own program run under emulation. What a real Tekko did is [below](#physical-133).

* All 250 gameplay checks passed natively, under ASan and UBSan, and on ARMv7 under emulation. The old save layouts and the sound checks passed. All 130 packaged journeys verified their rewards.
* The storm checks cover seven dragons, three difficulty settings and both resolutions. A fresh build repeated the encounter checks and completed the headless and rendered peak route with 371 coins and 3,338 XP after reload.
* The graphics checks covered 131 pictures, six visibility surveys and conversation framing for 124 speakers. The animation checks covered 67 people and 9,900 opponent poses. The flashing checks passed all 42,092 samples. The word checks read 14,438 lines.
* All seven busy views fit their budgets. Windmere reached 40,461 and 40,163 submitted triangles at the 95th percentile on readyornot and dayout. These are sampled budgets. Individual frames can be higher.
* Damaged saves across 11,358 points in 130 journeys included 266,111 spoiled records, all refused. Of 283,950 forged records, 245,129 were refused and 38,821 played safely.
* Random input ran 130 simulated sessions of ten minutes each without a reported failure. The rotating interaction check covered 230,889 interactions at 4,784 moments in **45 of 130** journeys.
* [Flight sequence](shots/peak/motion.jpg) sampled from 300 captured desktop frames at 480 wide. The four groups cover frames 39,245–39,443, 40,885–41,083, 41,404–41,482 and 41,903–42,021. Check the lightning warning, altitude cues and thumb comfort with human players.

### Physical 1.33

Both units ran the same standalone build under the supervisor, at 480 wide with sound enabled and a fresh card profile. After the peak route both verified 371 coins and 3,338 XP on reload. Neither installation changed. These are scripted runs.

The play sample is 31,600 of 43,757 intervals on each unit. Times are in milliseconds.

| Tekko and measurements | Play/s | Median | p95 | p99 | Longest play | Peak KiB |
|---|---:|---:|---:|---:|---:|---:|
| [Original](../benchmarks/tekko/1.33-original-peak-480.csv.gz) | 52.2 | 18.14 | 33.78 | 36.40 | 84.53 | 55,864 |
| [Third](../benchmarks/tekko/1.33-third-peak-480.csv.gz) | 52.2 | 18.14 | 35.18 | 36.40 | 100.65 | 56,196 |

Each run had 347 frames with save work. The timer sums synchronous requests in the frame, including preparing the snapshot and updating the notice board. The final column covers every phase, including menus and transitions.

| Tekko | Save median | p95 | p99 | Max | Over 60 | Over 100 | Longest interval |
|---|---:|---:|---:|---:|---:|---:|---:|
| Original | 13.64 | 74.76 | 76.75 | 99.39 | 106 | 0 | 146.24 |
| Third | 12.03 | 73.14 | 77.47 | 93.58 | 106 | 0 | 146.52 |

* On the original the longest save work took 99.385 ms in a 107.428 ms transition interval (frame 3472). The longest interval was a transition (frame 14068) with 11.399 ms of save work.
* On the third the longest save work took 93.580 ms in a 100.654 ms play interval (frame 5144). The longest interval was a transition (frame 14068) with 12.162 ms of save work.

The local archive `Long-Road-1.33.tar.gz` is 42,729,303 bytes. SHA-256 is `1ebbdd2027cb2eda90ddfad319dcece735831e635945a415924bf3dc5d67153a`. The executable is `eed43644c2441768dc9f9b6bc2ef5401e543232119d495ffafd610fbb1ffb9ce`.
