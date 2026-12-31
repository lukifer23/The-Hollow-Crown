#!/usr/bin/env bash
# Build the iOS app. Targets: simulator (default), device (unsigned compile),
# device-signed (uses the configured team/bundle id).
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
    extra=()
    [[ -n "${DEVELOPMENT_TEAM:-}" ]] && extra+=(DEVELOPMENT_TEAM="$DEVELOPMENT_TEAM")
    [[ -n "${ IOS_BUNDLE_ID:-}" ]] && extra+=(PRODUCT_BUNDLE_IDENTIFIER="$IOS_BUNDLE_ID")
    xcodebuild -project ios/TheHollowCrown.xcodeproj -scheme TheHollowCrown \
        -configuration "$configuration" -sdk iphoneos -destination 'generic/platform=iOS' \
        -derivedDataPath "$derived" -allowProvisioningUpdates build "${extra[@]}"
    ;;
*)
    echo "Usage: $0 [simulator|device|device-signed]" >&2
    exit 2
    ;;
esac
