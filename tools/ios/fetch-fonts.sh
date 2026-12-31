#!/usr/bin/env bash
# Fetch the two Liberation Bold faces used by the upstream asset generators.
# They are build tools (SIL OFL 1.1, packaging/FONT-LICENSE), not shipped
# runtime resources. The release is pinned by URL and SHA-256.
set -euo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd)
dest="$root/ios/ThirdParty/fonts"
url='https://github.com/liberationfonts/liberation-fonts/files/7261482/liberation-fonts-ttf-2.1.5.tar.gz'
sha='7191c669bf38899f73a2094ed00f7b800553364f90e2637010a69c0e268f25d0'

if [[ -f "$dest/LiberationSans-Bold.ttf" && -f "$dest/LiberationSerif-Bold.ttf" ]]; then
    exit 0
fi
mkdir -p "$dest"
tmp=$(mktemp -d "${TMPDIR:-/tmp}/crown-fonts.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
curl -fsSL "$url" -o "$tmp/fonts.tar.gz"
actual=$(shasum -a 256 "$tmp/fonts.tar.gz" | awk '{print $1}')
if [[ "$actual" != "$sha" ]]; then
    echo "Liberation font archive checksum mismatch: $actual" >&2
    exit 1
fi
tar -xzf "$tmp/fonts.tar.gz" -C "$tmp"
cp "$tmp/liberation-fonts-ttf-2.1.5/LiberationSans-Bold.ttf" "$dest/LiberationSans-Bold.ttf"
cp "$tmp/liberation-fonts-ttf-2.1.5/LiberationSerif-Bold.ttf" "$dest/LiberationSerif-Bold.ttf"
cp "$root/packaging/FONT-LICENSE" "$dest/FONT-LICENSE"
echo "Liberation 2.1.5 fonts ready in ios/ThirdParty/fonts"
