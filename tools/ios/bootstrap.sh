#!/usr/bin/env bash
# Prepare a clean checkout for building the iOS app: GNU make/venv, fetched
# fonts, generated headers and resources, then the checked-in Xcode project.
set -euo pipefail
source "$(dirname "$0")/env.sh"
source "$(dirname "$0")/xcode-env.sh"
cd "$IOS_ROOT"
./tools/ios/gen-assets.sh
# Fail early with a useful message if the generator is missing.
if ! command -v xcodegen >/dev/null 2>&1; then
    echo "xcodegen is required (brew install xcodegen)." >&2
    exit 2
fi
xcodegen generate --spec ios/project.yml --project ios
echo "Project ready: ios/TheHollowCrown.xcodeproj"
