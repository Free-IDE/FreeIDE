# Native plugins

[OmniFile](../README.md) · [User guide](user-guide.md) · [Build the host and SDK](build.md#enable-linux-plugins)

## Choose a plugin

| Project | What it adds |
| --- | --- |
| [Markdown Preview](../plugins/markdown_preview/README.md) | Read a live preview beside the source, including tables, local images and highlighted code blocks. |
| [Git](https://github.com/Free-IDE/Plugin-Git) | View the commit graph, review diffs, stage files, commit and push. Tested on Linux ARM64. |
| [Material File Icon](https://github.com/Free-IDE/Plugin-MaterFileIcon) | Recognize file types and folders by their icons. |
| [Side panel example](../plugins/side_panel/README.md) | Build a panel that runs inside OmniFile. |

## Install a bundle

**Only install plugins you trust.** Native plugins run inside the editor with your account permissions. Check the target platform, architecture and SDK compatibility before installation. The Git and icon repositories include build instructions.

Open **Settings → Plugins → Install plugin…** and select a native `.hpk` bundle. PluginKit asynchronously inspects the package, selects the current target and presents metadata for approval. Installation binds the approved payload and complete ZIP digests, then reverifies them before commit. The Plugins page reports installation phases and errors.

On desktop builds with PluginKit, close all OmniFile windows before using the CLI. Run the executable from your build directory or put it on your path.

```sh
OmniFile plugin install ./my-plugin.hpk --yes
OmniFile plugin list
```

For a new version of the same plugin, run `OmniFile plugin update ./my-plugin.hpk --yes`, then reopen OmniFile. See the [desktop CLI](user-guide.md#desktop-command-line) for launch options.

## Develop a plugin

OmniFile supports in-process file handlers, icon themes, and side panels on Windows, Android and [opt-in Linux builds](build.md#enable-linux-plugins). Use CMake 3.24 or later. Build the `OmniFile-plugin-sdk` target to publish the headers and ABI stamp for your platform. Android plugin builds also use the shared runtime published by that target and `ANDROID_STL=c++_shared`. See the [standalone `.note` example](../plugins/note/README.md) for a Windows file handler.

Build each platform normally, then use the matching upstream `hpk bundle PACKAGE_DIR... --output my-plugin.hpk` tool. Distribution uses upstream `bundle.json` and `targets/<target>/` payloads directly. See the [native bundle migration guide](multiplatform-fpk.md).

OmniFile no longer accepts legacy `.fpk` packages. Rebuild plugins against the new SDK and distribute native bundles. Historical clients and releases remain unchanged. See the [Material Icon Theme](../plugins/material_icon/README.md) and [side panel](../plugins/side_panel/README.md) examples.

## Further reading

[Command providers](command-provider.md) · [API audit](plugin-api-audit.md) · [Ecosystem plan](ecosystem-plan.md) · [Signing proposal](signing-plan.md) · [Test report](ecosystem-test-report.md)
