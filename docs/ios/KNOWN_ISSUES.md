# Active iOS issues

## Blockers

* **Xcode not installed** (High, environment). Only Command Line Tools are
  active. `xcodes install 27.3` stops at Apple ID authentication. Blocks iOS
  compilation, simulator runtime, device deployment and all platform tests.
  Owner action: authenticate/install Xcode, launch once, install a simulator
  runtime, select its developer directory.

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
* **GLES is deprecated on Apple platforms** (Medium, architecture). Initial
  rendering compatibility must be verified against the installed SDK; the
  Metal backend is the durable path.

## Not yet investigated

Save durability on APFS/data protection, audio interruptions, touch/menu
coverage, Duo display geometry and physical-device performance.
