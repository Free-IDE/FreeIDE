# Everforest for OmniFile

Install the matching `Everforest.hpk` by dragging it into OmniFile and confirming installation. Open **Settings → Appearance** and select **Everforest Light** or **Everforest Dark**. The two presets are selected manually.

Both palettes adapt [sainnhe/everforest](https://github.com/sainnhe/everforest) Medium. Light uses ivory paper and slate text. Dark pairs a blue-grey background with warm sand text and sage accents. The light accent and secondary text colors are adjusted for readability. The plugin supplies the twelve OmniFile interface and editor surface colors. Syntax tokens follow the host's light and dark highlighting rules.

## Build

From the repository root, set `HUXERUI_HOME` and `FREEIDE_PLUGIN_SDK` to the matching HuxerUI and OmniFile SDK directories. Use the same compiler and configuration as the host.

```sh
cmake -S plugins/everforest -B build/everforest -G Ninja -DCMAKE_BUILD_TYPE=Release -DFREEIDE_PLUGIN_SDK="$FREEIDE_PLUGIN_SDK"
cmake --build build/everforest --target everforest-package
"$FREEIDE_PLUGIN_SDK/hpk" bundle build/everforest/packages/everforest/Release --output build/everforest/Everforest.hpk
```

The [Everforest MIT license](LICENSE-Everforest.txt) is included as a raw HuxerUI resource in the bundle.
