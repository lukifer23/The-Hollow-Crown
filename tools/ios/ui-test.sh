#!/usr/bin/env bash
# A simulator-only, disposable save directory. Never install on a physical
# phone from this script or use a player's HollowCrown directory.
set -euo pipefail
source "$(dirname "$0")/env.sh"
source "$(dirname "$0")/xcode-env.sh"
cd "$IOS_ROOT"
sim=${SIM_UDID:?Set SIM_UDID to the ID of the desired iPhone simulator}
bundle=com.lukifer23.thehollowcrown
session=${DF_SESSION_SECONDS:-0}
[[ $session =~ ^(0|[1-9][0-9]{0,2})$ && $session -le 540 ]] || {
    echo 'DF_SESSION_SECONDS must be a whole number from 0 through 540' >&2
    exit 2
}
if [[ $session != 0 ]]; then
    set -- -only-testing:DuoTouchTests/DuoTouchTests/testFreshJourneyAndMap "$@"
fi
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
"$MAKE_BIN" -j4 -f tools/ios/host.mk CFLAGS=-ffp-contract=off headless build/ios-host/traveler build/ios-host/visit build/ios-host/loadout
testdir=$(mktemp -d "$IOS_ROOT/build/ios-journey.XXXXXX")
trap 'rm -rf "$testdir"' EXIT
build/adventure "$testdir" homestead
build/ios-host/traveler "$testdir" "$testdir/scout"
# Give each method independent copies. Changing location can autosave the
# same Scout slot that the next method expects to find inside the cottage.
mkdir "$testdir/cases"
while read -r method; do
    case "$method" in
        testHopHill|testRightWing) visit=hop; routes=(wings) ;;
        testRime|testSkyCourier) visit=rime; routes=(kite) ;;
        testSailback)       visit=perch; routes=(sail) ;;
        testRowan|testRightRein) visit=rowan; routes=(ride) ;;
        testNightPost)      visit=nightpost; routes=(nightpost) ;;
        testBellMaul)       visit=forge; routes=(treasures) ;;
        testCallForTick)    visit=tick; routes=(oldfriend) ;;
        testWindmillLunch)  visit=cargo; routes=(goodhands) ;;
        testWashingLine)    visit=mistake; routes=(goodhands) ;;
        testAnotherSlip)    visit=captain; routes=(captainsround) ;;
        testOwlholdFloor)   visit=tread; routes=(hammer) ;;
        testTallasBench)    visit=fitting; routes=(hammer) ;;
        testTurnTheCrown)   visit=crown; routes=(odyssey) ;;
        testGrowing|testRightGarden) visit=roots; routes=(odyssey) ;;
        testApplePip)       visit=pip; routes=(odyssey) ;;
        testLightInIce)     visit=valve; routes=(millrace) ;;
        testBorrowedPots)   visit=crabs; routes=(kettle) ;;
        testComingBack)     visit=lamp; routes=(onelamp) ;;
        testAllWeapons)     visit=loadout; routes=() ;;
        testTouchVillage)   visit=keeper; routes=(start) ;;
        testRiverChest)     visit=coffer; routes=(hunt) ;;
        testCorrieDoor)     visit=corrie; routes=(dotsbook) ;;
        testLostLunch)      visit=lunch; routes=(dotsbook) ;;
        testFieldReturn)    visit=fieldout; routes=(dotsbook) ;;
        testPoolReturn)     visit=poolout; routes=(dotsbook) ;;
        testCorrieReturn)   visit=snowout; routes=(dotsbook) ;;
        testHarpReturn)     visit=harpout; routes=(dotsbook) ;;
        testPumpBucket)     visit=bucket; routes=(dotsbook) ;;
        testWishes)         visit=wishes; routes=(dotsbook) ;;
        testFrozenPicnic)   visit=basket; routes=(dotsbook) ;;
        testHarpSeat)       visit=stool; routes=(dotsbook) ;;
        testShutters)       visit=shutters; routes=(footlights) ;;
        testStageRules)     visit=stage; routes=(footlights) ;;
        testLastSeat)       visit=seat; routes=(footlights) ;;
        testStew|testHumbug|testCrumb|testShadow|testUpstairs|testButton|testCuckoo)
            visit=${method#test}; routes=(opendoors) ;;
        testBaskets)        visit=nursery; routes=(opendoors) ;;
        testFeather)        visit=feather; routes=(opendoors) ;;
        testSugarDoor)      visit=sugardoor; routes=(opendoors) ;;
        testClockDoor)      visit=clockdoor; routes=(opendoors) ;;
        testClockExit)      visit=clockexit; routes=(opendoors) ;;
        testPerrinsHorn)    visit=pedal; routes=(newcomers) ;;
        testBellBoardByTouch) visit=board; routes=(bounties) ;;
        testCradleHall)     visit=vault; routes=(start finish) ;;
        testQuietPans)      visit=pans; routes=(underdeep) ;;
        testCrystals)       visit=crystals; routes=(underdeep) ;;
        testLowSong)        visit=hum; routes=(underdeep) ;;
        testMirrorLake)     visit=lake; routes=(playtime) ;;
        testTucksMirrors)   visit=mirrors; routes=(millrace) ;;
        testRiverCompass)   visit=river; routes=(homestead) ;;
        testCopperPot)      visit=pot; routes=(potluck) ;;
        testGlassDrum)      visit=glass; routes=(knock) ;;
        *) cp -R "$testdir/scout" "$testdir/cases/$method"; continue ;;
    esac
    if [[ "$*" == *"-only-testing:DuoTouchTests/DuoTouchTests/test"* &&
          "$*" != *"-only-testing:DuoTouchTests/DuoTouchTests/$method"* ]]; then
        continue
    fi
    if [[ $visit == loadout ]]; then
        journey="$testdir/journey-$method"
        build/ios-host/loadout "$journey"
        visit=lamp
    else
        # Record each ordered itinerary once per invocation. Only the
        # read-only commands are shared. Each visitor starts from an
        # empty directory and gets its own verified pair of save banks.
        journey="$testdir/route-${routes[*]}"
        if [[ ! -d "$journey" ]]; then
            mkdir "$journey"
            for route in "${routes[@]}"; do
                build/adventure "$journey" "$route" route
            done
            test -s "$journey/route"
        fi
    fi
    build/ios-host/visit "$visit" "$journey/route" "$testdir/check-$method" "$testdir/cases/$method"
done < <(sed -nE 's/^- \(void\)(test[a-zA-Z0-9]+) *\{.*/\1/p' ios/UITests/DuoTouchTests.m)
test -d "$testdir/cases/testWeaponsOutsideCottage"
# Move only test-owned data after the new journey has been verified.
if [[ -d "$dir" ]]; then mv "$dir" "$testdir/previous"; fi
mv "$testdir/cases" "$dir"
# Xcode can inject a separately installed Swift snapshot into the test
# runner even when the project uses XcodeDefault. Keep the simulator's ABI.
products="$IOS_ROOT/build/DerivedData/Build/Products"
run="$products/DuoTouch.xctestrun"
python3 - "$products" "$run" "$session" <<'PYTHON'
from pathlib import Path
import os, plistlib, sys
source = max(Path(sys.argv[1]).glob("TheHollowCrown_iphonesimulator*.xctestrun"),
             key=lambda item: item.stat().st_mtime)
plan = plistlib.loads(source.read_bytes())
suite = plan["DuoTouchTests"]
suite.setdefault("EnvironmentVariables", {})["DF_SESSION_SECONDS"] = sys.argv[3]
link = os.environ.get("DF_METAL_LINK", "0")
if link not in ("0", "1", "2"):
    raise SystemExit("DF_METAL_LINK must be 0, 1 or 2")
suite["EnvironmentVariables"]["DF_METAL_LINK"] = link
for key in ("TestingEnvironmentVariables", "UITargetAppEnvironmentVariables"):
    env = suite[key]
    paths = env.get("DYLD_LIBRARY_PATH", "").split(":")
    env["DYLD_LIBRARY_PATH"] = ":".join(p for p in paths if "/Developer/Toolchains/swift-" not in p)
Path(sys.argv[2]).write_bytes(plistlib.dumps(plan))
PYTHON
xcodebuild -xctestrun "$run" -destination "platform=iOS Simulator,id=$sim" \
    -parallel-testing-enabled NO test-without-building "$@"
# A cold relaunch starts a new trace. Keep the preceding foreground and
# background intervals alongside it for audio continuity checks.
container=$(xcrun simctl get_app_container "$sim" "$bundle" data)
traces=$(mktemp -d "$IOS_ROOT/build/ios-frames.XXXXXX")
find "$container/Library/Application Support/Dawnforge/UI-Tests" -maxdepth 2 -type f -name 'trace-*.csv' -exec cp '{}' "$traces/" \;
echo "Frame traces in $traces"
python3 tools/ios/feedback_report.py "$traces"
if [[ $# == 0 || "$*" == *"-only-testing:DuoTouchTests/DuoTouchTests/testCallForTick"* ]]; then
    python3 tools/ios/tick_report.py "$traces"
fi
if [[ $# == 0 || "$*" == *"-only-testing:DuoTouchTests/DuoTouchTests/testCradleHall"* ]]; then
    python3 tools/ios/vault_report.py "$traces"
fi
if [[ $# == 0 || "$*" == *"-only-testing:DuoTouchTests/DuoTouchTests/testClockDoor"* ]]; then
    python3 tools/ios/layout_report.py "$traces" --doors
fi
if [[ $# == 0 || "$*" == *"-only-testing:DuoTouchTests/DuoTouchTests/testThumbLayout"* ]]; then
    python3 tools/ios/layout_report.py "$traces"
fi
if [[ $# == 0 || "$*" == *"-only-testing:DuoTouchTests/DuoTouchTests/testOneThumbCamera"* ]]; then
    python3 tools/ios/camera_report.py "$traces"
fi
for flight in HopHill RightWing Rime SkyCourier; do
    if [[ $# == 0 || "$*" == *"-only-testing:DuoTouchTests/DuoTouchTests/test$flight"* ]]; then
        python3 tools/ios/mount_report.py "$traces" "$flight"
    fi
done
if [[ $# == 0 || "$*" == *"-only-testing:DuoTouchTests/DuoTouchTests/testSailback"* ]]; then
    python3 tools/ios/mount_report.py "$traces"
fi
if [[ $# == 0 || "$*" == *"-only-testing:DuoTouchTests/DuoTouchTests/testRowan"* ]]; then
    python3 tools/ios/mount_report.py "$traces" --rowan
fi
if [[ $# == 0 || "$*" == *"-only-testing:DuoTouchTests/DuoTouchTests/testRightRein"* ]]; then
    python3 tools/ios/mount_report.py "$traces" --right-rein
fi
if [[ $# == 0 || "$*" == *"-only-testing:DuoTouchTests/DuoTouchTests/testWeaponsOutsideCottage"* ]]; then
    python3 tools/ios/combat_report.py "$traces"
fi
if [[ $# == 0 || "$*" == *"-only-testing:DuoTouchTests/DuoTouchTests/testGuardSkills"* ]]; then
    python3 tools/ios/combat_report.py "$traces" --skill
fi
if [[ $# == 0 || "$*" == *"-only-testing:DuoTouchTests/DuoTouchTests/testSwitchedSides"* ]]; then
    python3 tools/ios/combat_report.py "$traces" --right-stick
fi
if [[ $# == 0 || "$*" == *"-only-testing:DuoTouchTests/DuoTouchTests/testAudioTransitions"* ]]; then
    python3 tools/ios/audio_report.py "$traces" --min-resumes 6
elif [[ "$*" == *"-only-testing:DuoTouchTests/DuoTouchTests/testTravelSaveAndRecover"* ]]; then
    python3 tools/ios/audio_report.py "$traces" --require-resume
else
    python3 tools/ios/audio_report.py "$traces"
fi
if [[ $session != 0 ]]; then
    target=$(mktemp "$IOS_ROOT/build/ios-session.XXXXXX")
    cp "$traces"/trace-*.csv "$target.csv"
    rm "$target"
    python3 tools/ios/profile.py "$target.csv" --require-play "$session"
fi
