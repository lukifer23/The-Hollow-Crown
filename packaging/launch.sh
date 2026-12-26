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
game=/home/player/hollow-crown-preview
case "${1-play}" in
 play) cmd="$game/crown --data /home/player/.local/hollow-crown-preview";;
 proof) cmd="$game/crown --proof-book --width 480";;
 ''|*[!a-z0-9]*)
    echo "Use play, proof, verify or a packaged replay name" >&2; exit 2;;
 *)
    route=$1
    if [ "$route" = verify ]; then route=adventure; fi
    grep -q "^$route " journeys.list || { echo "Unknown replay $1" >&2; exit 2; }
    cmd="sh $game/replay.sh $route";;
esac
echo "Logging to /tmp/crown-run-$$.log"
control launch-application "$cmd >/tmp/crown-run-$$.log 2>&1"
