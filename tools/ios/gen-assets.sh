#!/usr/bin/env bash
# Generate every asset/header the Apple targets need, then stage the read-only
# art blobs and a manifest under ios/Generated/DawnforgeData. One producer at a time.
set -euo pipefail
source "$(dirname "$0")/env.sh"
cd "$IOS_ROOT"

mkdir -p ios/Generated build
# macOS has no flock(1). Use an atomic directory lock with a stale-owner escape.
lock=build/.ios-assets.lock
for i in 1 2 3; do
    if mkdir "$lock" 2>/dev/null; then
        echo $$ > "$lock/pid"
        trap 'rm -rf "$lock"' EXIT
        break
    fi
    if [[ -f "$lock/pid" ]] && ! kill -0 "$(cat "$lock/pid")" 2>/dev/null; then
        rm -rf "$lock"
        continue
    fi
    echo "Waiting for the current asset generation ($lock)..."
    sleep 2
done
if [[ ! -d "$lock" ]]; then
    echo "Could not acquire $lock" >&2
    exit 2
fi

if [[ ! -x "$IOS_PY" ]]; then
    python3.13 -m venv "$IOS_VENV"
    "$IOS_VENV/bin/pip" install --disable-pip-version-check -q -r tools/ios/requirements.txt
fi
if ! "$IOS_PY" -c 'import PIL' >/dev/null 2>&1; then
    "$IOS_VENV/bin/pip" install --disable-pip-version-check -q -r tools/ios/requirements.txt
fi
bash tools/ios/fetch-fonts.sh

export PATH="$IOS_VENV/bin:$PATH"
"$MAKE_BIN" -j4 ios-generated

# Stage only the .bin blobs referenced by src/render/assets.S.
staging=$(mktemp -d "$IOS_ROOT/ios/Generated/.resources.XXXXXX")
blobs="type fieldink atelier portraits cirrus postcards chapters gloam sky cloud valley windmere falls winter march bellbough blackroot fields bellcut reach watch chart grain bank"
manifest="$staging/manifest.txt"
: > "$manifest"
for name in $blobs; do
    src="build/$name.bin"
    if [[ ! -s "$src" ]]; then
        echo "Missing or empty generated asset: $src" >&2
        rm -rf "$staging"
        exit 1
    fi
    cp "$src" "$staging/$name.bin"
    size=$(stat -f '%z' "$staging/$name.bin")
    hash=$(shasum -a 256 "$staging/$name.bin" | awk '{print $1}')
    printf '%s %s %s\n' "$name" "$size" "$hash" >> "$manifest"
done
rm -rf ios/Generated/DawnforgeData
mv "$staging" ios/Generated/DawnforgeData
echo "Staged $(wc -l < ios/Generated/DawnforgeData/manifest.txt | tr -d ' ') resource blobs in ios/Generated/DawnforgeData"
