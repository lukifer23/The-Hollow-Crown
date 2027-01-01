#!/usr/bin/env bash
# Capture the first full attack cycle from the same earned approach
# used in TouchChecks. No player files, imported saves or live device.
set -euo pipefail
source "$(dirname "$0")/env.sh"
source "$(dirname "$0")/xcode-env.sh"
cd "$IOS_ROOT"
command -v ffmpeg >/dev/null
command -v ffprobe >/dev/null
mkdir -p "${REVIEW_DIR:-build/motion}"
work=$(mktemp -d "${REVIEW_DIR:-build/motion}/pressure.XXXXXX")
echo "Pump evidence in $work"
tools/ios/gen-assets.sh
"$MAKE_BIN" -j4 -f tools/ios/host.mk CFLAGS=-ffp-contract=off headless build/ios-host/check build/ios-host/visit
mkdir "$work/pilot" "$work/gallery"
build/adventure "$work/pilot" dotsbook route
build/ios-host/visit pump "$work/pilot/route" "$work/verify" "$work/arrival"
DF_PRESSURE_FILM=1 build/ios-host/check "$work/arrival" "$work/gallery" --scene pump \
    3>&1 >"$work/check.log" 2>&1 | \
    ffmpeg -hide_banner -loglevel error -xerror -nostdin -f rawvideo -pix_fmt bgra -s 960x660 \
    -r 60 -i - -an -c:v libx264 -preset veryfast -crf 16 -pix_fmt yuv420p "$work/metal.mp4"
test "$(ffprobe -v error -select_streams v:0 -count_frames -show_entries stream=nb_read_frames \
    -of default=noprint_wrappers=1:nokey=1 "$work/metal.mp4")" = 528
tail -1 "$work/check.log"
echo "PASS $work/metal.mp4"
