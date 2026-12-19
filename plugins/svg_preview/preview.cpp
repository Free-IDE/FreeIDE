#include "model.h"
#include <freeide_editor_provider.h>
#include <huxerui/huxerui.h>
#include <algorithm>
#include <chrono>
#include <cstdlib>

namespace svg_preview {
namespace {
using namespace huxerui;
using namespace std::chrono_literals;
using namespace freeide::plugins;

struct FrameData {
  std::uint64_t revision;
  Scene scene;
  Bitmap image;
};

std::shared_ptr<FrameData> Prepare(std::shared_ptr<const std::string> source, std::uint64_t revision) {
  auto result = std::make_shared<FrameData>();
  result->revision = revision;
  try {
    result->scene = Render(*source);
  } catch (const std::exception&) {
    result->scene.error = "xml";
  }
  return result;
}

const char* ErrorText(std::string_view error, bool zh) {
  if (error == "limit") return zh ? "文件超过 4 MiB 或节点过多" : "File exceeds 4 MiB or is too complex";
  if (error == "external") return zh ? "不支持外部图片、脚本、嵌入页面或 DTD" : "Images, scripts, foreignObject and DTD are unsupported";
  if (error == "size") return zh ? "请检查图片尺寸和 viewBox" : "Check the dimensions and viewBox";
  return zh ? "无法解析 SVG，请检查源码" : "Cannot parse SVG. Check the source.";
}

View Inspector(std::shared_ptr<FrameData> data, bool zh) {
  const auto edits = UseEnvironment<PreviewEdits>();
  const auto selected = UseState(std::size_t{0});
  const auto stroke = UseState(false);
  const auto input = UseState(TextEditingValue{});
  const auto warning = UseState(std::string{});
  const auto& theme = UseTheme();
  const auto& colors = theme.colors;
  const auto& nodes = data->scene.nodes;
  const auto index = std::min(selected.Get(), nodes.size()-1);
  const auto& node = nodes[index];
  const auto& paint = stroke.Get() ? node.stroke : node.fill;
  Lifecycle([input, warning, value = paint ? paint->value : std::string{}] {
    input = TextEditingValue::FromText(value);
    warning = std::string{};
  }, index, stroke.Get(), data->revision);

  const auto apply = [edits, data, index, outline = stroke.Get(), warning, zh](std::string color) {
    const auto change = Recolor(data->scene.nodes[index], outline, std::move(color));
    if (!change) {
      warning = std::string(zh ? "请输入 #RGB 或 #RRGGBB" : "Enter #RGB or #RRGGBB");
    } else if (!edits.replace || !(*edits.replace)(data->revision, change->offset, change->length, change->text)) {
      warning = std::string(zh ? "文档已变化或暂不可编辑，请重试" : "Document changed or busy. Try again.");
    } else {
      warning = std::string{};
    }
  };
  constexpr std::size_t page = 32;
  const auto first = index / page * page;
  Views entries;
  for (auto i = first; i < std::min(nodes.size(), first + page); ++i) {
    const auto& item = nodes[i];
    entries.Add(Row{
        Text(item.label, TextRole::Label).LineLimit(1).Overflow(TextOverflow::Ellipsis).With(Grow()),
        Text(item.fill ? item.fill->value : "—", TextRole::Label).LineLimit(1)
            .Overflow(TextOverflow::Ellipsis).With(Frame{.max_width = 100.0F}, Foreground(colors.on_surface_variant))
    }.OnClick([selected, i] { selected = i; })
     .With(Padding(EdgeInsets::Symmetric(8.0F, 4.0F)), CornerRadius(5.0F), Focusable{},
           Background(i == index ? colors.surface_container_high : colors.surface), theme.interactions.indication)
     .Key("svg-node-" + std::to_string(i)));
  }
  Views swatches;
  for (const auto* hex : {"#20242D", "#FFFFFF", "#E05659", "#F4AC46", "#4E8879", "#3184EC", "#9761CE"}) {
    const auto color = Color::Rgba32((std::strtoul(hex+1, nullptr, 16) << 8) | 255);
    swatches.Add(Row{}.OnClick([apply, hex] { apply(hex); })
        .With(Frame{.height = 25.0F}, Grow(), Background(color), CornerRadius(5.0F), Focusable{},
              Border{paint && paint->value == hex ? colors.primary : colors.outline, 1.0F}, Tooltip(hex))
        .Key(std::string("svg-color-") + hex));
  }
  return Column{
    Divider(),
    Row{
      Text((zh ? "节点  " : "Nodes  ") + std::to_string(index+1) + " / " + std::to_string(nodes.size()),
          TextRole::Label).With(Grow()),
      first > 0 ? View(Button("‹").OnClick([selected, first] { selected = first - page; })) : View{},
      first + page < nodes.size() ? View(Button("›").OnClick([selected, first] { selected = first + page; })) : View{},
    }.With(CrossAlign(CrossAxisAlignment::Center)),
    ScrollView(Column{std::move(entries)}.With(CrossAlign(CrossAxisAlignment::Stretch)))
        .With(ScrollBar(), Frame{.height = 104.0F}).Key(first),
    Row{
      Button(zh ? "填充" : "Fill").OnClick([stroke] { stroke = false; }).With(Enabled(stroke.Get())).Key("svg-fill"),
      Button(zh ? "描边" : "Stroke").OnClick([stroke] { stroke = true; }).With(Enabled(!stroke.Get())).Key("svg-stroke"),
      Text(node.label, TextRole::Label).LineLimit(1).Overflow(TextOverflow::Ellipsis).With(Grow()),
    }.With(Spacing(6.0F), CrossAlign(CrossAxisAlignment::Center)),
    Row{std::move(swatches)}.With(Spacing(6.0F)),
    Row{
      TextField(input).Label(!paint ? (zh ? "默认 / 继承" : "Default / inherited") : (stroke.Get() ? "stroke" : "fill"))
          .OnChanged([input](const TextEditingValue& next) { input = next; })
          .Variant(TextFieldVariant::Outlined).With(Grow()).Key("svg-value"),
      Button(zh ? "应用" : "Apply").OnClick([input, apply] { if (!input->composition) apply(input->text); }).Key("svg-apply"),
      Button(zh ? "无色" : "None").OnClick([apply] { apply("none"); }).Key("svg-none"),
    }.With(Spacing(6.0F), CrossAlign(CrossAxisAlignment::Center)),
    warning->empty() ? View{} : View(Text(warning.Get(), TextRole::Label).With(Foreground(colors.error))),
  }.With(Spacing(6.0F), Padding(10.0F), CrossAlign(CrossAxisAlignment::Stretch));
}

View Document(EditorPreview snapshot) {
  const auto data = UseState(std::shared_ptr<FrameData>{});
  const auto edit = UseState(false);
  const auto tasks = UseTaskScope();
  const auto edits = UseEnvironment<PreviewEdits>();
  const bool zh = UseEnvironment<Locale>().LanguageTag().starts_with("zh");
  const auto& colors = UseTheme().colors;
  Lifecycle([tasks, data, text = snapshot.text, revision = snapshot.revision] {
    auto job = tasks.Launch([data, text, revision]() -> Task<void> {
      co_await Delay(120ms);
      auto frame = co_await RunWorker(Prepare, text, revision);
      auto& scene = frame->scene;
      if (scene.error.empty()) frame->image = Bitmap::FromRgba8(scene.width, scene.height, std::move(scene.pixels));
      data = std::move(frame);
    });
    return [job] { job.Cancel(); };
  }, snapshot.revision);
  const auto frame = data.Get();
  if (!frame) return ProgressBar();
  if (!frame->scene.error.empty())
    return Text(ErrorText(frame->scene.error, zh)).With(Foreground(colors.error), Padding(16.0F));
  const auto& nodes = frame->scene.nodes;
  return Column{
    Row{
      Text(snapshot.filename, TextRole::Label).LineLimit(1).Overflow(TextOverflow::Ellipsis).With(Grow()),
      Button(edit.Get() ? (zh ? "返回预览" : "Preview") : (zh ? "编辑节点" : "Edit nodes"))
          .OnClick([edit] { edit = !edit.Get(); }).With(Enabled(edits.replace && !nodes.empty())).Key("svg-mode"),
    }.With(Spacing(8.0F), Padding(EdgeInsets::Symmetric(10.0F, 4.0F)), CrossAlign(CrossAxisAlignment::Center)),
    Divider(),
    Image(frame->image).Fit(ImageFit::Contain).With(Grow(), Padding(12.0F)).Key("svg-image"),
    edit.Get() && !nodes.empty() ? View(Scope(Inspector, frame, zh).With(Enabled(frame->revision == snapshot.revision))) : View{},
  }.With(Grow(), CrossAlign(CrossAxisAlignment::Stretch), ClipChildren());
}
} // namespace

huxerui::View Preview() {
  return Scope([]() -> View {
    const auto snapshot = UseEnvironment<EditorPreview>();
    if (!snapshot.text) return {};
    return Scope(Document, snapshot).Key(snapshot.document_id);
  });
}
} // namespace svg_preview
