#!/usr/bin/env bash
# Requires an available macOS output device and Metal. Run the game host
# with zero master gain and use the real output queue for both checks.
set -euo pipefail
source "$(dirname "$0")/env.sh"
source "$(dirname "$0")/xcode-env.sh"
cd "$IOS_ROOT"
./tools/ios/gen-assets.sh
"$MAKE_BIN" -f tools/ios/host.mk -j2 CFLAGS=-ffp-contract=off build/ios-host/queue build/ios-host/check build/ios-host/default.metallib
scratch=$(mktemp -d "$IOS_ROOT/build/queue.XXXXXX")
trap 'rm -rf "$scratch"' EXIT
DF_AUDIO_SILENT=1 build/ios-host/queue "$scratch"
mkdir "$scratch/session"
build/ios-host/check "$scratch/session" --audio-restarts
