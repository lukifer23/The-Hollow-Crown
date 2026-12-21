#!/bin/bash
set -euo pipefail
export SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy
source tools/replays.sh
selectReplay
d=$(mktemp -d build/movie.XXXXXX)
trap 'rm -f "$d/readalong.txt" "$d/track.raw" "$d/picture.mp4" "$d/film.mp4" "$d/before.mp4"; rmdir "$d"' EXIT
if [[ "$route" == homestead || "$route" == naturalist || "$route" == visitors || "$route" == lark || "$route" == wedding || "$route" == pasture || "$route" == bellcut || "$route" == social || "$route" == line || "$route" == saltwake || "$route" == tern || "$route" == kettle || "$route" == decorator || "$route" == watch || "$route" == sail || "$route" == notices || "$route" == refusal ]]; then
    python3 tools/readalong.py "$input" "$d/readalong.txt"
    input=$d/readalong.txt
fi
frames=$(( $(wc -l <"$input")/2 ))
# Both binaries have to complete the same input with a fresh profile.
# Keep audio from the new build. Compress the comparison pass on the fly
# instead of buffering several gigabytes of RGBA for one minute of travel.
flags=(--hidden --record "$verify" --trace "$input" --width 480 --frames "$frames")
raw=(-hide_banner -loglevel error -y -f rawvideo -pixel_format rgba -video_size 640x480 -framerate 30 -i -)
checkFrames() {
    test "$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 "$1")" = "$frames"
}
filters=(-vf vflip)
if [[ -n ${CROWN_BEFORE:-} ]]; then
    "$CROWN_BEFORE" "${flags[@]}" |
        ffmpeg "${raw[@]}" -vf vflip -c:v libx264 -threads 3 -preset veryfast -crf 10 -pix_fmt yuv420p "$d/before.mp4"
    checkFrames "$d/before.mp4"
    filters=(-i "$d/before.mp4" -filter_complex '[0:v]vflip[new];[1:v][new]hstack')
    file+="-compare"
fi
build/crown --pcm "$d/track.raw" "${flags[@]}" |
    ffmpeg "${raw[@]}" "${filters[@]}" -c:v libx264 -threads 3 -crf 18 -pix_fmt yuv420p "$d/picture.mp4"
checkFrames "$d/picture.mp4"
test "$(wc -c <"$d/track.raw")" -eq "$((frames*735*2))"
ffmpeg -hide_banner -loglevel error -i "$d/picture.mp4" -f s16le -ar 22050 -ac 1 -i "$d/track.raw" -c:v copy -c:a aac -b:a 80k -movflags +faststart "$d/film.mp4"
mv "$d/film.mp4" "build/$file.mp4"
echo "Recorded $frames frames with audio in build/$file.mp4"
