#!/usr/bin/env bash
# Capture real Metal output at a fixed display cadence around a pilot marker.
# Encoding is offline. Frame timings describe the Mac GPU, never phone FPS.
set -euo pipefail
source "$(dirname "$0")/env.sh"
cd "$IOS_ROOT"
if [[ $# -lt 4 || $# -gt 5 || ! $1 =~ ^[[:alnum:]_]+$ || ! $2 =~ ^[[:alnum:]_]+$ ||
      ! $3 =~ ^(0|[1-9][0-9]{0,4})$ || ! $4 =~ ^[1-9][0-9]{0,4}$ ]]; then
    echo "Usage: tools/ios/motion.sh route marker ticks-before ticks-after [30|60|120]" >&2
    exit 2
fi
rate=${5:-60}
width=${REVIEW_WIDTH:-1280}
height=${REVIEW_HEIGHT:-880}
if [[ ! $rate =~ ^(30|60|120)$ || ! $width =~ ^[1-9][0-9]{2,3}$ || ! $height =~ ^[1-9][0-9]{2,3}$ ]] ||
   (( width % 2 || height % 2 || $3>36000 || $4>36000 )); then
    echo "Choose 30, 60 or 120 Hz, even dimensions and up to 36000 ticks on either side." >&2
    exit 2
fi
for bin in ffmpeg ffprobe; do
    command -v "$bin" >/dev/null || { echo "Motion capture requires $bin." >&2; exit 2; }
done
root=${REVIEW_DIR:-build/motion}
mkdir -p "$root"
scratch=$(mktemp -d "$root/.motion.XXXXXX")
trap 'rm -rf "$scratch"' EXIT
export REVIEW_WIDTH="$width" REVIEW_HEIGHT="$height"
codec=(-c:v libx264 -preset veryfast -crf 16 -pix_fmt yuv420p)
if [[ ${REVIEW_LOSSLESS:-0} == 1 ]]; then
    codec=(-c:v libx264rgb -preset ultrafast -crf 0 -pix_fmt bgr0)
fi
if [[ $1 == sail && -z ${REVIEW_GUEST_VIEW:-} && -z ${REVIEW_WALK:-} ]]; then
    export REVIEW_SAILBACK=1
fi
# Only the replay process writes to descriptors 3 through 9. Follow the pilot
# all the way to verifyRun before making any output visible to the caller.
REVIEW_DIR="$scratch" REVIEW_ACTORS=1 REVIEW_SHOTS=1 REVIEW_MOTION="$2,$3,$4,$rate" ./tools/ios/replay.sh "$1" \
    3>&1 4>"$scratch/frames.csv" 5>"$scratch/actors.csv" 6>"$scratch/shots.csv" 7>"$scratch/warden.csv" 8>"$scratch/wolves.csv" 9>"$scratch/walk.csv" >"$scratch/log" 2>&1 |
    ffmpeg -hide_banner -loglevel error -xerror -nostdin -f rawvideo -pix_fmt bgra -s "${width}x${height}" \
        -framerate "$rate" -i pipe:0 -an "${codec[@]}" -threads 4 \
        -movflags +faststart "$scratch/metal.mp4" \
        -map 0:v:0 -c:v copy -f framehash "$scratch/raw.txt" ||
    { tail -20 "$scratch/log" >&2; exit 1; }
wanted=$(( (($3+$4)*rate+59)/60 ))
# A trailing partial BGRA packet can leave the expected number of decoded
# frames while every pixel is displaced. Verify the source stream as well.
awk -F, -v width="$width" -v height="$height" -v frames="$wanted" '
    !/^#/ {
        if (NF!=6 || $1!=0 || $2!=i+0 || $3!=i+0 || $4!=1 || $5!=width*height*4) bad=1
        ++i
    }
    END {exit bad || i!=frames}
' "$scratch/raw.txt" ||
    { echo "Damaged raw stream, expected $wanted complete BGRA frames." >&2; exit 1; }
got=$(ffprobe -v error -select_streams v:0 -count_frames -show_entries stream=nb_read_frames \
      -of default=noprint_wrappers=1:nokey=1 "$scratch/metal.mp4")
[[ $got == "$wanted" ]] && [[ $(wc -l < "$scratch/frames.csv") -eq $((wanted+1)) ]] ||
    { echo "Incomplete clip, expected $wanted frames, decoded $got." >&2; exit 1; }
grep '^PASS .*motion frames\|^PASS .*verified markers' "$scratch/log"
out=$(mktemp -d "$root/$1-$2-${rate}Hz.XXXXXX")
mv "$scratch/metal.mp4" "$scratch/frames.csv" "$scratch/actors.csv" "$scratch/shots.csv" "$scratch/raw.txt" "$scratch/log" "$out/"
if [[ -n ${REVIEW_SIGNAL:-} ]]; then
    mv "$scratch/walk.csv" "$out/signal.csv"
elif [[ -n ${REVIEW_UNLIT:-} ]]; then
    mv "$scratch/walk.csv" "$out/unlit.csv"
elif [[ -n ${REVIEW_GUEST_VIEW:-} ]]; then
    mv "$scratch/walk.csv" "$out/guest.csv"
elif [[ -n ${REVIEW_ROWAN:-} ]]; then
    mv "$scratch/walk.csv" "$out/rowan.csv"
elif [[ -n ${REVIEW_RIME:-} ]]; then
    mv "$scratch/walk.csv" "$out/rime.csv"
elif [[ -n ${REVIEW_SAILBACK:-} ]]; then
    mv "$scratch/walk.csv" "$out/sailback.csv"
elif [[ -s $scratch/walk.csv ]]; then
    mv "$scratch/walk.csv" "$out/"
fi
if [[ -s $scratch/wolves.csv ]]; then mv "$scratch/wolves.csv" "$out/"; fi
if [[ -s $scratch/warden.csv ]]; then mv "$scratch/warden.csv" "$out/"; fi
echo "$out/metal.mp4"
