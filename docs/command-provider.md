# OmniFile 命令接口 v1

桌面端宿主注册 `freeide.commands`，契约是 `freeide.command-provider` v1。
使用匹配的 OmniFile SDK 导出的 `freeide_command.h` 和 HuxerUI 公共头。
不需要引用工作台、编辑器实现或任何具体插件。此扩展点与 `EditorExtension` v4 独立。
未注册此扩展点的旧宿主可能拒绝整个包，不能靠产品版本号推断支持情况。

## 声明

下面是放入包清单 `extensions` 数组的一条记录，不是完整安装包：

```json
{
  "point": "freeide.commands",
  "metadata": {
    "id": "inspect-file",
    "title": "Inspect file",
    "shortcut": "Control+Shift+J",
    "titleZh": "查看文件信息",
    "target": "file",
    "placements": ["palette", "tree.context", "tab.context", "menu.file"]
  }
}
```

- `id` 在同一个包的命令中唯一，长度 1 至 128 字节，以小写英文字母或数字开头，其余还可使用点、下划线和短横线。宿主生成 `包名:本地ID`，不要在本地 ID 中重复写包名。
- `title` 必填，`titleZh` 可选；两者均为单行非空文本，最多 128 个 UTF-8 字节。中文环境缺少译名时使用 `title`。
- 每条命令声明必须在 `HPK_EXPORT_PLUGIN` 中按清单顺序提供一个 `BindExtension<CommandProvider, 实现类>(Commands)` 工厂项。多个命令可复用同一实现，但不能省略对应工厂项。
- `placements` 是 1 至 6 个不重复的入口名。多个入口指向同一条命令，不要按入口重复声明同一 ID。未知位置、重复位置及不匹配的目标会在包校验时拒绝。

| 入口 | `CommandOrigin` | 目标 |
|---|---|---|
| `palette` | `Palette` | 原窗口或打开命令面板时的活动项目文件 |
| `menu.file` | `FileMenu` | 原窗口或菜单打开时的活动项目文件 |
| `top.menu` | `TopMenu` | 桌面左侧的文字菜单，使用 `menu` 和可选的 `menuZh` 分组 |
| `top.button` | `TopButton` | 桌面右侧的图标按钮，使用 `icon` 指定图标 |
| `tree.context` | `Tree` | 仅 `file`，使用实际命中的文件行，无需先打开文件 |
| `tab.context` | `Tab` | 仅 `file`，使用右键点击的桌面标签，不要求它已被选中 |

`target: window` 的 `project` 和 `relative_path` 均为空，即使存在活动文档也不传递它。
`target: file` 仅适用于挂载项目下有有效相对路径的文件。未命名草稿、未解析的恢复记录以及无法确认所属项目的独立文件不匹配。
`request.window_id` 是本次窗口身份；`request.project` 描述所属根，`relative_path` 用 `/` 分隔。
没有本地路径时不可自行拼接路径。文件命令收到的是文件上下文，不是最新的编辑器文本、写权限或永久授权。

## 桌面顶部注册

`menu.file` 继续在「编辑」内显示。下面的命令同时在「工具」和右侧注册，菜单组名最多 64 个 UTF-8 字节。相同显示名称合并为一组。图标可选 `run`、`preview`、`code`、`compare` 或 `settings`。窗口变窄时，隐藏的菜单组与按钮进入「更多」，调用来源和目标保持一致。

```json
{
  "point": "freeide.commands",
  "metadata": {
    "id": "preview",
    "title": "Preview",
    "titleZh": "预览",
    "target": "file",
    "placements": ["top.menu", "top.button"],
    "menu": "Tools",
    "menuZh": "工具",
    "icon": "preview"
  }
}
```

动态包需要启用 PluginKit 的桌面宿主。内置插件可通过 `plugin-sdk/freeide_top_bar.h` 在工作台上层使用 `ProvideEnvironment(TopBar{commands}, App())`，传入当前窗口的不可变 `TopCommand` 列表。每个命令使用唯一 ID，提供菜单名或图标名以及执行回调。更新列表时换用新的共享指针。`run` 和 `preview` 只选择图标，实际行为由注册的回调提供。

## 执行与回收

宿主枚举命令和搜索时只读登记信息，不创建命令实例。这不排除同包其他扩展已被激活。
调用前宿主核对窗口、原始目标、目录代次、包状态与入口。目标失效时不转向别的文件；旧请求无法激活更新后的同名命令。
命令面板在收起后执行。处理器需在 UI 线程快速同步返回；请求只在 `Execute` 调用中有效。
每次调用单独持有实例，调用完成即释放。不要在此契约里启动未受管理的后台工作、保留原生回调或同步等待 UI 线程。

| `CommandOutcome` | 语义 |
|---|---|
| `Completed` | 已完成，可携带状态消息 |
| `Cancelled` | 取消，不显示结果消息 |
| `Unavailable` | 目标或条件不再满足；无自定义消息时使用宿主提示 |
| `Failed` | 操作失败；宿主处理同步异常并提供通用失败提示 |

`message` 是面向用户的简短状态说明，最多 512 个 UTF-8 字节，不带控制字符；无效消息会被丢弃。不要包含凭据、原文或调试堆栈。
原生插件与宿主在同一进程运行，接口范围不构成安全沙箱。v1 不提供后台任务生命周期或任意菜单重排。

## 快捷键建议

`shortcut` 是可选元数据，必须同时声明 `palette`。它是打开相同命令的快捷方式，
请求仍使用 `CommandOrigin::Palette`，不改变 v1 的虚表或请求结构。旧版宿主可能忽略此字段。
使用单个组合，如 `Control+Shift+J`。只接受 `Control` 或 `Meta` 之一，可附加 `Shift`；
字母用大写。不能使用纯文本按键、Alt、逗号分隔的多个组合、`none`、系统保留键、
选择与剪贴板键或 Z、Y、R 编辑键。无效声明会导致包校验失败。

建议键仅在源码编辑器获得焦点且没有输入法组字时生效。宿主内置和用户有效绑定优先；
多个已启用命令建议同一组合时全部让出该组合，不能靠安装顺序争用。冲突只影响快捷键，
不移除命令入口。停用插件会释放建议键，不修改用户的快捷键配置。

## 验证

在启用 `FREEIDE_ENABLE_DESKTOP_PLUGINS` 的 Linux 测试构建中运行 `folio.desktop_plugins`。
该测试使用原生夹具验证清单拒绝、工厂按需创建、窗口目标不带项目、文件树与命令面板分别命中不同文件、停止后的旧调用失效。
无窗口测试不能代替桌面标签右键的实机验证。
