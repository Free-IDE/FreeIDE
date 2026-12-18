#!/usr/bin/env bash
set -euo pipefail

# CI can use the unpacked release without modifying the runner's profile.
version=0.8.0
case "$1" in
    linux)   package=linux-x86_64.tar.gz; digest=498ff187b05e742dfb24e10e152c734fcd33052f4b8fec0d5e0c7b680631e9c2 ;;
    macos)   package=macos-arm64.tar.gz; digest=84ef20eb9cba99c543f512386550b7a1173a585f5538bf03b259b9e8438f74f5 ;;
    windows) package=windows-x86_64.zip; digest=0ad96b22f3f6b10c1c1b16cb9f70d82dabf5454e53e20eec53616756f3cafa43 ;;
    *) echo "Unsupported SDK target: $1" >&2; exit 1 ;;
esac

archive="huxerui-sdk-$version-$package"
temp="$RUNNER_TEMP"
if [[ "$1" == windows ]]; then
    temp=$(cygpath -u "$temp")
fi
dir=$(mktemp -d "$temp/huxerui.XXXXXXXX")
curl --fail --location --retry 3 --retry-delay 5 \
    "https://github.com/HuxerUI/HuxerUI/releases/download/v$version/$archive" \
    --output "$dir/$archive"
if [[ "$1" == macos ]]; then
    (cd "$dir" && echo "$digest  $archive" | shasum -a 256 -c -)
else
    (cd "$dir" && echo "$digest  $archive" | sha256sum -c -)
fi
mkdir "$dir/sdk"
if [[ "$1" == windows ]]; then
    python -m zipfile -e "$(cygpath -m "$dir/$archive")" "$(cygpath -m "$dir/sdk")"
else
    tar -xzf "$dir/$archive" -C "$dir/sdk"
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
test -f "$sdk/include/huxerui/huxerui.h"
cli="$sdk/bin/huxerui"
if [[ "$1" == windows ]]; then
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
