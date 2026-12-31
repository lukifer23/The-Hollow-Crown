# Build and run on Apple platforms

Use the `ios/duo` checkout. The checked-in Xcode project is generated from
`ios/project.yml`. The minimum deployment target is iOS 17. Development here
uses Apple Silicon, Xcode 27.3 and the iOS 27.3 simulator runtime.

## Setup

Use full Xcode with the iOS platform, a simulator runtime and the Metal
compiler. Install GNU make 4, XcodeGen and Python 3.13. The bootstrap script
sets up Pillow and fetches the two Liberation Bold fonts used by the original
generators. Their license lives in `packaging/FONT-LICENSE`. If the Metal
component is missing, run `xcodebuild -downloadComponent MetalToolchain`.

```sh
git branch --show-current
tools/ios/bootstrap.sh
tools/ios/check.sh
```

The asset build runs generators with the macOS SDK. It serializes concurrent
Xcode launches using a file lock and stages the manifest and resource bytes
in the ignored `ios/Generated/DawnforgeData` folder. Regenerate after changes
to target membership, build flags or frameworks with
`xcodegen generate --spec ios/project.yml --project ios`.

## Simulator

Choose an available simulator by identifier. Use a dedicated device for UI
tests since Xcode terminates any running copy of this bundle on that simulator.
These commands require no signing account.

```sh
xcrun simctl list devices available
export SIM_UDID="the chosen simulator identifier"
export DESTINATION="platform=iOS Simulator,id=$SIM_UDID"
export CONFIGURATION=Release
tools/ios/build.sh simulator
tools/ios/ui-test.sh
tools/ios/run.sh
```

`tools/ios/test.sh` runs the offline checks and either UI tests when
`SIM_UDID` is set or a Release simulator build otherwise. The UI suite uses
`Dawnforge/UI-Tests` inside the simulator and resets only that directory.
The normal app reads `Dawnforge/HollowCrown` under Application Support.
`--df-scout` selects a matching existing slot. It never writes a save.
`SIMCTL_CHILD_DF_AUDIO_SILENT=1` silences simulator output while the mixer
and output queue keep running. Use [PERFORMANCE.md](PERFORMANCE.md) for capture.

## Device build

```sh
CONFIGURATION=Release tools/ios/build.sh device
```

This compiles for the generic iOS device SDK with signing off. An actual install
requires a developer team and an authorized device. Use the existing bundle ID
to keep a traveler's progress accessible. The separate `device-signed` target
accepts `DEVELOPMENT_TEAM`, `IOS_BUNDLE_ID` and `DEVICE_UDID` from the shell.

## Repository hygiene

Never commit saves, generated resources, device IDs, provisioning profiles,
DerivedData, signing credentials, fetched fonts or local settings. Two tracked
paths differ only by case (`docs/shots/bellKeeper.png` and `bellkeeper.png`).
On a case-insensitive disk stage explicit paths and leave that existing change
alone. Publish with `git push origin HEAD:refs/heads/ios/duo`.
