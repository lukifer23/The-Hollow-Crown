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
 verify) args="--bench /tmp/crown-$$.csv --tekko --width 480 --verify-story --trace /home/player/hollow-crown-preview/adventure.txt --frames $(($(wc -l <adventure.txt)/2)) --card-test";;
 *) echo "Use play or verify"; exit 2;;
esac
echo "Logging to /tmp/crown-run-$$.log"
control launch-application "/home/player/hollow-crown-preview/crown $args >/tmp/crown-run-$$.log 2>&1"
