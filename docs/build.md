# Build FreeIDE

[FreeIDE](../README.md) · [User guide](user-guide.md) · [Plugin development](plugins.md)

The `FreeIDE` CMake target in the repository root builds the app with HuxerUI 0.8.0. Use CMake 3.24 or later. Clone the editor submodule with the app.

```sh
git clone --recurse-submodules https://github.com/Free-IDE/FreeIDE.git
cd FreeIDE
```

For an existing checkout, run `git submodule update --init --recursive`.

## Linux development

On Ubuntu 24.04 (ARM64 or x86-64), install the native tools and libraries, then extract the matching [HuxerUI 0.8.0 SDK](https://github.com/HuxerUI/HuxerUI/releases/tag/v0.8.0). Set `HUXERUI_HOME` to the directory containing `bin`, `include` and `lib`. The first configure needs network access for the pinned dependencies.

```sh
sudo apt-get update
sudo apt-get install build-essential cmake ninja-build pkg-config git libgtk-4-dev \
  libepoxy-dev libsoup-3.0-dev libpango1.0-dev libfontconfig-dev libssl-dev libgles2
export HUXERUI_HOME="$HOME/.local/share/HuxerUI"
"$HUXERUI_HOME/bin/huxerui" doctor linux --operation build
cmake -S . -B build/linux -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_FLAGS_RELEASE="-O2 -DNDEBUG" -DCMAKE_C_FLAGS_RELEASE="-O2 -DNDEBUG" \
  -DFREEIDE_BUILD_TESTS=ON
cmake --build build/linux --parallel 2
ctest --test-dir build/linux --output-on-failure
./build/linux/FreeIDE
```

Use `xvfb-run -a ctest --test-dir build/linux --output-on-failure` with Xvfb and xauth on a headless machine.

### Enable Linux plugins

To try the Git and icon plugins, configure a separate build with the **shared** HuxerUI 0.8.0 SDK. Linux plugin hosting is experimental and off by default. Run these commands after setting `HUXERUI_HOME` above.

```sh
cmake -S . -B build/plugins -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DFREEIDE_ENABLE_DESKTOP_PLUGINS=ON
cmake --build build/plugins --parallel 2 --target FreeIDE FreeIDE-plugin-sdk
export FREEIDE_PLUGIN_SDK="$PWD/build/plugins/plugin-sdk/FreeIDE/Release"
./build/plugins/FreeIDE
```

Use the exported SDK to [build and install a plugin](plugins.md). In a Linux container that blocks loading plugins via `/proc/self/fd`, add `-DFREEIDE_PLUGIN_FD_FALLBACK=ON` to the configure command.

### Check large-file performance

On Linux, local files of at least 1 MiB use a private memory-backed mapping when available. FreeIDE reads and validates the source once before opening the editor, keeping the original revision independent of external overwrites. Unavailable mappings fall back to buffered input. Editing, undo checks and regular saves share immutable document pages. Explicit comparisons and plugin previews can still request the full text.

For large-file measurements, check the compiler flags with `ninja -C build/linux -t commands FreeIDE`. A reused CMake cache may retain `-O0` even in Release. Configure a fresh Release directory or clear cached overrides with `cmake -S . -B build/linux -U CMAKE_C_FLAGS_RELEASE -U CMAKE_CXX_FLAGS_RELEASE` and rebuild.

## Run on macOS and Android

Run these commands from the repository root. The Android example selects Java 17 on macOS. The Android application ID is `com.xiaoa.freeide`.

```sh
huxerui run macos --config debug
huxerui run android --config debug --abi arm64-v8a --java-home "$(/usr/libexec/java_home -v 17)"
```

## Build from a separate app directory

Copy the repository root as the app source root, keeping its platform directories, resources, and plugin SDK sources together. Include the repository's [LICENSE](../LICENSE) and [THIRD_PARTY_NOTICES](../THIRD_PARTY_NOTICES) at the new app root for Linux DEB/RPM packages.

| Dependency | Default in this repository | Use a local checkout | Fetch the pinned source |
| --- | --- | --- | --- |
| Lib-CodeEditor | `third_party/Lib-CodeEditor` submodule | `FOLIO_CODEEDITOR_SOURCE_DIR` | `FOLIO_FETCH_CODEEDITOR=ON` |

A nonempty CMake cache value takes precedence over the environment variable of the same name. An explicit checkout takes precedence over fetching. Use absolute paths for external checkouts. CodeEditor now includes its editing core. CMake fetches SweetLine 2.0 at `31a5fe3f8411aada3324d1388312b1581d284ac9`, matching the CodeEditor preview. If you previously set `FETCHCONTENT_SOURCE_DIR_FREEIDE_SWEETLINE`, update that checkout or clear the override before configuring.

For example, configure and build the extracted app on Linux with an installed HuxerUI SDK. Use the SDK's supported compiler and Linux system development dependencies, including GTK 4.14 or later.

```sh
CC=clang-19 CXX=clang++-19 cmake -S /path/to/freeide-app -B /path/to/build -G Ninja \
  -DHUXERUI_HOME=/path/to/huxerui-sdk \
  -DFOLIO_FETCH_CODEEDITOR=ON
cmake --build /path/to/build --target FreeIDE
```

When using `huxerui` to build or package, export the same values in the invoking shell so library graph discovery and the native build use the same editor choices. Start with clean build directories if they contain different explicit CMake overrides. This applies to Android's Gradle build and iOS's Xcode build. For example, run this from the extracted app root with the Android SDK and NDK configured.

```sh
FOLIO_FETCH_CODEEDITOR=ON \
  huxerui build android --sdk "$HUXERUI_HOME" --abi arm64-v8a --config release
```

The Lib-CodeEditor fetch uses upstream commit `8aaabc3a4880b8e6b7f51c48d4a0b68b5e24c6bf`, matching the repository's submodule.
