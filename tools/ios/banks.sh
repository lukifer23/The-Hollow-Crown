#!/usr/bin/env bash
# Work exclusively on disposable copies. Test each generation independently so
# a healthy sibling cannot mask a corrupt or unreadable backup.
set -euo pipefail
if [[ $# != 1 || ! -d "$1" ]]; then
    echo "Usage: $0 directory-of-backed-up-saves" >&2
    exit 2
fi
source "$(dirname "$0")/env.sh"
source "$(dirname "$0")/xcode-env.sh"
source_dir=$(cd -- "$1" && pwd -P)
cd "$IOS_ROOT"
shopt -s nullglob
banks=("$source_dir"/dawn-[012]-[01].save)
if [[ ${#banks[@]} == 0 ]]; then
    echo "No traveler banks in backup" >&2
    exit 2
fi
./tools/ios/gen-assets.sh
"$MAKE_BIN" -j"${JOBS:-5}" -f tools/ios/host.mk CFLAGS=-ffp-contract=off build/ios-host/bank-readback
work=$(mktemp -d "$IOS_ROOT/build/readback.XXXXXX")
trap 'rm -rf "$work"' EXIT
for bank in "${banks[@]}"; do
    name=${bank##*/}
    dir="$work/$name"
    mkdir -p "$dir/in"
    cp "$bank" "$dir/in/"
    echo "Checking $name"
    build/ios-host/bank-readback "$dir/in" "${name:5:1}" "$dir/first" "$dir/second"
    diff -qr "$dir/first" "$dir/second"
    cmp "$bank" "$dir/in/$name"
done
echo "PASS ${#banks[@]} traveler banks read separately and re-encoded twice"
