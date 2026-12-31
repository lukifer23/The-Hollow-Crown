# Source this file from tools/ios scripts. Paths are relative to the repo.
ios_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
export IOS_ROOT="$ios_root"
if [[ -x /opt/homebrew/opt/make/libexec/gnubin/make ]]; then
    export PATH="/opt/homebrew/opt/make/libexec/gnubin:$PATH"
fi
if ! command -v gmake >/dev/null 2>&1 && ! make --version 2>/dev/null | grep -q 'GNU Make 4'; then
    echo "GNU make 4.x is required (brew install make)." >&2
    exit 2
fi
export MAKE_BIN="$(command -v gmake >/dev/null 2>&1 && command -v gmake || command -v make)"
export IOS_VENV="$IOS_ROOT/.venv-ios"
export IOS_PY="$IOS_VENV/bin/python"
export FONT_DIR="$IOS_ROOT/ios/ThirdParty/fonts"
