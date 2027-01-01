#!/usr/bin/env bash
# Requires an available macOS output device. No sound should reach the speakers.
set -euo pipefail
source "$(dirname "$0")/env.sh"
source "$(dirname "$0")/xcode-env.sh"
cd "$IOS_ROOT"
./tools/ios/gen-assets.sh
"$MAKE_BIN" -f tools/ios/host.mk -j2 CFLAGS=-ffp-contract=off build/ios-host/queue
scratch=$(mktemp -d "$IOS_ROOT/build/queue.XXXXXX")
trap 'rm -rf "$scratch"' EXIT
DF_AUDIO_SILENT=1 build/ios-host/queue "$scratch"
