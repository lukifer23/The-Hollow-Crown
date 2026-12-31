# iOS handoff

Updated: 2026-12-30. Branch: `ios/duo`.

## Baseline

* Upstream source baseline: `main` at `3e16d37b9076448619cea39233b79e50cd97c53b` (game **1.106**, *A Life Well Lived*).
* The remote in-progress `work/1.107` branch (`ac5e005`) is recorded but not merged.
* iOS port version: **0.1.0** (pre-release, foundations).

## What works now

* `ios/duo` exists locally and on `origin`.
* The canonical C simulation and save code compile and run on macOS arm64.
* `build/adventure` (the existing headless journey/test runner) links and runs
  on macOS after small portability changes: Darwin linker lacks GNU `--wrap`
  (replaced with a weak observation hook) and `tools/survey.sh` no longer uses
  GNU `mv -T`. Four test helpers named `wait` were renamed to avoid colliding
  with POSIX `wait()`.
* Asset build dependencies identified: GNU make 4.4 (`gmake`), Python venv with
  Pillow, Liberation 2.1.5 fonts (fetched, not committed).

## What does not work yet

* **Xcode is not installed.** Only Command Line Tools are present, so there is
  no iOS SDK, simulator runtime, `simctl`, `devicectl`, iOS compile or device
  install. Xcode 27.3 installation via `xcodes` needs the owner's Apple ID
  authentication. This blocks iOS 0.1 exit.
* No Xcode project, iOS platform source, resources bundle or renderer backend
  has been added yet.
* No iOS save, audio, touch, menu or lifecycle tests have run.

## Next task

1. Owner completes Xcode install/authentication and first-launch setup.
2. Add the asset generator driver, XcodeGen project and native platform shell.
3. Build simulator target, launch real initialization, then move to renderer
   first light.

## Build commands proven on this branch

```sh
PATH="/opt/homebrew/opt/make/libexec/gnubin:$PATH" ./build.sh headless
d=$(mktemp -d); build/adventure "$d" groups; rm -rf "$d"
```

Keep personal saves, signing data and device identifiers out of git.
