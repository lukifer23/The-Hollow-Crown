#!/usr/bin/env bash
# Independent cold launches. Keep the first failure visible even if a
# later launch succeeds. Each pilot and replay owns a disposable save.
set -euo pipefail
source "$(dirname "$0")/env.sh"
cd "$IOS_ROOT"
expected=separate
unset DF_LAYERED_SHADOWS DF_SEPARATE_SHADOWS
if [[ ${1:-} == --layered ]]; then
    expected=layered
    export DF_LAYERED_SHADOWS=1
    shift
fi
runs=${1:-6}
if [[ $# -gt 1 || ! $runs =~ ^[1-9][0-9]?$ ]]; then
    echo "Usage: tools/ios/check-shadows.sh [--layered] [runs]" >&2
    exit 2
fi
export REVIEW_WIDTH=1080 REVIEW_HEIGHT=742 REVIEW_QUALITY=2 DF_METAL_DIAGNOSTICS=1
root=${REVIEW_DIR:-build/shadows}
mkdir -p "$root"
base=$(mktemp -d "$root/$expected.XXXXXX")
echo "$base"
bad=0
for ((n=0; n<runs; n++)); do
    out="$base/cold-$n"
    if REVIEW_DIR="$out" ./tools/ios/replay.sh owlhold >"$out.log" 2>&1 &&
       grep -q "^DFMetalGL shadows $expected," "$out.log" &&
       grep -q '^PASS owlhold, 9406 ticks, 39 verified markers, 300 screens,' "$out.log" &&
       awk -v path="$expected" '
           $1 == "M" && $10 > 0 {
               if ($9 != 1024 || $11 <= 0) exit 1
               if ($8 == (path == "layered" ? 3 : 4)) seen++
           }
           END { if (!seen) exit 1 }
       ' "$out/owlhold/frames.tsv"; then
        echo "PASS $expected shadows, cold start $((n+1))"
    else
        echo "FAILED $out.log" >&2
        tail -10 "$out.log" >&2
        bad=$((bad+1))
    fi
done
echo "$bad failures in $runs cold launches"
(( bad == 0 ))
