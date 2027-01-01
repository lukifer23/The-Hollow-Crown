#!/usr/bin/env bash
# Run the instrumented Release build on a named simulator. Keep its bundle
# separate from normal play and from XCTest, including the installed data.
set -euo pipefail
source "$(dirname "$0")/env.sh"
source "$(dirname "$0")/xcode-env.sh"
cd "$IOS_ROOT"
sim=${1:?Supply one simulator UDID}
bundle=com.lukifer23.thehollowcrown.journey
app="$IOS_ROOT/build/JourneyData/Build/Products/Release-iphonesimulator/TheHollowCrown.app"
if [[ $(plutil -extract CFBundleIdentifier raw "$app/Info.plist") != "$bundle" ]]; then
    echo 'Run tools/ios/measure-build.sh simulator first.' >&2
    exit 2
fi
xcrun simctl bootstatus "$sim" -b
xcrun simctl install "$sim" "$app"
container=$(xcrun simctl get_app_container "$sim" "$bundle" data)
[[ "$container" == */CoreSimulator/Devices/* ]] || exit 2
key=$(uuidgen)
capture="$container/tmp/$key"
result="$IOS_ROOT/build/profiles/$key"
mkdir -p "$result"
echo "Journey in $result"
# Keep encoder status for a failing command. Opt in so the extra Metal
# validation work stays out of ordinary timing samples.
launch=(launch)
if [[ ${DF_METAL_DIAGNOSTICS:-0} == 1 ]]; then
    export SIMCTL_CHILD_DF_METAL_DIAGNOSTICS=1
    launch+=("--stderr=$result/simulator.stderr")
fi
SIMCTL_CHILD_DF_MEASURE_TOKEN="$key" SIMCTL_CHILD_DF_PROFILE=1 SIMCTL_CHILD_DF_AUDIO_SILENT=1 \
    SIMCTL_CHILD_DF_METAL_LINK="${DF_METAL_LINK:-0}" \
    xcrun simctl "${launch[@]}" "$sim" "$bundle" --df-measure-journey
# Allow the 59,386-tick Low Crypt journey to reach the Choir at real time
# with headroom for slower simulator hosts. Stop as soon as a result exists.
for ((i=0; i<1500; ++i)); do
    [[ ! -f "$capture/status" ]] || break
    sleep 1
done
if [[ ! -f "$capture/status" ]]; then
    echo "Journey timed out in $capture" >&2
    exit 1
fi
cp "$capture/status" "$capture/frames.csv" "$capture/device.csv" "$result"
cat "$result/status"
xcrun simctl terminate "$sim" "$bundle"
python3 tools/ios/journey_report.py "$result"
python3 tools/ios/profile.py "$result/frames.csv"
