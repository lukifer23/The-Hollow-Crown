# Shared Apple build environment. Prefer Xcode's C compiler over any custom
# Swift toolchain. On recent Xcode installs Metal is a separate component
# and must precede XcodeDefault (which also contains a metal launcher).
if [[ -d /Applications/Xcode.app/Contents/Developer ]]; then
    export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
    if [[ ${TOOLCHAINS:-} != *com.apple.dt.toolchain.Metal* ]]; then
        export TOOLCHAINS=com.apple.dt.toolchain.XcodeDefault
        metal_id=$(xcodebuild -showComponent MetalToolchain 2>/dev/null |
                   sed -n 's/^Toolchain Identifier: //p' || true)
        if [[ -n "$metal_id" ]]; then
            export TOOLCHAINS="$metal_id $TOOLCHAINS"
        fi
        unset metal_id
    fi
fi
