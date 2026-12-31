#!/usr/bin/env bash
# Launch the built app on a booted simulator (default device selector: first
# available iPhone). Physical-device installation is handled separately.
set -euo pipefail
source "$(dirname "$0")/env.sh"
source "$(dirname "$0")/xcode-env.sh"
cd "$IOS_ROOT"
app="$IOS_ROOT/build/DerivedData/Build/Products/${CONFIGURATION:-Debug}-iphonesimulator/TheHollowCrown.app"
if [[ ! -d "$app" ]]; then
    echo "Build the simulator app first: tools/ios/build.sh simulator" >&2
    exit 2
fi
udid=${SIM_UDID:-}
if [[ -z "$udid" ]]; then
    udid=$(xcrun simctl list devices available | awk -F '[()]' '/iPhone/ {print $2; exit}')
fi
if [[ -z "$udid" ]]; then
    echo "No available simulator device. Install a runtime and create one." >&2
    exit 2
fi
xcrun simctl bootstatus "$udid" -b
open -a Simulator
xcrun simctl install "$udid" "$app"
xcrun simctl launch --console-pty "$udid" com.lukifer23.thehollowcrown "$@"
