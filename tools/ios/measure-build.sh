#!/usr/bin/env bash
# Build the optional on-screen campaign measurement in separate DerivedData.
# The regular simulator and device builds contain no recording or player.
set -euo pipefail
source "$(dirname "$0")/env.sh"
source "$(dirname "$0")/xcode-env.sh"
cd "$IOS_ROOT"
target=${1:-simulator}
args=()
case "$target" in
    simulator)
        dest='generic/platform=iOS Simulator'
        args+=(CODE_SIGNING_ALLOWED=NO PRODUCT_BUNDLE_IDENTIFIER=com.lukifer23.thehollowcrown.journey)
        ;;
    device)
        dest='generic/platform=iOS'
        args+=(CODE_SIGNING_ALLOWED=NO)
        ;;
    device-signed)
        dest='generic/platform=iOS'
        args+=("DEVELOPMENT_TEAM=${DEVELOPMENT_TEAM:?Set your development team}"
               "PRODUCT_BUNDLE_IDENTIFIER=${IOS_BUNDLE_ID:?Set the development bundle identifier}")
        ;;
    *)
        echo "Usage: $0 [simulator|device|device-signed]" >&2
        exit 2
esac
if [[ ! -d ios/TheHollowCrown.xcodeproj ]]; then ./tools/ios/bootstrap.sh; fi
"$MAKE_BIN" -j4 -f tools/ios/host.mk CFLAGS=-ffp-contract=off headless build/ios-host/journey
scratch=$(mktemp -d "$IOS_ROOT/build/ios-profile.XXXXXX")
trap 'rm -rf "$scratch"' EXIT
route=${MEASURE_ROUTE:-vault}
if [[ $route != stride ]]; then mkdir "$scratch/pilot"; fi
case "$route" in
    vault)
        build/adventure "$scratch/pilot" start route
        build/adventure "$scratch/pilot" finish route
        ;;
    companions|hands)
        build/adventure "$scratch/pilot" homestead route
        ;;
    stride)
        "$MAKE_BIN" -j4 -f tools/ios/host.mk CFLAGS=-ffp-contract=off build/ios-host/stride
        build/ios-host/stride "$scratch/pilot"
        ;;
    lowcrypt|wardens|dotsbook|hammer|sail|watch|underdeep)
        build/adventure "$scratch/pilot" "$route" route
        ;;
    *) echo "Use MEASURE_ROUTE=vault, companions, hands, lowcrypt, wardens, dotsbook, hammer, sail, watch, underdeep or stride" >&2; exit 2 ;;
esac
DF_JOURNEY_OFFERS="$scratch/DFMeasuredOffers.csv" \
    build/ios-host/journey "$scratch/pilot/route" "$scratch/check" "$route" >"$scratch/DFMeasuredJourney.h"
mv "$scratch/DFMeasuredJourney.h" "$scratch/DFMeasuredOffers.csv" "$IOS_ROOT/build/"
# Do not enlarge other command tables or their mapped footprint when
# comparing repeated journeys like the late return to the Choir.
flags='$(inherited) -DDF_MEASURE_JOURNEY=1'
if [[ $route == dotsbook ]]; then flags+=' -DDF_MEASURE_BOOK=1'; fi
if [[ $route == underdeep ]]; then flags+=' -DDF_MEASURE_DEEP=1'; fi
if [[ $route == watch ]]; then flags+=' -DDF_MEASURE_WATCH=1'; fi
if [[ $route == sail ]]; then flags+=' -DDF_MEASURE_SAIL=1'; fi
if [[ $route == hammer ]]; then flags+=' -DDF_MEASURE_YARD=1'; fi
xcodebuild -project ios/TheHollowCrown.xcodeproj -scheme TheHollowCrown \
    -configuration Release -destination "$dest" -derivedDataPath "$IOS_ROOT/build/JourneyData" \
    "OTHER_CFLAGS=$flags" \
    "OTHER_CPLUSPLUSFLAGS=$flags" "${args[@]}" build
