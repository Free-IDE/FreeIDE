<p align="center">
  <img src="platform/web/favicon.svg" width="72" alt="">
</p>
<h1 align="center">FreeIDE</h1>
<p align="center"><strong>An open-source, cross-platform code editor</strong><br>
Read code, run tests and review changes in one workspace.</p>
<p align="center">
  <a href="https://github.com/Free-IDE/FreeIDE/releases/latest"><strong>Download FreeIDE</strong></a> ·
  <a href="docs/user-guide.md">Documentation</a> ·
  <a href="docs/plugins.md">Plugins</a> ·
  <a href="README.zh-CN.md">简体中文</a>
</p>

![FreeIDE workspace with a project tree, a C++ outline and a breadcrumb showing the current function](docs/images/workspace-en.png)

## From the project tree to a single line

FreeIDE puts the project tree and the current file’s outline in one sidebar. As you read through a long function, the breadcrumb below the editor keeps its name and enclosing namespace in view, even when the declaration is several screens away.

**Large files** · Syntax highlighting prioritizes the lines on screen. After a jump deep into a file, FreeIDE colors the visible code first, then uses earlier lines to refine details such as multiline comments and strings.

**Split editors and a built-in terminal** · On desktop, an interface and its implementation can sit side by side, with a project shell just below. Builds and tests keep running when the terminal panel is hidden.

## From a local edit to a commit

FreeIDE highlights what changed since the last save, even for a single text file outside a repository.

The [Git plugin](https://github.com/Free-IDE/Plugin-Git) brings working tree changes, staged edits and past commits into the same tab strip as the source. Diffs appear side by side or in a unified view. The sidebar shows branch history as a commit graph, with controls for staging, committing and pushing changes.

![FreeIDE’s split Git diff with lines connecting corresponding changes across two revisions](docs/images/git-diff-en.png)

## A workspace that adapts to your project

FreeIDE includes Maple Mono and eight themes. Interface scale and code size are independent, and both shortcuts and syntax rules are customizable. Native plugins extend the workspace with [file icons](https://github.com/Free-IDE/Plugin-MaterFileIcon), commands, panels and file handlers.

FreeIDE targets Windows, macOS, Linux, Android and iOS. The screenshots show a Linux ARM64 development build with optional plugins. Features vary by platform and [release](https://github.com/Free-IDE/FreeIDE/releases). Native plugin support on Linux is experimental.

---

Built with [HuxerUI](https://github.com/HuxerUI/HuxerUI) and [Lib-CodeEditor](https://github.com/HuxerUI/Lib-CodeEditor). Licensed under [MIT](LICENSE).

[Build from source](docs/build.md) · [Plugin development](docs/plugins.md#develop-a-plugin) · [Issues](https://github.com/Free-IDE/FreeIDE/issues) · [Third-party notices](THIRD_PARTY_NOTICES)
