#include "navigation_dialog.h"
#include "appearance.h"
#include "app_resources.h"
#include <algorithm>

using namespace huxerui;
namespace folio {
namespace l10n = app::strings;
namespace {
std::string Fold(std::string text) {
  const auto begin = text.find_first_not_of(" \t\n\r");
  if (begin == text.npos) return {};
  text = text.substr(begin, text.find_last_not_of(" \t\n\r") - begin + 1);
  for (char& c : text) if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
  return text;
}
}

[[huxerui::composable]]
View NavigationDialog(DialogContext context, StringVariant title, std::vector<NavigationPage> pages,
                      std::string initial_page, View footer) {
  const auto& theme = UseTheme();
  const auto& colors = theme.colors;
  const auto resources = UseService<Resources>();
  const auto selected = UseState(std::move(initial_page));
  const auto query = UseState(TextEditingValue{});
  const bool compact = UseViewportClass() == ViewportClass::Compact;
  const auto search = Fold(query->text);
  std::vector<std::size_t> matches;
  for (std::size_t i = 0; i < pages.size(); ++i) {
    const auto& page = pages[i];
    if (Fold(resources->GetString(page.title)).find(search) != std::string::npos ||
        Fold(page.id).find(search) != std::string::npos ||
        std::ranges::any_of(page.keywords, [&](const auto& keyword) {
          return Fold(resources->GetString(keyword)).find(search) != std::string::npos;
        })) matches.push_back(i);
  }
  // Filtering must not instantiate a matched plugin or discard a draft on the current page.
  const auto active = std::ranges::find(pages, selected.Get(), &NavigationPage::id);
  const auto index = active == pages.end() ? std::size_t{0} : static_cast<std::size_t>(active - pages.begin());
  std::vector<View> links;
  if (matches.empty()) links.push_back(Text(l10n::no_matches, TextRole::Label)
      .With(Foreground(colors.on_surface_variant), Semantics{.live_region = SemanticLiveRegion::Polite}));
  for (auto i : matches) {
    const auto& page = pages[i];
    const bool current = i == index;
    links.push_back(Row{Text(page.title, TextRole::Label)}
        .With(Frame{.min_height = compact ? 44.0F : 36.0F}, Padding(EdgeInsets::Symmetric(10.0F, 5.0F)),
              CrossAlign(CrossAxisAlignment::Center), CornerRadius(5.0F),
              Background(current ? colors.primary_container : Color::Transparent()),
              Foreground(current ? colors.on_primary_container : colors.on_surface),
              Focusable{}, theme.interactions.indication, PointerCursor(PointerCursorKind::Hand),
              Semantics{.role = SemanticRole::Tab, .label = page.title, .identifier = "navigation-" + page.id,
                        .selected = current, .descendants = SemanticDescendantPolicy::Exclude})
        .OnClick([selected, id = page.id] { selected = id; }).Key("nav-" + page.id));
  }
  auto search_field = TextField(query).Placeholder(l10n::navigation_search).Variant(TextFieldVariant::Outlined)
      .OnChanged([query](const TextEditingValue& value) { query = value; })
      .With(Semantics{.identifier = "navigation-search"}).Key("navigation-search-field");
  View navigation;
  if (compact) {
    auto tabs = ScrollView(Row{std::move(links)}.With(Spacing(4.0F), CrossAlign(CrossAxisAlignment::Center)))
        .ScrollAxis(Axis::Horizontal).With(ScrollBar()).Key("navigation-tabs");
    navigation = Column{std::move(search_field), std::move(tabs)}
        .With(Spacing(6.0F), CrossAlign(CrossAxisAlignment::Stretch));
  } else {
    navigation = Column{std::move(search_field),
        ScrollView(Column(std::move(links)).With(Spacing(3.0F), CrossAlign(CrossAxisAlignment::Stretch)))
            .With(Grow(), ScrollBar())}
        .With(Frame{.width = 190.0F}, Padding(10.0F), Spacing(10.0F),
              Background(colors.surface_container_low), CornerRadius(8.0F), CrossAlign(CrossAxisAlignment::Stretch));
  }
  View content = index < pages.size() ? pages[index].content(context) : Text(l10n::no_matches);
  const auto page_key = index < pages.size() ? pages[index].id : std::string("no-results");
  const bool manages_scrolling = index < pages.size() && pages[index].manages_scrolling;
  View page_body = manages_scrolling
      ? View(Column{std::move(content).With(Grow())}.With(CrossAlign(CrossAxisAlignment::Stretch)))
      : View(ScrollView(Column{std::move(content)}.With(Spacing(10.0F), Padding(EdgeInsets{.right = 6.0F}),
          CrossAlign(CrossAxisAlignment::Stretch))).With(ScrollBar()));
  auto detail = Column{
      index < pages.size() ? Text(pages[index].title, TextRole::Title) : View{},
      Divider(),
      std::move(page_body).With(Grow(), Semantics{.identifier = page_key}).Key(page_key),
  }.With(Grow(), Spacing(10.0F), CrossAlign(CrossAxisAlignment::Stretch));
  View body = compact ? View(Column{std::move(navigation), std::move(detail)}.With(Spacing(10.0F), CrossAlign(CrossAxisAlignment::Stretch)))
                      : View(Row{std::move(navigation), std::move(detail)}.With(Spacing(16.0F), CrossAlign(CrossAxisAlignment::Stretch)));
  return ScrollableDialogPanel(
      Row{Text(title, TextRole::Title).With(Grow()), IconButton(app::images::close, l10n::close)
          .OnClick([context] { context.Dismiss(); })}.With(CrossAlign(CrossAxisAlignment::Center)),
      std::move(body).With(Frame{.height = compact ? 480.0F : 500.0F}, ClipChildren()),
      Column{Divider(), Row{Row{footer}.With(Grow()), Button(l10n::done)
          .OnClick([context] { context.Dismiss(); }).With(DialogActionFrame(), Semantics{.identifier = "settings-done"})}
          .With(CrossAlign(CrossAxisAlignment::Center))}.With(Spacing(8.0F), CrossAlign(CrossAxisAlignment::Stretch)),
      theme, compact ? 366.0F : 860.0F);
}
} // namespace folio
