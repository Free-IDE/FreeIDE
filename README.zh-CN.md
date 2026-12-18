<p align="center">
  <img src="platform/web/favicon.svg" width="72" alt="">
</p>
<h1 align="center">FreeIDE</h1>
<p align="center">一款开源代码编辑器，在同一个窗口里浏览项目、编辑大文件、审查代码变更。</p>
<p align="center">
  <a href="https://github.com/Free-IDE/FreeIDE/releases/latest"><strong>下载 FreeIDE</strong></a> ·
  <a href="docs/user-guide.md">使用指南</a> ·
  <a href="docs/plugins.md">插件</a> ·
  <a href="docs/build.md">源码构建</a> ·
  <a href="README.md">English</a>
</p>

![Linux 上的 FreeIDE，左侧显示 Orbit 项目和 C++ 大纲，底部面包屑定位到 advance()](docs/images/workspace-zh.png)

## 选择版本

**[下载发行版](https://github.com/Free-IDE/FreeIDE/releases/latest)**，按系统和处理器架构选择 Windows、macOS、Linux 或 Android 安装包。iOS 安装包需要自行签名。

**[从源码构建](docs/build.md)**，体验图中的功能。截图来自 Linux ARM64 上的 `main` 分支，安装了[文件图标插件](https://github.com/Free-IDE/Plugin-MaterFileIcon)和 [Git 插件](https://github.com/Free-IDE/Plugin-Git)。已发布的 v0.1.0 早于这套插件和界面更新。

## 打开一个项目试试

1. **定位函数。** 选择「打开文件夹…」，打开一份源码，点击左下角「大纲」中的函数名。底部面包屑会显示当前文件和光标所在的函数。
2. **检查修改。** 改一行代码，点击「与上次保存的版本比较」，用上下箭头逐处查看差异。普通文件也能用，无需初始化 Git 仓库。
3. **运行测试。** 在桌面端点击「终端 → 新建终端」。选中本地项目后，新终端会从项目目录启动。收起面板，终端会话仍会保留。

按 <kbd>Ctrl</kbd> + <kbd>Shift</kbd> + <kbd>P</kbd> 打开命令面板，输入中文关键词查找命令和快捷键。macOS 上使用 <kbd>⌘</kbd> + <kbd>Shift</kbd> + <kbd>P</kbd>。

## 提交前，先看清哪些改动会被提交

图中只有 `config.json` 已暂存。点击工作区的 `orbit.cpp`，[Git 插件](https://github.com/Free-IDE/Plugin-Git)会在编辑器标签页里左右对比暂存区和磁盘上的文件。你可以切换到统一视图，也可以打开「提交图」查看历史版本。

![Git 面板中 config.json 已暂存，左右编辑器显示 orbit.cpp 尚未暂存的两处修改](docs/images/git-diff-zh.png)

Linux 版本默认关闭实验性插件支持。构建时先[启用插件支持](docs/build.md#enable-linux-plugins)，再[安装与当前平台和 SDK 匹配的插件包](docs/plugins.md#install-a-bundle)。原生插件拥有当前账户的权限，请只安装可信来源的插件。

## 继续探索

| 想做什么 | 从这里开始 |
| --- | --- |
| 设置字体、主题、快捷键或语法高亮 | [编辑器设置](docs/user-guide.md#settings-and-shortcuts) |
| 了解 Linux 大文件读取方式和编译选项 | [Linux 构建指南](docs/build.md#check-large-file-performance) |
| 开发侧栏面板、命令或文件处理器 | [插件开发](docs/plugins.md#develop-a-plugin) |
| 反馈问题 | [提交 Issue](https://github.com/Free-IDE/FreeIDE/issues/new)，附上系统、版本和复现步骤 |

FreeIDE 基于 [HuxerUI](https://github.com/HuxerUI/HuxerUI) 和 [Lib-CodeEditor](https://github.com/HuxerUI/Lib-CodeEditor) 构建。 [MIT 许可证](LICENSE) · [第三方声明](THIRD_PARTY_NOTICES)
