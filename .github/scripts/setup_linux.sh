#!/usr/bin/env bash
set -euo pipefail

packages=(clang-19 cmake ninja-build pkg-config ca-certificates curl
          libgtk-4-dev libepoxy-dev libsoup-3.0-dev libpango1.0-dev
          libfontconfig-dev libssl-dev zlib1g-dev)
case "${1:-}" in
    test)    packages+=(libwebkitgtk-6.0-dev xvfb xauth) ;;
    package) packages+=(libwebkitgtk-6.0-dev binutils dpkg-dev rpm file
                        squashfs-tools desktop-file-utils libfuse2t64) ;;
    html)    packages+=(libxml2-dev) ;;
    plugin)  ;;
    *) echo "Expected test, package, html or plugin" >&2; exit 2 ;;
esac

sudo apt-get -o Acquire::Retries=3 update
sudo apt-get -o Acquire::Retries=3 install --no-install-recommends -y "${packages[@]}"
printf '%s\n' 'CC=clang-19' 'CXX=clang++-19' >> "$GITHUB_ENV"
