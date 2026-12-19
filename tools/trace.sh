#!/bin/bash
set -eu
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
build/adventure "$d" start route
build/adventure "$d" finish route
mv "$d/route" build/adventure.txt
mv "$d/points.txt" build/points.txt
mkdir "$d/village"
build/adventure "$d/village" village route
mv "$d/village/route" build/village.txt
mv "$d/village/points.txt" build/village-points.txt
mkdir "$d/lamp"
build/adventure "$d/lamp" lamp route
mv "$d/lamp/route" build/lamp.txt
mv "$d/lamp/points.txt" build/lamp-points.txt
