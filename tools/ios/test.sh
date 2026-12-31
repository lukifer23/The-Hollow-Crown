#!/usr/bin/env bash
# Offline content + Metal validation. Supply a simulator to also drive UIKit.
set -euo pipefail
source "$(dirname "$0")/env.sh"
cd "$IOS_ROOT"
./tools/ios/check.sh
if [[ -n "${SIM_UDID:-}" ]]; then
    ./tools/ios/ui-test.sh "$@"
else
    CONFIGURATION=Release ./tools/ios/build.sh simulator
fi
