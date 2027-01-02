#!/usr/bin/env bash
# Generate every asset/header the Apple targets need, then stage the read-only
# art blobs and a manifest under ios/Generated/DawnforgeData. One producer at a time.
set -euo pipefail
source "$(dirname "$0")/env.sh"
cd "$IOS_ROOT"

mkdir -p ios/Generated build
# Xcode invokes this phase with the iPhone SDK selected. The survey,
# footpaths and art generators execute here on the Mac.
source tools/ios/xcode-env.sh
unset IPHONEOS_DEPLOYMENT_TARGET MACOSX_DEPLOYMENT_TARGET CFLAGS CPPFLAGS LDFLAGS
export SDKROOT="$(xcrun --sdk macosx --show-sdk-path)"
export CC="$(xcrun --sdk macosx --find clang)"
# Retain an exclusive kernel lock across exec, including abnormal exits.
if [[ ${1:-} != --locked ]]; then
    exec python3 - "$0" <<'PYTHON'
import fcntl, os, sys
lock = open("build/.ios-assets.flock", "a")
fcntl.flock(lock, fcntl.LOCK_EX)
os.set_inheritable(lock.fileno(), True)
os.execv("/bin/bash", ["bash", sys.argv[1], "--locked"])
PYTHON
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
"$MAKE_BIN" -j4 -f tools/ios/host.mk ios-generated build/DFClockwork.inc build/DFCompanions.inc build/DFUndertow.inc build/DFPatrol.inc build/DFGlasswing.inc build/DFUnlit.inc build/DFWarden.inc build/DFKettles.inc build/DFWolves.inc build/DFHounds.inc build/DFKittens.inc build/DFShepherd.inc build/DFRime.inc build/DFSunhart.inc build/DFPost.inc build/DFRibbon.inc build/DFHands.inc CFLAGS=-ffp-contract=off

# Use the original fonts and drawings with higher sampling density on iOS.
if [[ ! -s build/type4x.bin || tools/ios/type_sheet.py -nt build/type4x.bin ||
      tools/icons.py -nt build/type4x.bin || build/type.bin -nt build/type4x.bin ]]; then
    "$IOS_PY" tools/ios/type_sheet.py build/type4x.bin
fi
if [[ ! -s build/ground.bin || tools/ios/surface.py -nt build/ground.bin ]]; then
    "$IOS_PY" tools/ios/surface.py build/ground.bin
fi
if [[ ! -s build/craft.bin || tools/ios/craft.py -nt build/craft.bin ||
      tools/ios/surface.py -nt build/craft.bin ]]; then
    "$IOS_PY" tools/ios/craft.py build/craft.bin
fi
if [[ ! -s build/strata.bin || tools/ios/strata.py -nt build/strata.bin ||
      tools/ios/block_texture.py -nt build/strata.bin || tools/ios/surface.py -nt build/strata.bin ]]; then
    "$IOS_PY" tools/ios/strata.py build/strata.bin
fi
if [[ ! -s build/yarn.bin || tools/ios/needle.py -nt build/yarn.bin ]]; then
    "$IOS_PY" tools/ios/needle.py build/yarn.bin
fi
if [[ ! -s build/expressions.bin || tools/ios/face_sheet.py -nt build/expressions.bin ||
      tools/ios/block_texture.py -nt build/expressions.bin ||
      tools/portraits.py -nt build/expressions.bin ]]; then
    "$IOS_PY" tools/ios/face_sheet.py build/expressions.bin
fi
if [[ ! -s build/skyline.bin || ! -s build/cloudbanks.bin ||
      tools/ios/horizon.py -nt build/skyline.bin || tools/ios/horizon.py -nt build/cloudbanks.bin ]]; then
    "$IOS_PY" tools/ios/horizon.py build/skyline.bin build/cloudbanks.bin
fi
if [[ ! -s build/charts.bin || tools/ios/cartography.py -nt build/charts.bin ||
      tools/ios/block_texture.py -nt build/charts.bin ||
      build/chart.bin -nt build/charts.bin || build/geography.inc -nt build/charts.bin ]]; then
    "$IOS_PY" tools/ios/cartography.py build/charts.bin
fi
if [[ ! -s build/farink.bin || tools/ios/world_paper.py -nt build/farink.bin ||
      tools/ios/block_texture.py -nt build/farink.bin ]]; then
    "$IOS_PY" tools/ios/world_paper.py build/farink.bin
fi
if [[ ! -s build/nightroad.bin || tools/ios/night_road.py -nt build/nightroad.bin ||
      tools/ios/block_texture.py -nt build/nightroad.bin ]]; then
    "$IOS_PY" tools/ios/night_road.py build/nightroad.bin
fi
if [[ ! -s build/studio.bin || tools/ios/studio.py -nt build/studio.bin ||
      tools/ios/block_texture.py -nt build/studio.bin || tools/atelier.py -nt build/studio.bin ]]; then
    "$IOS_PY" tools/ios/studio.py build/studio.bin
fi
if [[ ! -s build/spinewind.bin || ! -s build/cloudsea.bin ||
      tools/ios/spine.py -nt build/spinewind.bin || tools/ios/spine.py -nt build/cloudsea.bin ]]; then
    "$IOS_PY" tools/ios/spine.py build/spinewind.bin build/cloudsea.bin
fi
# Stage the Apple resource table in DFArt.c.
staging=$(mktemp -d "$IOS_ROOT/ios/Generated/.resources.XXXXXX")
blobs="ground craft strata yarn skyline cloudbanks type4x fieldink studio expressions spinewind cloudsea postcards chapters gloam sky cloud valley windmere falls winter march bellbough blackroot fields bellcut reach watch charts farink nightroad grain bank"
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
if diff -qr "$staging" ios/Generated/DawnforgeData >/dev/null 2>&1; then
    rm -rf "$staging"
else
    rm -rf ios/Generated/DawnforgeData
    mv "$staging" ios/Generated/DawnforgeData
fi
echo "Staged $(wc -l < ios/Generated/DawnforgeData/manifest.txt | tr -d ' ') resource blobs in ios/Generated/DawnforgeData"
