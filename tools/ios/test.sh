#!/usr/bin/env bash
# Host validation that does not need an iOS runtime. Additional XCTest and
# end-to-end suites are added in their milestones.
set -euo pipefail
source "$(dirname "$0")/env.sh"
source "$(dirname "$0")/xcode-env.sh"
cd "$IOS_ROOT"
"$MAKE_BIN" -j4 headless
./tools/ios/build.sh simulator
