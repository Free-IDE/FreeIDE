#pragma once

#include <huxerui/huxerui.h>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace folio {

struct NavigationPage {
  std::string id;
  huxerui::StringVariant title;
  std::vector<huxerui::StringVariant> keywords;
  std::function<huxerui::View(huxerui::DialogContext)> content;
  // Pages with their own scroll regions receive the bounded detail area.
  bool manages_scrolling = false;
  std::optional<huxerui::ImageResource> icon = {};
};

huxerui::View SettingsSearch(huxerui::State<huxerui::TextEditingValue> query, huxerui::StringVariant label,
                             std::string identifier, std::string key);

huxerui::View NavigationDialog(huxerui::DialogContext context, huxerui::StringVariant title,
                              std::vector<NavigationPage> pages, std::string initial_page,
                              huxerui::View footer = {});

} // namespace folio
