#!/usr/bin/env bash
# A simulator-only, disposable save directory. Never install on a physical
# phone from this script or use a player's HollowCrown directory.
set -euo pipefail
source "$(dirname "$0")/env.sh"
source "$(dirname "$0")/xcode-env.sh"
cd "$IOS_ROOT"
sim=${SIM_UDID:?Set SIM_UDID to the ID of the desired iPhone simulator}
bundle=com.lukifer23.thehollowcrown
xcrun simctl bootstatus "$sim" -b
args=(-project ios/TheHollowCrown.xcodeproj -scheme TheHollowCrown -configuration Release
      -derivedDataPath "$IOS_ROOT/build/DerivedData" -destination "platform=iOS Simulator,id=$sim"
      -parallel-testing-enabled NO)
xcodebuild "${args[@]}" build-for-testing
app="$IOS_ROOT/build/DerivedData/Build/Products/Release-iphonesimulator/TheHollowCrown.app"
xcrun simctl install "$sim" "$app"
container=$(xcrun simctl get_app_container "$sim" "$bundle" data)
[[ -d "$container" && "$container" == */CoreSimulator/Devices/* ]] || exit 2
dir="$container/Library/Application Support/Dawnforge/UI-Tests"
mkdir -p "$(dirname "$dir")"
"$MAKE_BIN" -j4 -f tools/ios/host.mk CFLAGS=-ffp-contract=off headless build/ios-host/traveler
testdir=$(mktemp -d "$IOS_ROOT/build/ios-journey.XXXXXX")
trap 'rm -rf "$testdir"' EXIT
build/adventure "$testdir" homestead
build/ios-host/traveler "$testdir" "$testdir/scout"
# Move only test-owned data after the new journey has been verified.
if [[ -d "$dir" ]]; then mv "$dir" "$testdir/previous"; fi
mv "$testdir/scout" "$dir"
# Xcode can inject a separately installed Swift snapshot into the test
# runner even when the project uses XcodeDefault. Keep the simulator's ABI.
products="$IOS_ROOT/build/DerivedData/Build/Products"
run="$products/DuoTouch.xctestrun"
python3 - "$products" "$run" <<'PYTHON'
from pathlib import Path
import plistlib, sys
source = max(Path(sys.argv[1]).glob("TheHollowCrown_iphonesimulator*.xctestrun"),
             key=lambda item: item.stat().st_mtime)
plan = plistlib.loads(source.read_bytes())
suite = plan["DuoTouchTests"]
for key in ("TestingEnvironmentVariables", "UITargetAppEnvironmentVariables"):
    env = suite[key]
    paths = env.get("DYLD_LIBRARY_PATH", "").split(":")
    env["DYLD_LIBRARY_PATH"] = ":".join(p for p in paths if "/Developer/Toolchains/swift-" not in p)
Path(sys.argv[2]).write_bytes(plistlib.dumps(plan))
PYTHON
xcodebuild -xctestrun "$run" -destination "platform=iOS Simulator,id=$sim" \
    -parallel-testing-enabled NO test-without-building "$@"
