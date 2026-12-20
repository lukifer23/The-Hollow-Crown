#!/bin/bash
set -euo pipefail
export SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy
route=${ROUTE:-adventure}
verify=()
case "$route" in
    visor) verify=(--verify-inscribe); file=visor;;
    adventure) verify=(--verify-story); file=First-Light;;
    roads|river|snow|spar|inscribe|parade|foundry|kite|trail|quilt|weave|forest|glide|kestrel|longroad|ridge|crossing|livingday|secondchance|unmarked|mill|school|postmark|homestead|detour|naturalist|odyssey|visitors|lark|wedding) verify=("--verify-$route"); file=$route;;
    village|lamp|hunt|score|ride|wild) file=$route;;
    *) echo "Unknown ROUTE $route" >&2; exit 2;;
esac
input=build/$route.txt
d=$(mktemp -d build/movie.XXXXXX)
trap 'rm -f "$d/readalong.txt" "$d/track.raw" "$d/picture.mp4" "$d/film.mp4"; rmdir "$d"' EXIT
if [[ "$route" == homestead || "$route" == naturalist || "$route" == visitors || "$route" == lark || "$route" == wedding ]]; then
    python3 tools/readalong.py "$input" "$d/readalong.txt"
    input=$d/readalong.txt
fi
frames=$(( $(wc -l <"$input")/2 ))
build/crown --hidden --record --pcm "$d/track.raw" "${verify[@]}" --trace "$input" --width 480 --frames "$frames" |
ffmpeg -hide_banner -loglevel error -y -f rawvideo -pixel_format rgba -video_size 640x480 -framerate 30 -i - -vf vflip -c:v libx264 -threads 3 -crf 18 -pix_fmt yuv420p "$d/picture.mp4"
test "$(wc -c <"$d/track.raw")" -eq "$((frames*735*2))"
ffmpeg -hide_banner -loglevel error -i "$d/picture.mp4" -f s16le -ar 22050 -ac 1 -i "$d/track.raw" -c:v copy -c:a aac -b:a 80k -movflags +faststart "$d/film.mp4"
mv "$d/film.mp4" "build/$file.mp4"
echo "Recorded $frames frames with audio in build/$file.mp4"
