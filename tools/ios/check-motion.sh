#!/usr/bin/env bash
# Continuous stretches of real gameplay. Cuts and static pages are excluded.
set -euo pipefail
source "$(dirname "$0")/env.sh"
cd "$IOS_ROOT"
mkdir -p "${REVIEW_DIR:-build/motion}"
suite=$(mktemp -d "${REVIEW_DIR:-build/motion}/check.XXXXXX")
export REVIEW_DIR="$suite"
export REVIEW_WIDTH="${REVIEW_WIDTH:-864}" REVIEW_HEIGHT="${REVIEW_HEIGHT:-594}"
export REVIEW_QUALITY="${REVIEW_QUALITY:-2}" REVIEW_WARMUP=30
echo "Motion evidence in $suite"
pair() {
    ./tools/ios/motion.sh "$@" 60
    ./tools/ios/motion.sh "$@" 120
    python3 ./tools/ios/motion.py --continuous "$suite/$1-$2-60Hz."* "$suite/$1-$2-120Hz."*
}
pair trail goldroad 100 80
pair weatherbook inTheRain 47 85
pair hunt parry 61 59
