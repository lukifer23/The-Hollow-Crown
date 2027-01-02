#!/usr/bin/env bash
# Render through Metal and exercise the real game using only temporary saves.
set -euo pipefail
source "$(dirname "$0")/env.sh"
source "$(dirname "$0")/xcode-env.sh"
cd "$IOS_ROOT"
if [[ $# == 2 && $1 == --cold-flights && $2 =~ ^[1-9][0-9]?$ ]]; then
    export DF_PROBE_INTERRUPTION=1 DF_METAL_DIAGNOSTICS=1
elif [[ $# != 0 && ( $# != 1 || ( "$1" != --doors && "$1" != --field && "$1" != --scene && "$1" != --friends && "$1" != --flights ) ) ]]; then
    echo "Usage: $0 [--doors | --field | --scene | --friends | --flights | --cold-flights rounds]" >&2
    exit 2
fi
./tools/ios/gen-assets.sh
"$MAKE_BIN" -j"${JOBS:-5}" -f tools/ios/host.mk CFLAGS=-ffp-contract=off ios-host build/ios-host/visit
if [[ $# == 0 ]]; then
    "$MAKE_BIN" -f tools/ios/host.mk CFLAGS=-ffp-contract=off build/ios-host/canvas
    "$IOS_PY" tools/ios/canvas.py --check
    "$IOS_PY" tools/ios/test_canvas.py
    "$IOS_PY" tools/ios/test_journey.py
fi
testdir=$(mktemp -d "$IOS_ROOT/build/ios-tests.XXXXXX")
trap 'rm -rf "$testdir"' EXIT
mkdir -p "$testdir/journey" build/ios-host/gallery
if [[ $# == 0 ]]; then
    "$IOS_PY" tools/ios/terrain.py "$testdir/terrain"
fi
if [[ $# == 0 || ${1:-} == --flights || ${1:-} == --cold-flights ]]; then
    scenes=(rime hop nightpost)
    for scene in "${scenes[@]}"; do
        case "$scene" in
            rime) route=kite ;;
            hop) route=wings ;;
            nightpost) route=nightpost ;;
        esac
        from="$testdir/pilot-$scene"
        mkdir "$from"
        build/adventure "$from" "$route" route
        build/ios-host/visit "$scene" "$from/route" "$testdir/verify-$scene" "$testdir/$scene"
        if [[ ${1:-} != --cold-flights ]]; then
            build/ios-host/check "$testdir/$scene" build/ios-host/gallery --scene "$scene"
        fi
    done
    if [[ ${1:-} == --flights ]]; then exit; fi
    if [[ ${1:-} == --cold-flights ]]; then
        # Each cold process gets a fresh copy of the same earned journey.
        # Leave a log and captures for every attempt, including recoveries.
        out=$(mktemp -d "$IOS_ROOT/build/cold-flights.XXXXXX")
        echo "$out"
        failures=0
        for ((round=0; round<$2; ++round)); do
            for ((j=0; j<${#scenes[@]}; ++j)); do
                scene=${scenes[(round+j)%${#scenes[@]}]}
                name="$scene-$((round+1))"
                mkdir "$out/$name"
                cp -R "$testdir/$scene" "$testdir/$name"
                if build/ios-host/check "$testdir/$name" "$out/$name" --scene "$scene" >"$out/$name.log" 2>&1 &&
                   grep -q "^PASS $scene flight, seven safe areas, both grips" "$out/$name.log"; then
                    echo "PASS $name"
                else
                    echo "FAILED $name" >&2
                    tail -12 "$out/$name.log" >&2
                    failures=$((failures+1))
                fi
            done
        done
        echo "$failures failures in $(($2*${#scenes[@]})) cold launches"
        (( failures == 0 ))
        exit
    fi
fi
if [[ ${1:-} != --field && ${1:-} != --scene && ${1:-} != --doors ]]; then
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
if [[ ${1:-} != --field && ${1:-} != --doors ]]; then
    mkdir "$testdir/bell" "$testdir/crypt"
    build/adventure "$testdir/bell" start route
    for scene in keeper vault opponents board wardens cargo washing mistake captain pedal coffer crown roots pip wave pans crystals hum valve crabs tread fitting needle orchard harrow pump bucket corrie lunch wishes basket stool fieldpath poolpath snowpath harppath fieldout poolout snowout harpout shutters stage seat Stew Humbug Crumb Shadow Upstairs Button Cuckoo nursery feather; do
        from="$testdir/bell"
        if [[ $scene == tread || $scene == fitting ]]; then
            from="$testdir/hammer"
            if [[ ! -d $from ]]; then
                mkdir "$from"
                build/adventure "$from" hammer route
            fi
        elif [[ $scene == wave || $scene == pans || $scene == crystals || $scene == hum ]]; then
            from="$testdir/underdeep"
            if [[ ! -d $from ]]; then
                mkdir "$from"
                build/adventure "$from" underdeep route
            fi
        elif [[ $scene == valve ]]; then
            from="$testdir/millrace"
            mkdir "$from"
            build/adventure "$from" millrace route
        elif [[ $scene == vault ]]; then
            build/adventure "$from" finish route
        elif [[ $scene == harrow || $scene == pump || $scene == bucket || $scene == corrie || $scene == lunch ||
                $scene == wishes || $scene == basket || $scene == stool || $scene == fieldpath ||
                $scene == poolpath || $scene == snowpath || $scene == harppath ||
                $scene == fieldout || $scene == poolout || $scene == snowout || $scene == harpout ]]; then
            from="$testdir/dotsbook"
            if [[ ! -d $from ]]; then
                mkdir "$from"
                build/adventure "$from" dotsbook route
            fi
        elif [[ $scene == cargo || $scene == washing || $scene == mistake || $scene == captain ]]; then
            route=goodhands
            if [[ $scene == captain ]]; then route=captainsround; fi
            from="$testdir/case-$route"
            if [[ ! -d $from ]]; then
                mkdir "$from"
                build/adventure "$from" "$route" route
            fi
        elif [[ $scene == crown || $scene == roots || $scene == pip || $scene == orchard || $scene == crabs || $scene == needle ]]; then
            route=odyssey
            if [[ $scene == crabs ]]; then route=kettle; fi
            if [[ $scene == needle ]]; then route=warmbrick; fi
            from="$testdir/case-$route"
            if [[ ! -d $from ]]; then
                mkdir "$from"
                build/adventure "$from" "$route" route
            fi
        elif [[ $scene == coffer ]]; then
            from="$testdir/hunt"
            mkdir "$from"
            build/adventure "$from" hunt route
        elif [[ $scene == shutters || $scene == stage || $scene == seat ]]; then
            from="$testdir/theatre"
            if [[ ! -d $from ]]; then
                mkdir "$from"
                build/adventure "$from" footlights route
            fi
        elif [[ $scene =~ ^(Stew|Humbug|Crumb|Shadow|Upstairs|Button|Cuckoo|nursery|feather)$ ]]; then
            from="$testdir/kitten"
            if [[ ! -d $from ]]; then
                mkdir "$from"
                build/adventure "$from" opendoors route
            fi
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
        if [[ $scene == cargo || $scene == captain ]]; then
            jobs=belljobs
            if [[ $scene == captain ]]; then jobs=owljobs; fi
            cp -R "$testdir/$scene" "$testdir/$jobs"
            build/ios-host/check "$testdir/$jobs" build/ios-host/gallery --scene "$jobs"
        elif [[ $scene == wave ]]; then
            for speed in 30 120; do
                cp -R "$testdir/wave" "$testdir/wave$speed"
                build/ios-host/check "$testdir/wave$speed" build/ios-host/gallery --scene "wave$speed"
            done
        elif [[ $scene == valve ]]; then
            cp -R "$testdir/valve" "$testdir/lightfirst"
            build/ios-host/check "$testdir/lightfirst" build/ios-host/gallery --scene lightfirst
        elif [[ $scene == crabs ]]; then
            for speed in 30 60 120 quiet; do
                cp -R "$testdir/crabs" "$testdir/pots$speed"
                build/ios-host/check "$testdir/pots$speed" build/ios-host/gallery --scene "pots$speed"
            done
        elif [[ $scene == nursery ]]; then
            for speed in 30 60 120; do
                cp -R "$testdir/nursery" "$testdir/paw$speed"
                DF_PAW_POINTS="$testdir/contact$speed" \
                    build/ios-host/check "$testdir/paw$speed" build/ios-host/gallery --scene "paw$speed"
            done
            cmp "$testdir/contact30" "$testdir/contact60"
            cmp "$testdir/contact60" "$testdir/contact120"
            echo "PASS 211 common poses of the feather and 24 feet at 30, 60 and 120 Hz"
        elif [[ $scene == tread ]]; then
            for speed in 30 60 120; do
                cp -R "$testdir/tread" "$testdir/yard$speed"
                build/ios-host/check "$testdir/yard$speed" build/ios-host/gallery --scene "yard$speed"
            done
        elif [[ $scene == fitting ]]; then
            for speed in 30 60 120; do
                cp -R "$testdir/fitting" "$testdir/range$speed"
                build/ios-host/check "$testdir/range$speed" build/ios-host/gallery --scene "range$speed"
            done
        elif [[ $scene == pump ]]; then
            cp -R "$testdir/pump" "$testdir/coldpump"
            build/ios-host/check "$testdir/coldpump" build/ios-host/gallery --scene coldpump
        elif [[ $scene == corrie ]]; then
            cp -R "$testdir/corrie" "$testdir/lategate"
            build/ios-host/check "$testdir/lategate" build/ios-host/gallery --scene lategate
        fi
        build/ios-host/check "$testdir/$scene" build/ios-host/gallery --scene "$scene"
    done
    if [[ ${1:-} == --scene ]]; then exit; fi
fi
build/adventure "$testdir/journey" homestead
build/ios-host/traveler "$testdir/journey" "$testdir/check"
if [[ $# == 0 || ${1:-} == --doors ]]; then
    cp -R "$testdir/check" "$testdir/doors"
    build/ios-host/check "$testdir/doors" build/ios-host/gallery --doors
    if [[ ${1:-} == --doors ]]; then exit; fi
fi
mkdir "$testdir/districts"
build/ios-host/check "$testdir/districts" --districts
if [[ ${1:-} == --field ]]; then
    build/ios-host/check --mesh
    build/ios-host/check "$testdir/check" build/ios-host/gallery --field
    exit
fi
cp -R "$testdir/check" "$testdir/returngame"
build/ios-host/check "$testdir/returngame" build/ios-host/gallery --scene returngame
build/ios-host/stereo "$testdir/check"
build/ios-host/check "$testdir/check" build/ios-host/gallery
build/ios-host/audio
