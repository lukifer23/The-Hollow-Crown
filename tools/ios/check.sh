#!/usr/bin/env bash
# Render through Metal and exercise the real game using only temporary saves.
set -euo pipefail
source "$(dirname "$0")/env.sh"
source "$(dirname "$0")/xcode-env.sh"
cd "$IOS_ROOT"
if [[ $# != 0 && ( $# != 1 || ( "$1" != --field && "$1" != --scene && "$1" != --friends && "$1" != --flights ) ) ]]; then
    echo "Usage: $0 [--field | --scene | --friends | --flights]" >&2
    exit 2
fi
./tools/ios/gen-assets.sh
"$MAKE_BIN" -j"${JOBS:-5}" -f tools/ios/host.mk CFLAGS=-ffp-contract=off ios-host build/ios-host/visit
testdir=$(mktemp -d "$IOS_ROOT/build/ios-tests.XXXXXX")
trap 'rm -rf "$testdir"' EXIT
mkdir -p "$testdir/journey" build/ios-host/gallery
if [[ $# == 0 || ${1:-} == --flights ]]; then
    for scene in rime hop nightpost; do
        case "$scene" in
            rime) route=kite ;;
            hop) route=wings ;;
            nightpost) route=nightpost ;;
        esac
        from="$testdir/pilot-$scene"
        mkdir "$from"
        build/adventure "$from" "$route" route
        build/ios-host/visit "$scene" "$from/route" "$testdir/verify-$scene" "$testdir/$scene"
        build/ios-host/check "$testdir/$scene" build/ios-host/gallery --scene "$scene"
    done
    if [[ ${1:-} == --flights ]]; then exit; fi
fi
if [[ ${1:-} != --field && ${1:-} != --scene ]]; then
    # Reach the big room, meet all three residents and take two of
    # them for a walk. Their actual save has the first slot occupied.
    mkdir "$testdir/pets"
    build/adventure "$testdir/pets" friends
    build/ios-host/check "$testdir/pets" build/ios-host/gallery --scene friends
    if [[ ${1:-} == --friends ]]; then
        build/adventure "$testdir/journey" homestead
        build/ios-host/check "$testdir/journey" build/ios-host/gallery --scene companions
        exit
    fi
fi
if [[ ${1:-} != --field ]]; then
    mkdir "$testdir/bell" "$testdir/crypt"
    build/adventure "$testdir/bell" start route
    for scene in keeper vault opponents board wardens pedal; do
        from="$testdir/bell"
        if [[ $scene == vault ]]; then
            build/adventure "$from" finish route
        elif [[ $scene == opponents ]]; then
            from="$testdir/crypt"
            build/adventure "$from" onelamp route
        else
            if [[ $scene == board || $scene == wardens || $scene == pedal ]]; then
                from="$testdir/board-$scene"
                mkdir "$from"
                route=wardens
                if [[ $scene == board ]]; then route=bounties; fi
                if [[ $scene == pedal ]]; then route=newcomers; fi
                build/adventure "$from" "$route" route
            fi
        fi
        build/ios-host/visit "$scene" "$from/route" "$testdir/verify-$scene" "$testdir/$scene"
        build/ios-host/check "$testdir/$scene" build/ios-host/gallery --scene "$scene"
    done
    if [[ ${1:-} == --scene ]]; then exit; fi
fi
build/adventure "$testdir/journey" homestead
build/ios-host/traveler "$testdir/journey" "$testdir/check"
if [[ ${1:-} == --field ]]; then
    build/ios-host/check "$testdir/check" build/ios-host/gallery --field
    exit
fi
build/ios-host/stereo "$testdir/check"
build/ios-host/check "$testdir/check" build/ios-host/gallery
build/ios-host/audio
