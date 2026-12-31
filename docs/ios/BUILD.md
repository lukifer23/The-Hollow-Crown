# iOS build and setup

## Machine requirements (observed)

* macOS on Apple Silicon (development machine: arm64, macOS 27.4).
* **Full Xcode** with iOS SDK and a simulator runtime. Command Line Tools alone
  cannot build iOS targets or run `simctl`/`devicectl`.
* Homebrew `make` (GNU make 4.4; macOS `/usr/bin/make` is GNU 3.81 and cannot
  parse grouped `&:` rules), `xcodegen`, `cmake`, `ninja`.
* Python 3.13 for generator virtualenv; Pillow pinned in
  `tools/ios/requirements.txt`.
* Liberation Sans Bold / Liberation Serif Bold 2.1.5, fetched to
  `ios/ThirdParty/fonts/` by `tools/ios/fetch-fonts.sh`. They are build tools,
  licensed SIL OFL 1.1 (`packaging/FONT-LICENSE`).

## Xcode (owner action required)

Xcode 27.3 is the current release for this macOS. Installation needs the
owner's Apple Account credentials; `xcodes install 27.3 --no-superuser` prompts
for Apple ID. After installation:

1. Launch Xcode once, allow additional components, install an iOS Simulator
   runtime.
2. Select it for command-line tools (may require owner password):
   `sudo xcode-select -s /Applications/Xcode.app/Contents/Developer`.
3. Accept the license if prompted.

## Host engine (works without Xcode)

```sh
PATH="/opt/homebrew/opt/make/libexec/gnubin:$PATH" ./build.sh headless
d=$(mktemp -d); build/adventure "$d" groups; rm -rf "$d"
```

The upstream build defaults still target Tekko/Linux. `build.sh` selects
`gmake` only when invoked through the iOS tools; it is not renamed globally.

## iOS build (once Xcode is available)

Planned entry points (added with the project in the next milestone commit):

```sh
tools/ios/bootstrap.sh              # venv, fonts, generated headers/resources, XcodeGen
tools/ios/build.sh simulator        # Debug simulator build
tools/ios/build.sh device           # unsigned device compile; install needs signing
tools/ios/test.sh                   # host + simulator tests
tools/ios/run.sh                    # boot simulator and launch
tools/ios/capture.sh                # screenshots into build/ios-captures (ignored)
```

## Git rules

* Never commit generated resources, `build/`, `.venv-ios/`, fetched SDK/font
  files, DerivedData, `xcuserdata`, signing credentials, device IDs or saves.
* The repository tracks two paths differing only by letter case
  (`docs/shots/bellKeeper.png` and `bellkeeper.png`). On default case-insensitive
  macOS filesystems one worktree file appears modified for the other. Stage
  explicit paths; never run `git add -A` on this repo with that dirt present.
