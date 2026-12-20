# GA36-MB standalone preview

The Linux development unit identified as goodluckOS GA36MB over USB. The serial shell reported GA36-MB A23, armv7l, a 506092 KiB memory total, 455288 KiB available, 45.9 GiB free on the VFAT player partition and goodluckOS 0.0.1. appctl supported launch-application and reported a populated launcher. Do not select an install method from the OS number. No persistent launcher registration.

## Build

Use Zig 0.14.1, readelf, GNU Make, SDL 2.32.10 headers, and the private matching ARM SDL2 library. In an ignored .env.local set ZIG to the binary, SDL_HEADERS to the folder containing SDL.h and TEKKO_SDK to the folder containing libSDL2.so or libSDL2-2.0.so. This host discovered Zig in Barellwing/artifacts/tekko-tools/python/ziglang and SDL under LumenWild/src/build/{SDL2-2.32.10/include,sdlarm}. These are optional build-time defaults. No SDK files are shipped. Run from project root.

```sh
./build.sh tekko
./build.sh package
./build.sh emulate
```

The package is build/First-Light.tar.gz. Emulation additionally needs qemu-arm-static and ARM_ROOT pointing to a compatible glibc sysroot. It runs the headless simulation and the mixer checks. It cannot verify GLES, the speakers, controller feel or refresh timing.

The first ARM launch failed with an unresolved __aeabi_ul2d. The host-built SDL exposed compiler helpers absent on the handheld. tools/abi.sh derives a link-only interface from the SDK and hides every non-SDL export, forcing compiler support into the executable. This file never goes in the package. Check build/arm-inspection.txt for hard float ARM, /lib/ld-linux-armhf.so.3, libSDL2-2.0.so.0, libm.so.6, libc.so.6 and highest required GLIBC (2.34 here). GLES2 symbols come from SDL_GL_GetProcAddress.

## Standalone installation

1. Identify the specific unit and USB interfaces with lsusb, udevadm and fuser. Avoid any active serial console or MTP transfer. Use a single authorized connection. Do not change roles or system settings.
2. In the device shell check the board, df -h /home/player /tmp, /proc/meminfo and appctl status. Require the launcher populated with no application. Check /home/player/.local is writable by player. Do not proceed over any existing preview directory. Keep all saves separate.
3. Transfer the archive to a fresh temporary location, compare SHA-256, check tar -tzf paths, then extract under /home/player. The clock on this unit produced future timestamp warnings. Use checksums for identity. No changes to device time are needed.
4. Run the commands below separately. Wait for the launcher to return before play. Verification creates an isolated random directory on the player partition, removes successful test saves and leaves logs and CSV in /tmp. Check the logged end state and CSV length. A supervisor launch acknowledgement alone does not indicate success.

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
sh /home/player/hollow-crown-preview/launch.sh visor
sh /home/player/hollow-crown-preview/launch.sh play
```

The kestrel run earns the Leafwing, returns to Talla for Sunsteel and the 15-coin upgrade, dives in first person at the bridge and lands an enhanced cut on the hound. It continues with 27 coins and 120 XP. For physical testing, tap Y then X near the apex, hold Y and add X, then check L1 and B after contact. Check the gold and blue inlay in both camera modes.

The glide run adds three wind lilies, a save and continue over Wick, the reply from Fox and both mantle colors. Expect 105 XP, 34 coins and the greenwood pattern at the end. Check holding Y while steering, dropping with B, the first-person handles, and the small postcard lettering on the panel.

The forest run crosses two arches, lights the four Blackroot houses, turns the drowned city and checks the street lamps, stars, 80 XP and 34 coins on reload. For a physical control check, try the optional lane indicator with the left stick and again with the D-pad. Test the jump after the blue cue and resume a paused ride.

The weave run learns Starweave on the High Watch, checks the practice page and beats the paired kites in both views with a save and continue. The quilt run records nine speakers, earns Patchwork, changes a remembered story and checks tea, coat and choices after reload. The trail run shoots from three marks with L1 and R2, switches views, reloads twice and checks that all birds and the Kingfisher finish survive. The kite run skates Mirror Lake, checks all three letter replies, lights the hearth, collects twelve feathers and returns to the sanctuary with 169 XP. The visor run switches to first person on the High Watch using the settings page, then follows the same commands and checks as inscribe. The optional roads verification walks both outdoor crossings and checks the discoveries and inventory on return. The river run checks the two valves, the north ferry and the empty crown after reload. The snow run checks Mirror Lake after reloading, the wind dragon and the storm gong. The spar run checks the rooftop lessons, interrupted rematch, counter, best time, rank-two Sunwheel, slow replay, guard footwork, reward and return to the village. The inscribe run earns all six Sunmarks, changes the pair, uses them in training and in the field and checks health, supplies and marks after reload. The parade run checks three ribbon challenges and the mirror shield after reload. The foundry run buys materials, forges a Bell maul, switches views, defeats the hound and checks the balance, crafting skill and equipped maul on reload. All verification routes use isolated card storage. Use Start, Save and return to title, then Exit game. Live saves belong in /home/player/.local/hollow-crown-preview. To roll back, wait for the launcher, move only the preview application directory aside and restore a prior verified preview if needed. Retain the data directory. Keep saved profiles separate from older binaries after a format upgrade. There is no boot hook or launcher edit to undo. Any shared menu entry is separate future work.
