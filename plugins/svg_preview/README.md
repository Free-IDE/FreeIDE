# SVG for OmniFile

Preview a local SVG alongside its source and recolor individual shapes. Open [sample.svg](sample.svg), choose **SVG** on the toolbar or in the command palette, then select **Edit nodes**.

- Choose a node by element name and ID or document order. The list shows the local fill. Use the arrows to page through large drawings.
- Choose **Fill** or **Stroke**. Select a swatch, choose **None**, or enter `#RGB` or `#RRGGBB` and select **Apply**.
- Return to **Preview** for a larger view. Use the source editor's Undo and Save to undo changes and write the file.

The plugin reads the current UTF-8 editor buffer, including unsaved changes. It edits one attribute or a simple inline style at a time. The rest of the source keeps its original formatting. A missing property is added to the selected element. Stylesheet rules, inherited paint, gradients and transforms may affect the result. The controls show the local declaration, not the computed color.

Static SVG only. The renderer uses LunaSVG and PlutoVG. The plugin rejects DTDs, scripts, images and foreignObject, disables external resources and limits input to 4 MiB, 12,000 elements and 80 levels. Previews fit a 1024-pixel raster. Text and advanced CSS may differ from a browser.

## Build and test

Use a matching [OmniFile SDK](../../docs/build.md) with `PreviewEdits`, HuxerUI 0.8, CMake 3.24+, Git, a C++20 compiler and Expat development files. CMake fetches the pinned LunaSVG revision and its PlutoVG submodule. Set `HUXERUI_HOME` and `FREEIDE_PLUGIN_SDK` to the SDK directories and run from the repository root.

```sh
cmake -S plugins/svg_preview -B build/svg -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/svg --target omnifile-svg-package svg_tests
ctest --test-dir build/svg --output-on-failure
"$FREEIDE_PLUGIN_SDK/hpk" bundle build/svg/packages/omnifile-svg/Release --output build/svg/OmniFile-SVG.hpk
```

[Install the bundle](../../docs/plugins.md#install-a-bundle) on a matching desktop host. The Linux host test suite accepts `-DOMNIFILE_SVG_TEST_PACKAGE="$PWD/build/svg/packages/omnifile-svg/Release"` to run `folio.svg_provider` against this package.
