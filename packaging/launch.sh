#!/bin/sh
# Invoke from an authorized goodluckOS shell. This never stops an application.
set -eu
cd /home/player/hollow-crown-preview
sha256sum -c SHA256SUMS
test -x ./crown
control() {
    if [ "$(id -u)" = 0 ]; then /usr/local/bin/appctl "$@"
    else doas /usr/local/bin/appctl "$@"; fi
}
state=$(control status)
echo "$state"
echo "$state" | grep -q '^appd: running'
echo "$state" | grep -q '^launcher cgroup: populated'
if echo "$state" | grep -q '^application cgroup: populated'; then exit 3; fi
case "${1:-play}" in
 play) args="--data /home/player/.local/hollow-crown-preview";;
 verify|roads|river|snow|spar|inscribe|parade|foundry|kite|trail|quilt|weave|forest|glide|kestrel|longroad|ridge|crossing|livingday|secondchance|unmarked|mill|school|postmark|homestead|detour|naturalist|odyssey|visitors|lark|wedding|visor)
    if [ "$1" = verify ]; then input=adventure.txt; verify=--verify-story
    elif [ "$1" = visor ]; then input=visor.txt; verify=--verify-inscribe
    else input=$1.txt; verify=--verify-$1; fi
    args="--bench /tmp/crown-$$.csv --tekko --width 480 $verify --trace /home/player/hollow-crown-preview/$input --frames $(($(wc -l <"$input")/2)) --card-test";;
 *) echo "Use play, verify, roads, river, snow, spar, inscribe, parade, foundry, kite, trail, quilt, weave, forest, glide, kestrel, longroad, ridge, crossing, livingday, secondchance, unmarked, mill, school, postmark, homestead, detour, naturalist, odyssey, visitors, lark, wedding or visor"; exit 2;;
esac
echo "Logging to /tmp/crown-run-$$.log"
control launch-application "/home/player/hollow-crown-preview/crown $args >/tmp/crown-run-$$.log 2>&1"
