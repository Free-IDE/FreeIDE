# HTML Preview for OmniFile

Open an HTML or HTM file and choose the eye button or **HTML Preview**
in the command palette. The pane follows the editor's UTF-8 snapshot,
including unsaved changes, after 180 ms of inactivity. Use **Refresh**
after changing a linked file on disk.

On Linux, macOS and Windows, OmniFile can register [HuxerUI WebView](https://github.com/HuxerUI/Lib-WebView)
at startup. The host keeps the platform factory alive across plugin unloads.
The plugin supplies a self-contained static page. The preview supports
inline styles, linked CSS and local PNG, JPEG, WebP and GIF images.
Paths resolve below the document directory. Nested CSS imports and
relative URLs inside stylesheets are not bundled. Scripts, form submissions
and external navigation are disabled. The renderer reparses the document
with libxml2, so malformed HTML can differ from a direct browser load.

The basic view displays text, headings and supported local images without
CSS when the host lacks the browser service or cannot read the kernel
overflow IDs required by bubblewrap. This includes some Linux containers.
The preview never changes WebKit sandbox settings.

Documents are limited to 2 MiB. Each update attempts at most 40 local assets
with limits of 4 MiB per file and 8 MiB total. The basic view limits output
to 1,500 blocks. Parsing and local reads run on the UI thread.

## Desktop build

Use a shared HuxerUI 0.8 SDK and the matching OmniFile plugin SDK.
Install libxml2 development files. On Linux also install WebKitGTK 6.0
(2.40 or later). For example, on Ubuntu 24.04 install
`libxml2-dev libwebkitgtk-6.0-dev`.

Add `-DFREEIDE_ENABLE_DESKTOP_PLUGINS=ON -DFREEIDE_ENABLE_WEBVIEW=ON`
to the OmniFile host configuration and build both OmniFile and
OmniFile-plugin-sdk. For offline builds point
`FETCHCONTENT_SOURCE_DIR_FREEIDE_WEBVIEW` at a checkout of
`c14791653131e206246352c3196ef6d920d48224`.

Set `HUXERUI_HOME` and `FREEIDE_PLUGIN_SDK` to the SDK directories.
From this plugin directory, run the following commands.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target freeide-html-preview-package html_page_tests
ctest --test-dir build --output-on-failure
"$FREEIDE_PLUGIN_SDK/hpk" bundle build/packages/freeide-html-preview/Release --output html-preview.hpk
OmniFile plugin install "$PWD/html-preview.hpk" --yes
```

Close the desktop application before installing via the CLI. Include the
PluginKit notice with the package and the MIT license from Lib-WebView
with browser-enabled builds of OmniFile.


Push builds upload separate HPK artifacts for Linux x86-64, Windows x64
and macOS arm64. Windows uses the WebView2 runtime and the static-md
vcpkg build of libxml2. macOS uses the system WebKit and libxml2.
