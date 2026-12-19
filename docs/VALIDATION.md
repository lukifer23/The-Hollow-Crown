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
* F12 captures the current framebuffer. tools/record.sh runs the scripted adventure as silent video at simulation speed. Review found a bridge culled with the village and foliage blocking the camera. Landmarks now have a separate draw range and obstructing tree spans are skipped. More contact and clipping review is needed.
