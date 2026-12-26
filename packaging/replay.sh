#!/bin/sh
# Called by launch.sh inside the supervised application. The supervisor may
# run as another user, so it must own the temporary directory and its cleanup.
set -eu
cd "$(dirname "$0")"
case ${1-} in ''|*[!a-z0-9]*) exit 2;; esac
name=$1
case $name in
    adventure) check=story;;
    visor) check=inscribe;;
    *) check=$name;;
esac
entry=$(awk -v n="$name" '$1 == n { print $2, $3, $4 }' journeys.list)
set -- $entry
test "$#" = 3 || exit 2
lines=$1
bytes=$2
checksum=$3
test "$lines" -gt 0 && test "$((lines % 2))" -eq 0 || exit 2
frames=$((lines / 2))
free_kib() { df -Pk "$1" | awk 'NR==2 {print $4}'; }

# Allow 512 bytes per interval for the CSV and leave space for the system.
# The longest recording and its measurements do not fit together in /tmp.
room=$(free_kib /tmp)
need=$((bytes / 1024 + 8192))
test "$room" -gt "$need" || { echo "Too little temporary space for $name" >&2; exit 3; }
base=/tmp
if [ "$room" -lt "$((need + frames / 2))" ]; then
    base=/home/player
    test "$(free_kib "$base")" -gt "$((frames / 2 + 524288))" ||
        { echo "Too little card space for measurements" >&2; exit 3; }
fi
where=$(mktemp -d /tmp/crown-journey-XXXXXX)
trace=$where/$name.txt
trap 'rm -f "$trace"; rmdir "$where"' EXIT
trap 'exit 1' HUP INT TERM
# Read only the requested member. Never restore host ownership or permissions.
xz -dc journeys.tar.xz | tar -xOf - "$name.txt" >"$trace"
actual=$(sha256sum "$trace")
test "${actual%% *}" = "$checksum" && test "$(wc -l <"$trace")" -eq "$lines" ||
    { echo "Incomplete journey $name" >&2; exit 4; }
out=$base/${where##*/}.csv
echo "Measurements in $out"
./crown --bench "$out" --tekko --width 480 "--verify-$check" \
    --trace "$trace" --frames "$frames" --card-test
