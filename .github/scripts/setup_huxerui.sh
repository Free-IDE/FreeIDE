#!/usr/bin/env bash
set -euo pipefail

# The archives are pinned to the same ABI for the host and every plugin.
# See docs/build.md for the upstream installers and release checksums.
version=0.8.0
target=${1:-}
host=${target%%-*}
case "$target" in
    linux-arm64) package=linux-aarch64.tar.gz; digest=7f657647de7ba9b2064ee1a30b16e28c58e8b0a71227d7d007cb8e3a0cb2831d ;;
    linux-x86_64) package=linux-x86_64.tar.gz; digest=498ff187b05e742dfb24e10e152c734fcd33052f4b8fec0d5e0c7b680631e9c2 ;;
    macos-x86_64) package=macos-x86_64.tar.gz; digest=3a77e887e65ac3af7663b40c4e234273170bb66c6165ed56b017184951bbff34 ;;
    macos-arm64) package=macos-arm64.tar.gz; digest=84ef20eb9cba99c543f512386550b7a1173a585f5538bf03b259b9e8438f74f5 ;;
    windows-x86_64) package=windows-x86_64.zip; digest=0ad96b22f3f6b10c1c1b16cb9f70d82dabf5454e53e20eec53616756f3cafa43 ;;
    *) echo "Unsupported SDK host: ${1:-missing}" >&2; exit 2 ;;
esac

temp="$RUNNER_TEMP"
if [[ "$host" == windows ]]; then
    temp=$(cygpath -u "$temp")
fi
cache="$temp/freeide-downloads"
mkdir -p "$cache"
dir=$(mktemp -d "$temp/huxerui.XXXXXXXX")
checksum=(sha256sum)
if [[ "$host" == macos ]]; then checksum=(shasum -a 256); fi

verify() {
    printf '%s  %s\n' "$1" "$2" | "${checksum[@]}" -c -
}

download() {
    local url=$1 sha=$2 file="$cache/${1##*/}"
    if [[ -f "$file" ]] && verify "$sha" "$file"; then
        return
    fi
    curl --fail --location --show-error --silent --retry 3 --connect-timeout 30 \
        --output "$dir/download" "$url"
    verify "$sha" "$dir/download"
    mv -f "$dir/download" "$file"
}

archive="huxerui-sdk-$version-$package"
download "https://github.com/HuxerUI/HuxerUI/releases/download/v$version/$archive" "$digest"
mkdir "$dir/sdk"
if [[ "$host" == windows ]]; then
    python -m zipfile -e "$(cygpath -m "$cache/$archive")" "$(cygpath -m "$dir/sdk")"
else
    tar -xzf "$cache/$archive" -C "$dir/sdk"
fi

sdk="$dir/sdk"
if [[ ! -f "$sdk/include/huxerui/huxerui.h" ]]; then
    for entry in "$dir/sdk"/*; do
        if [[ -f "$entry/include/huxerui/huxerui.h" ]]; then
            sdk="$entry"
            break
        fi
    done
fi
if [[ ! -f "$sdk/include/huxerui/huxerui.h" ]]; then
    echo "SDK header missing in $archive" >&2
    exit 1
fi
cli="$sdk/bin/huxerui"
if [[ "$host" == windows ]]; then
    cli="$cli.exe"
    sdk=$(cygpath -m "$sdk")
fi
actual=$(HUXERUI_HOME="$sdk" "$cli" --version)
actual=${actual%$'\r'}
if [[ "$actual" != "huxerui $version" ]]; then
    echo "Expected HuxerUI $version, found $actual" >&2
    exit 1
fi
printf 'HUXERUI_HOME=%s\n' "$sdk" >> "$GITHUB_ENV"
printf '%s/bin\n' "$sdk" >> "$GITHUB_PATH"
printf 'HuxerUI %s SDK: %s\n' "$version" "$sdk"

if [[ "$host" == linux && "${2:-}" == package ]]; then
    if [[ "$target" == linux-arm64 ]]; then
        arch=aarch64
        patch_sha=ef0868f7f6e932c1ba974850ab68e893b3206b581442e734258dea66cbc0ebea
        tool_sha=f0837e7448a0c1e4e650a93bb3e85802546e60654ef287576f46c71c126a9158
    else
        arch=x86_64
        patch_sha=a493df96abeecee55d539071e9bace94d32458a3baf54d9495da94f44c647d86
        tool_sha=ed4ce84f0d9caff66f50bcca6ff6f35aae54ce8135408b3fa33abfc3cb384eb0
    fi
    archive="patchelf-0.19.0-$arch.tar.gz"
    download "https://github.com/NixOS/patchelf/releases/download/0.19.0/$archive" \
        "$patch_sha"
    download "https://github.com/AppImage/appimagetool/releases/download/1.9.1/appimagetool-$arch.AppImage" \
        "$tool_sha"
    tar -xzf "$cache/$archive" -C "$dir" ./bin/patchelf
    install -m 0755 "$cache/appimagetool-$arch.AppImage" "$dir/bin/appimagetool"
    "$dir/bin/patchelf" --version
    printf 'ARCH=%s\n' "$arch" >> "$GITHUB_ENV"
    # HuxerUI prepends its CMake directory, which can contain an old patchelf.
    printf '%s/bin\n' "$dir" >> "$GITHUB_PATH"
    printf 'APPIMAGE_EXTRACT_AND_RUN=1\nCMAKE_PROGRAM_PATH=%s/bin%s\n' \
        "$dir" "${CMAKE_PROGRAM_PATH:+:$CMAKE_PROGRAM_PATH}" >> "$GITHUB_ENV"
fi
