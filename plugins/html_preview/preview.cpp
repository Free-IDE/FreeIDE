#include "preview.h"
#include "page.h"

#include <freeide_editor_provider.h>
#include <huxerui/huxerui.h>
#include <chrono>
#include <span>

namespace html_preview {
namespace {
using namespace huxerui;
using namespace std::chrono_literals;
using namespace freeide::plugins;

View Simple(const Page& page) {
  const auto& theme = UseTheme();
  Views rows;
  for (const auto& block : page.blocks) {
    if (!block.image.empty()) {
      auto asset = ImageAsset::CopyEncoded(std::as_bytes(std::span(block.image)));
      if (asset.HasValue()) {
        rows.Add(Image(asset).Fit(ImageFit::ScaleDown).With(Frame{.max_height = 280.0F}));
        continue;
      }
    }
    auto size = theme.typography.body_large;
    if (block.heading) size *= 1.9F - 0.14F * block.heading;
    auto font = Font::FromFamily(theme.typography.family, size);
    if (block.heading) font = font.WithWeight(FontWeight::SemiBold);
    rows.Add(Text(block.text).Style({font, theme.colors.on_surface}));
  }
  return ScrollView(Column{std::move(rows)}.With(Spacing(12.0F), Padding(18.0F),
      CrossAlign(CrossAxisAlignment::Stretch))).With(ScrollBar(), Grow());
}

View Document(EditorPreview snapshot) {
  const auto service = UseEnvironment<BrowserPreview>();
  const auto location = UseEnvironment<EditorPreviewLocation>();
  const auto tasks = UseTaskScope();
  const auto page = UseState(std::shared_ptr<const Page>{});
  const auto refresh = UseState(0);
  const auto basic = UseState(false);
  const bool browser = service.render != nullptr && !basic.Get();
  const bool zh = UseEnvironment<Locale>().LanguageTag().starts_with("zh");
  const auto& colors = UseTheme().colors;
  Lifecycle([page, tasks, location, browser, text = snapshot.text] {
    auto update = tasks.Launch([page, location, browser, text]() -> Task<void> {
      co_await Delay(180ms);
      page = std::make_shared<const Page>(Prepare(*text, location.directory, browser));
    });
    return [update] { update.Cancel(); };
  }, snapshot.revision, snapshot.text, location.directory, browser, refresh.Get());

  const auto data = page.Get();
  if (!data) return ProgressBar();
  View content;
  if (data->limited || (data->html.empty() && data->blocks.empty())) {
    const char* message = data->limited ? (zh ? "超出预览上限" : "Preview limit exceeded")
                                       : (zh ? "空白页面" : "Empty page");
    content = Text(message).With(Padding(16.0F), Foreground(colors.on_surface_variant));
  } else if (browser) {
    // A failed native controller cannot be recovered by reloading the same page.
    content = service.render(std::shared_ptr<const std::string>(data, &data->html)).Key(refresh.Get());
  } else {
    content = Simple(*data);
  }
  return Column{
    Row{
      Text(data->title.empty() ? snapshot.filename : data->title, TextRole::Label)
          .LineLimit(1).Overflow(TextOverflow::Ellipsis).With(Grow()),
      Text(browser ? "WebView" : (zh ? "简化预览" : "Basic preview"), TextRole::Label)
          .With(Foreground(colors.on_surface_variant)),
      service.render ? View(Button(browser ? (zh ? "简化预览" : "Basic preview") : "WebView")
          .OnClick([basic, page] {
            page = std::shared_ptr<const Page>{};
            basic = !basic.Get();
          }).Key("html-toggle-mode")) : View{},
      Button(zh ? "刷新" : "Refresh").OnClick([refresh, page] {
        page = std::shared_ptr<const Page>{};
        ++refresh;
      }).Key("html-refresh"),
    }.With(Spacing(8.0F), Padding(EdgeInsets::Symmetric(8.0F, 2.0F)), CrossAlign(CrossAxisAlignment::Center)),
    Divider(), std::move(content),
  }.With(Grow(), CrossAlign(CrossAxisAlignment::Stretch), ClipChildren());
}
} // namespace

huxerui::View Preview() {
  return Scope([]() -> View {
    auto snapshot = UseEnvironment<EditorPreview>();
    if (!snapshot.text) return {};
    return Scope(Document, snapshot).Key(snapshot.document_id);
  });
}
} // namespace html_preview
