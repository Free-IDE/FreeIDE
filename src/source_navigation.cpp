#include "workbench.h"
#include "app_resources.h"
#include "labels.h"
#include "workbench_metrics.h"

namespace folio {
namespace {
using namespace huxerui;
namespace l10n = app::strings;
using namespace std::chrono_literals;
using Kind = OutlineSymbol::Kind;

std::string SymbolLabel(const OutlineSymbol& symbol) {
  return symbol.name + (symbol.kind == Kind::Function ? "()" : "");
}

[[huxerui::composable]]
View SymbolList(std::shared_ptr<SourceNavigation> navigation, Outline index, float height) {
  const auto& theme = UseTheme();
  const auto colors = theme.colors;
  const auto font = Font::FromFamily(theme.typography.family, theme.typography.body_small);
  const auto scroll = UseScrollController();
  const auto current = index->AtLine(navigation->line.Get());
  Lifecycle([scroll, current, height] {
    if (current == OutlineSymbol::none || !scroll.IsConnected()) return;
    const auto metrics = scroll.Metrics();
    const float top = current * height;
    if (top < metrics.offset) scroll.ScrollToItem(current, ScrollAlignment::Start);
    else if (top + height > metrics.offset + metrics.viewport_extent) {
      scroll.ScrollToItem(current, ScrollAlignment::End);
    }
  }, index, current, height);
  return VirtualList(index->symbols.size(), [=](std::size_t i) {
    const auto& symbol = index->symbols[i];
    const auto label = SymbolLabel(symbol);
    const auto marker = symbol.kind == Kind::Type ? "T" : symbol.kind == Kind::Namespace ? "N" :
                        symbol.kind == Kind::Heading ? "#" : "ƒ";
    const bool selected = current == i;
    const float indent = 8.0F + 12.0F * std::min<std::size_t>(symbol.depth, 5);
    return Row {
      Text(marker).With(FontSize(theme.typography.body_small), Foreground(colors.primary), Frame{.width = 14.0F}),
      EllipsizedLabel(label, colors.on_surface, {}, font).With(Grow()),
      Text(std::to_string(symbol.line + 1)).With(FontSize(11.0F), Foreground(colors.on_surface_variant)),
    }.With(Frame{.height = height}, Padding(EdgeInsets{.right = 10.0F, .left = indent}),
           Spacing(desktop::gap), CrossAlign(CrossAxisAlignment::Center), ClipChildren(),
           Background(selected ? colors.primary_container : Color::Transparent()),
           CornerRadius(4.0F), Focusable{}, theme.interactions.indication, Tooltip(label),
           Semantics{.role = SemanticRole::ListItem, .label = label, .selected = selected,
                     .descendants = SemanticDescendantPolicy::Exclude})
        .OnClick([navigation, index, i] {
          if (!navigation->indexed.expired() && navigation->index.Get() == index && navigation->jump) navigation->jump(index->symbols[i].line);
        }).Key(i);
  }).ItemExtent(height).Controller(scroll).With(ScrollBar(), ClipChildren(),
      Frame{.height = height * std::min<std::size_t>(index->symbols.size(), 7)},
      Semantics{.role = SemanticRole::List, .label = l10n::document_outline}).Key("outline-list");
}
} // namespace

[[huxerui::composable]]
View SourceOutline(std::shared_ptr<SourceNavigation> navigation) {
  const auto& theme = UseTheme();
  const auto& colors = theme.colors;
  const auto index = navigation->index.Get();
  const auto count = index ? index->symbols.size() : 0;
  const bool expanded = navigation->expanded.Get().value_or(count != 0);
  const auto height = desktop::FileRow(theme);
  return Column {
    Divider(),
    Row {
      Image(expanded ? app::images::chevron_down : app::images::chevron_right).Tint(colors.on_surface_variant)
          .With(Frame{.width = 12.0F, .height = 12.0F}),
      Text(l10n::document_outline, TextRole::Label).With(Grow()),
      count ? Text(std::to_string(count)).With(FontSize(11.0F), Foreground(colors.on_surface_variant)) : View{},
    }.With(Frame{.height = height + 2.0F}, Padding(EdgeInsets::Symmetric(8.0F, 0.0F)),
           CrossAlign(CrossAxisAlignment::Center), Spacing(desktop::gap), Focusable{}, theme.interactions.indication,
           Semantics{.role = SemanticRole::Button, .label = l10n::document_outline, .identifier = "outline-toggle",
                     .expanded = expanded})
        .OnClick([navigation, expanded] { navigation->expanded = !expanded; }),
    !expanded ? View{} : count ? SymbolList(navigation, index, height)
        : Text(index ? l10n::no_symbols : l10n::working, TextRole::Label)
              .With(Padding(EdgeInsets::Symmetric(12.0F, 6.0F)), Foreground(colors.on_surface_variant)),
  }.With(CrossAlign(CrossAxisAlignment::Stretch), ClipChildren());
}

void UseSourceOutline(std::shared_ptr<SourceNavigation> navigation, TextSnapshot::Ptr snapshot, std::string language) {
  const auto tasks = UseTaskScope();
  const bool deferred = snapshot && DeferOutline(snapshot->document);
  const bool scan = snapshot && (!deferred || navigation->expanded.Get().value_or(false));
  Lifecycle([=] {
    const auto request = tasks.Launch([=]() -> Task<void> {
      if (!navigation) co_return;
      if (navigation->indexed.lock() == snapshot && navigation->language == language) co_return;
      // Keep rows in place while the user types, but never jump using stale offsets.
      navigation->indexed.reset();
      if (!scan || navigation->language != language) navigation->index = Outline{};
      if (!scan) co_return;
      if (snapshot->revision) co_await Delay(deferred ? 700ms : 220ms);
      const auto result = co_await navigation->worker.Run(BuildOutline, snapshot->document, language);
      if (result) {
        navigation->indexed = snapshot;
        navigation->language = language;
        navigation->index = result;
      }
    });
    return [request] { request.Cancel(); };
  }, navigation, snapshot, language, scan);
}

[[huxerui::composable]]
View SourceTrail(std::shared_ptr<SourceNavigation> navigation, std::vector<PathSegment> base) {
  auto path = base;
  const auto index = navigation->index.Get();
  if (index) {
    const auto first = path.size();
    auto current = index->AtLine(navigation->line.Get());
    while (current != OutlineSymbol::none) {
      const auto& symbol = index->symbols[current];
      path.push_back({SymbolLabel(symbol), [navigation, index, current] {
        if (!navigation->indexed.expired() && navigation->index.Get() == index && navigation->jump) navigation->jump(index->symbols[current].line);
      }});
      current = symbol.parent;
    }
    std::reverse(path.begin() + first, path.end());
  }
  std::vector<BreadcrumbItem> items;
  for (const auto& part : path) items.emplace_back(part.label);
  const auto& theme = UseTheme();
  auto style = UseEnvironment<BreadcrumbStyle>();
  const auto font = Font::FromFamily(theme.typography.family, 11.0F * UiFontScale(theme));
  style.item_text_style = {font, theme.colors.on_surface_variant};
  style.current_text_style = {font, theme.colors.on_surface};
  style.minimum_item_height = 21.0F;
  style.item_spacing = 0.0F;
  style.item_padding = EdgeInsets::Symmetric(4.0F, 1.0F);
  style.separator_size = 10.0F;
  return Row {
    ProvideEnvironment(style, Breadcrumb(std::move(items)).MaxVisibleItems(6)
        .Label(l10n::document_path).SeparatorIcon(app::images::chevron_right)
        .OnSelected([path = std::move(path)](std::size_t i) {
          if (i < path.size() && path[i].activate) path[i].activate();
        }).With(Grow())),
  }.With(ClipChildren(), Padding(EdgeInsets::Symmetric(4.0F, 0.0F)),
         CrossAlign(CrossAxisAlignment::Center)).Key("document-trail");
}

} // namespace folio
