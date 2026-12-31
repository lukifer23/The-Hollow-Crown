#!/usr/bin/env bash
# Render through Metal and exercise the real game using only temporary saves.
set -euo pipefail
source "$(dirname "$0")/env.sh"
source "$(dirname "$0")/xcode-env.sh"
cd "$IOS_ROOT"
if [[ $# != 0 && ( $# != 1 || "$1" != --field ) ]]; then
    echo "Usage: $0 [--field]" >&2
    exit 2
fi
./tools/ios/gen-assets.sh
"$MAKE_BIN" -j"${JOBS:-5}" -f tools/ios/host.mk CFLAGS=-ffp-contract=off ios-host
testdir=$(mktemp -d "$IOS_ROOT/build/ios-tests.XXXXXX")
trap 'rm -rf "$testdir"' EXIT
mkdir -p "$testdir/journey" build/ios-host/gallery
build/adventure "$testdir/journey" homestead
build/ios-host/traveler "$testdir/journey" "$testdir/check"
if [[ ${1:-} == --field ]]; then
    build/ios-host/check "$testdir/check" build/ios-host/gallery --field
    exit
fi
build/ios-host/stereo "$testdir/check"
build/ios-host/check "$testdir/check" build/ios-host/gallery
build/ios-host/audio
