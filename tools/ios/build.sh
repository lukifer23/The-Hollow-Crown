#!/usr/bin/env bash
# Build the iOS app. Targets: simulator (default), device (unsigned compile),
# device-signed (uses the configured team/bundle id and Xcode signing account).
set -euo pipefail
source "$(dirname "$0")/env.sh"
source "$(dirname "$0")/xcode-env.sh"
cd "$IOS_ROOT"
target=${1:-simulator}
configuration=${CONFIGURATION:-Debug}
derived="$IOS_ROOT/build/DerivedData"
if [[ ! -d ios/TheHollowCrown.xcodeproj ]]; then
    ./tools/ios/bootstrap.sh
fi
case "$target" in
simulator)
    dest=${DESTINATION:-'generic/platform=iOS Simulator'}
    xcodebuild -project ios/TheHollowCrown.xcodeproj -scheme TheHollowCrown \
        -configuration "$configuration" -destination "$dest" \
        -derivedDataPath "$derived" CODE_SIGNING_ALLOWED=NO build
    ;;
device)
    xcodebuild -project ios/TheHollowCrown.xcodeproj -scheme TheHollowCrown \
        -configuration "$configuration" -sdk iphoneos -destination 'generic/platform=iOS' \
        -derivedDataPath "$derived" CODE_SIGNING_ALLOWED=NO build
    ;;
device-signed)
    team=${DEVELOPMENT_TEAM:-}
    bundle=${IOS_BUNDLE_ID:-}
    device=${DEVICE_UDID:-}
    dest='generic/platform=iOS'
    if [[ -n "$device" ]]; then dest="platform=iOS,id=$device"; fi
    args=(-project ios/TheHollowCrown.xcodeproj -scheme TheHollowCrown
          -configuration "$configuration" -sdk iphoneos
          -destination "$dest" -derivedDataPath "$derived"
          -allowProvisioningUpdates -allowProvisioningDeviceRegistration)
    if [[ -n "$team" ]]; then args+=(DEVELOPMENT_TEAM="$team"); fi
    if [[ -n "$bundle" ]]; then args+=(PRODUCT_BUNDLE_IDENTIFIER="$bundle"); fi
    xcodebuild "${args[@]}" build
    ;;
*)
    echo "Usage: $0 [simulator|device|device-signed]" >&2
    exit 2
    ;;
esac
