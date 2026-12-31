#!/bin/bash
# The map and route generators read no external inputs. Only the binary
# and arguments decide their output. A shared header can relink either
# generator while leaving its result (and therefore its mtime) untouched.
set -euo pipefail
output=$1
shift
stamp=$output.receipt
tmp=$(mktemp -d "$output.XXXXXXXX")
trap 'rm -rf "$tmp"' EXIT

recipe() {
    sha256sum "$0" "$1"
    printf '%s\0' "$@" | sha256sum
}
reuse=0
if command -v sha256sum >/dev/null; then
    reuse=1
    recipe "$@" > "$tmp/before"
    if [[ -f $output && ! -L $output && -f $stamp && ! -L $stamp ]] &&
       { cat "$tmp/before"; sha256sum < "$output"; } | cmp -s - "$stamp"; then
        exit 0
    fi
fi

"$@" > "$tmp/new"
if (( reuse )); then
    recipe "$@" > "$tmp/after"
    cmp "$tmp/before" "$tmp/after"
    sha256sum < "$tmp/new" > "$tmp/hash"
fi
if [[ -L $output ]] || ! cmp -s "$tmp/new" "$output"; then
    mv -f "$tmp/new" "$output"
fi
if (( reuse )); then
    # Record the bytes produced, even if another caller published
    # its own file in between. A mismatched receipt forces a fresh run.
    cat "$tmp/before" "$tmp/hash" > "$tmp/stamp"
    mv -f "$tmp/stamp" "$stamp"
fi
