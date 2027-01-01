#!/usr/bin/env bash
# The pilot and replay get separate private card directories. Only the
# measurements and optional rendered images survive the run.
set -euo pipefail
source "$(dirname "$0")/env.sh"
source "$(dirname "$0")/xcode-env.sh"
cd "$IOS_ROOT"
mode=a
out=${REVIEW_DIR:-build/ios-reviews}
width=${REVIEW_WIDTH:-1280}
height=${REVIEW_HEIGHT:-880}
quality=${REVIEW_QUALITY:--1}
if [[ ${1:-} == --capture ]]; then mode=as; shift; fi
if [[ ${1:-} == --interiors ]]; then mode=si; shift; fi
if [[ ${1:-} == --arrivals ]]; then mode=sic; shift; fi
if [[ ${1:-} == --all ]]; then
    mode+=r
    shift
    set -- adventure
    while IFS= read -r name; do set -- "$@" "$name"; done <tests/routes.txt
fi
if [[ $# -lt 1 ]]; then
    echo "Usage: $0 [--capture|--interiors|--arrivals] route ... | --all" >&2
    exit 2
fi
./tools/ios/gen-assets.sh
replay=build/ios-host/replay
if [[ ${REVIEW_POSE_SANITIZERS:-0} == 1 ]]; then replay+=-poses; fi
targets=(headless "$replay")
if [[ $mode == *c* ]]; then targets+=(build/ios-host/canvas); fi
for name in "$@"; do
    if [[ $name == panreturn ]]; then targets+=(build/ios-host/return-shot); fi
    if [[ $name == stride || $name == bridle ]]; then targets+=(build/ios-host/stride); fi
done
"$MAKE_BIN" -j"${JOBS:-5}" -f tools/ios/host.mk CFLAGS=-ffp-contract=off "${targets[@]}"
scratch=$(mktemp -d "$IOS_ROOT/build/review.XXXXXX")
trap 'rm -rf "$scratch"' EXIT
# Keep the executable, shader library and pilot consistent throughout a long sweep.
cp "$replay" "$scratch/replay"
cp build/ios-host/default.metallib build/adventure "$scratch"
routes=()
files=()
for name in "$@"; do
    [[ $name =~ ^[a-zA-Z0-9_]+$ ]] || exit 2
    if [[ $name != adventure && $name != panreturn && $name != stride && $name != bridle ]] && ! grep -Fxq "$name" tests/routes.txt; then
        echo "Unknown route $name" >&2
        exit 2
    fi
    path=$(mktemp -d "$scratch/$name.XXXXXX")
    mkdir "$path/play"
    mkdir -p "$out/$name"
    if [[ $name != panreturn && $name != stride && $name != bridle ]]; then mkdir "$path/pilot"; fi
    if [[ $name == panreturn ]]; then
        build/ios-host/return-shot "$path/pilot"
    elif [[ $name == bridle ]]; then
        build/ios-host/stride "$path/pilot" bridle
    elif [[ $name == stride ]]; then
        if [[ ${REVIEW_HILL:-0} == 1 ]]; then
            build/ios-host/stride "$path/pilot" hill
        elif [[ -n ${REVIEW_HOUNDS:-} ]]; then
            build/ios-host/stride "$path/pilot" hound
        elif [[ -n ${REVIEW_GUEST_VIEW:-} ]]; then
            build/ios-host/stride "$path/pilot" hollis
        else
            build/ios-host/stride "$path/pilot"
        fi
    elif [[ $name == adventure ]]; then
        "$scratch/adventure" "$path/pilot" start route
        "$scratch/adventure" "$path/pilot" finish route
    else
        "$scratch/adventure" "$path/pilot" "$name" route
    fi
    routes+=("$name" "$path/pilot/route" "$path/pilot/points.txt" "$path/play" "$out/$name" "$path/frames.tsv")
    files+=("$path/frames.tsv" "$out/$name/frames.tsv")
done
"$scratch/replay" "$width" "$height" "$quality" "$mode" "${routes[@]}"
for ((k=0; k<${#files[@]}; k+=2)); do
    mv "${files[k]}" "${files[k+1]}"
done
