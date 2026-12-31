# Active iOS issues

## Blockers

* **Physical iPhone Duo not visible on USB** (High, device). macOS USB
  registry and `devicectl` see no physical iPhone. Needs working data cable,
  unlocked device and Trust confirmation; Developer Mode may be needed.
* **No signing identity configured** (High, device install). 0 valid code
  signing identities; unsigned device compilation succeeds but install needs
  an authorized team and a unique development bundle identifier.
* **Simulator runtime boot failure** (High, simulator). iOS 27.3 runtime
  installed and `iPhone Duo` simulator exists, but `bootstatus` reports
  `Data Migration Failed` and `simctl install` rejects the valid bundle as
  `Missing bundle ID`. Not app launch evidence in either direction yet.
* **No gameplay input on iOS yet** (expected at 0.1). The app renders the
  live title; touch/controller input is the next implementation step.

## Platform findings

* **Case-colliding upstream paths** (Low, git hygiene). `docs/shots/bellKeeper.png`
  and `docs/shots/bellkeeper.png` are both tracked. On default APFS case
  insensitivity a fresh checkout shows a spurious modification. Stage explicit
  paths; this port does not rename upstream files.
* **Linux-only test/build helpers** (resolved for headless macOS): GNU `mv -T`
  in `tools/survey.sh`, GNU linker `--wrap`, static `wait` helpers, and old
  system make grouped-target syntax. Remaining upstream scripts such as
  `tools/journeys.sh`, `tools/trace.sh`, `tools/package.sh` still use GNU
  `sha256sum`/`mv -T`; address only as needed for iOS validation.
* **Metal backend is first light, not yet parity-proven** (Medium). It keeps
  the GLES-subset contract and already draws real title/world frames, but needs
  systematic visual comparisons, resource-lifetime and performance work. The
  engine no longer uses OpenGL ES on Apple targets.

## Not yet investigated

Save durability on APFS/data protection, audio interruptions, touch/menu
coverage, Duo display geometry and physical-device performance.
