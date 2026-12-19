#!/bin/bash
set -euo pipefail
export SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy
build/crown --hidden --record --verify-story --trace build/adventure.txt --width 480 --frames $(($(wc -l <build/adventure.txt)/2)) |
ffmpeg -hide_banner -loglevel error -y -f rawvideo -pixel_format rgba -video_size 640x480 -framerate 30 -i - -vf vflip -c:v libx264 -threads 3 -crf 18 -pix_fmt yuv420p -movflags +faststart build/First-Light.mp4
