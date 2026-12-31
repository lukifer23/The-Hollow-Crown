# Validation record

Only record commands actually run. Keep large logs out of this file; they stay
under ignored `build/` directories.

## 2026-12-30 — macOS host bootstrap

Environment: arm64 macOS 27.4, Apple Clang 21.0.0, GNU make 4.4.1 (Homebrew),
Python 3.13.18 + Pillow 12.1.0, GitHub CLI authenticated. Xcode absent.

### Engine build

Command:

```sh
PATH="/opt/homebrew/opt/make/libexec/gnubin:$PATH" ./build.sh headless
```

Result: **passed** after the portability edits in this branch. All canonical
simulation/save/replay C sources and the existing headless test runner compiled;
`build/adventure` linked and ran.

Portability edits required on macOS:

* GNU linker `--wrap=interact,--wrap=askForStory` is unavailable on Darwin.
  `tests/observe.c` now registers a weak `crownPicked` hook on Apple; `interact`
  and `askForStory` call it when present. Linux keeps the existing wrap.
* Four tests used a static helper `wait()` that collides with POSIX `wait()`
  from Darwin headers; renamed to `waitTicks` (`tests/visits.c`,
  `tests/hophill.c`, `tests/postroads.c`, `tests/parlor.c`).
* `tools/survey.sh` used GNU-only `mv -T`; replaced with portable `mv -f`.
* macOS `/usr/bin/make` 3.81 cannot parse grouped `&:` rules; build uses
  Homebrew GNU make 4.4.1.

### Smoke run

```sh
d=$(mktemp -d); build/adventure "$d" groups >/tmp/groups.out; build/adventure "$d" check0; rm -rf "$d"
```

Result: `groups` passed (exit 0, printed the journey roster). On the same
macOS build, `check0` and `check1` both passed (exit 0), each printing
`PASS check N of 157` and zero flag/coin/XP delta as expected for those rules.

## Not yet run

* Full `build/adventure` check/journey roster on macOS.
* Save failure/migration/sanitizer suites.
* Any iOS build, simulator launch, device build, rendering screenshot, audio,
  touch, lifecycle or performance measurement.
