<p align="center">
  <img src="platform/web/favicon.svg" width="72" alt="">
</p>
<h1 align="center">FreeIDE</h1>
<p align="center"><strong>一款开源、跨平台的代码编辑器</strong><br>
在同一个工作区里阅读源码、运行测试、审查变更。</p>
<p align="center">
  <a href="https://github.com/Free-IDE/FreeIDE/releases/latest"><strong>下载 FreeIDE</strong></a> ·
  <a href="docs/user-guide.md">文档</a> ·
  <a href="docs/plugins.md">插件</a> ·
  <a href="README.md">English</a>
</p>

![FreeIDE 的项目工作区，左侧是文件树和代码大纲，底部显示光标所在的函数](docs/images/workspace-zh.png)

## 从整个项目到一行代码

文件树展示项目结构，紧挨着的大纲列出当前文件中的类型和函数。即使函数声明已经滚出屏幕，编辑器底部的面包屑仍会显示光标所在的命名空间和函数。

**大文件阅读**　语法高亮优先处理屏幕上可见的代码。跳到长文件深处时，FreeIDE 先为眼前的代码着色，再根据上文补全跨行注释、字符串等细节。

**分屏与终端**　桌面上，接口和实现可以并排阅读，项目终端就在编辑区下方。收起终端后，正在运行的构建和测试仍会继续。

## 从一次修改到一次提交

即使是一份独立的文本文件，FreeIDE 也能在原文中标出自上次保存以来的增删和修改。

[Git 插件](https://github.com/Free-IDE/Plugin-Git)把对比范围扩展到工作区、暂存区和提交历史。差异与源码共用编辑器标签栏，支持左右对照和统一视图。侧栏用提交图展示分支历史，也提供暂存、提交和推送功能。

![FreeIDE 的 Git 双栏对比，连线标出两个版本中相互对应的修改](docs/images/git-diff-zh.png)

## 可扩展的工作区

FreeIDE 内置 Maple Mono 字体和八套主题。界面缩放和代码字号可独立调整，快捷键和语法规则也能自定义。原生插件可以为工作区添加[文件图标](https://github.com/Free-IDE/Plugin-MaterFileIcon)、命令、侧栏面板和文件处理器。

FreeIDE 面向 Windows、macOS、Linux、Android 和 iOS。上图展示 Linux ARM64 开发版及可选插件。各平台和[发行版本](https://github.com/Free-IDE/FreeIDE/releases)的功能有所不同，Linux 原生插件支持仍处于实验阶段。

---

基于 [HuxerUI](https://github.com/HuxerUI/HuxerUI) 和 [Lib-CodeEditor](https://github.com/HuxerUI/Lib-CodeEditor) 构建，采用 [MIT 许可证](LICENSE)。

[源码构建](docs/build.md) · [插件开发](docs/plugins.md#develop-a-plugin) · [问题反馈](https://github.com/Free-IDE/FreeIDE/issues) · [第三方声明](THIRD_PARTY_NOTICES)
