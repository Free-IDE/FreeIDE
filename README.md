<p align="center">
  <img src="platform/web/favicon.svg" width="72" alt="">
</p>
<h1 align="center">FreeIDE</h1>
<p align="center">An open-source code editor for navigating projects, editing large files and reviewing changes.</p>
<p align="center">
  <a href="https://github.com/Free-IDE/FreeIDE/releases/latest"><strong>Download</strong></a> ·
  <a href="docs/user-guide.md">User guide</a> ·
  <a href="docs/plugins.md">Plugins</a> ·
  <a href="docs/build.md">Build from source</a> ·
  <a href="README.zh-CN.md">简体中文</a>
</p>

![FreeIDE on Linux with the Orbit project, the C++ outline and the breadcrumb for advance()](docs/images/workspace-en.png)

## Get FreeIDE

**[Download a release](https://github.com/Free-IDE/FreeIDE/releases/latest)** for Windows, macOS, Linux or Android. Choose the package for your CPU architecture. The iOS archive requires signing.

**[Build the current editor](docs/build.md)** to try the features shown here. The screenshots use `main` on Linux ARM64 with the [Material File Icon](https://github.com/Free-IDE/Plugin-MaterFileIcon) and [Git](https://github.com/Free-IDE/Plugin-Git) plugins. The v0.1.0 packages predate this setup.

## Try it on a project

1. **Find a function.** Choose **Open folder…** and open a source file. Select a function in **Outline** to jump to it. The breadcrumb at the bottom shows the file and enclosing symbols.
2. **Check an edit.** Change a line and choose **Compare with last save**. Step through the highlights before saving. This works even outside a Git repository.
3. **Run your tests.** Open **Terminal → New Terminal** on desktop. With a local project selected, the shell starts in its directory. Hide the panel to keep the session running.

Press <kbd>Ctrl</kbd> + <kbd>Shift</kbd> + <kbd>P</kbd> on Windows or Linux, or <kbd>⌘</kbd> + <kbd>Shift</kbd> + <kbd>P</kbd> on macOS, to search commands and shortcuts.

## Review a change before committing

The [Git plugin](https://github.com/Free-IDE/Plugin-Git) opens diffs in an editor tab. In this example, only `config.json` is staged. Selecting `orbit.cpp` shows the edits still in the working tree. You can review them side by side, switch to a unified diff, or open the commit graph to explore earlier revisions.

![Git panel with config.json staged and two unstaged changes in orbit.cpp shown side by side](docs/images/git-diff-en.png)

On Linux, [enable plugin support](docs/build.md#enable-linux-plugins) when building FreeIDE. Then [install a matching native bundle](docs/plugins.md#install-a-bundle) from a trusted source.

## Explore further

| I want to… | Start here |
| --- | --- |
| Customize fonts, themes, shortcuts or syntax highlighting | [Editor settings](docs/user-guide.md#settings-and-shortcuts) |
| Open large files on Linux or check build flags | [Linux build guide](docs/build.md#check-large-file-performance) |
| Add a panel, command or file handler | [Plugin development](docs/plugins.md#develop-a-plugin) |
| Report a problem | [Open an issue](https://github.com/Free-IDE/FreeIDE/issues/new) with your platform, version and steps to reproduce |

Built with [HuxerUI](https://github.com/HuxerUI/HuxerUI) and [Lib-CodeEditor](https://github.com/HuxerUI/Lib-CodeEditor). [MIT license](LICENSE) · [Third-party notices](THIRD_PARTY_NOTICES)
