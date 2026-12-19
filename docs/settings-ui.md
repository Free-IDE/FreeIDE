# OmniFile 设置组件 SDK

`freeide_settings_ui.h` 是可选的 C++20 头文件，命名空间为
`freeide::plugins::settings`。它只依赖公开的 HuxerUI SDK。现有设置页继续使用
`freeide.settings-pages` 和 `SettingsPage` v1；无需新增清单字段或重写已有视图。
控件遵守当前宿主主题，不需要访问 OmniFile 的内部设置存储或资源头。

## 接入

在 `SettingsPage::Content()` 中返回一个 `Scope`，在它的组合回调里读取主题和状态。
以下例子只展示组件组合和回调时机，应用值保存在当前页状态中，不会写入磁盘。

```cpp
#include <freeide_settings_ui.h>

namespace ui = freeide::plugins::settings;

huxerui::View PreferencesBody() {
  using namespace huxerui;
  return Scope([] {
    const auto enabled = UseState(true);
    const auto size = UseState(14);
    const auto style = UseState(std::size_t{0});
    const auto draft = UseState(TextEditingValue{});
    const auto applied = UseState(std::string{});
    Views controls;
    controls.Add(ui::Toggle("example-enabled", "Enabled", enabled.Get(),
                            [enabled](bool value) { enabled = value; }));
    controls.Add(ui::Segments("example-style", {"Compact", "Regular"}, style.Get(),
                              [style](std::size_t value) { style = value; }));
    controls.Add(ui::IntegerSlider("example-size", "Size", size.Get(), {10, 32},
                                   [size](int value) { size = value; }, " px"));
    controls.Add(ui::TextInput("example-name", "Name", "Display name", draft));
    controls.Add(ui::SettingRow(Text(applied.Get()), ui::ApplyText("Apply", draft,
        [](const std::string& text) { return !text.empty() && text.size() <= 128; },
        [applied](std::string text) { applied = std::move(text); })));
    return ui::Section("Preferences", UseTheme(), std::move(controls));
  });
}
```

## 行为约定

| 组件 | 输入与时机 |
|---|---|
| `Heading`、`Section` | 使用主题字体和二级标题语义。分组接收 `Views`，不自行创建外层滚动区域。 |
| `SettingRow` | 默认左侧标签占用剩余宽度。小屏、长名称或大字号可传入 `stacked=true`，改为上下布局。 |
| `Toggle` | 受控开关；切换时回调收到建议值，调用方决定是否接受。 |
| `Segments` | 短选项组，回调参数为从 0 开始的下标。标签非空，选中下标必须有效；持久化时使用稳定业务值，而非翻译后的文字。 |
| `IntegerSlider` | 提供递增的整数范围和正步长，默认步长 1。拖动只更新当前读数，提交新值才调用回调，取消或卸载丢弃临时值。键盘调节沿用 HuxerUI 的逐次提交行为。 |
| `TextInput` | 调用方持有整个 `State<TextEditingValue>`，包括光标和输入法组合状态。编辑只改草稿，不自动提交。 |
| `ApplyText` | 与输入框共用草稿。组字中或校验失败时禁用；点击时再次校验。校验器要快速、无副作用；空校验器表示不附加业务校验。 |

同一容器内的控件 ID 应唯一且稳定，不因语言、排序、当前数值而变化。不要在每次重组时用存储值重新初始化草稿。
需要持久化时，在提交回调里使用插件自己的配置服务，写入成功后更新已应用值，失败时保留旧值和可重试草稿。
控件不假定所有插件自动保存，也不代管离页确认。需要跨页面保留的草稿应放在存活时间更长的插件模型中。
暂未提供声明式字段注册、工作区配置覆盖、逐字段索引或通用异步保存事务。

## 验证

`folio.appearance` 覆盖内置缩放、终端、状态栏、中文搜索和显式字体应用。
`folio.desktop_plugins` 通过真实原生设置页验证空值、输入法组字、有效草稿、显式应用、校验失败和卸载。
独立构建使用导出 SDK 和匹配的 HuxerUI 公共头，不添加宿主 `src` 目录。
