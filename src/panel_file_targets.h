#pragma once

#include <freeide_project.h>
#include <freeide_side_panel.h>

#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <utility>

namespace folio {

struct PanelSelection {
  std::string panel_id;
  std::string project_id;
  std::string path;
  std::uint64_t catalog_revision = 0;
  bool operator==(const PanelSelection&) const = default;
};

// Each window can show three panels at once. A rail click resets only its own
// slot. Paths are transient and never carried across project or plugin changes.
class PanelFileTargets {
public:
  using Side = freeide::plugins::SidePanelSide;

  void Select(Side side, PanelSelection selection = {}) {
    if (selection.path.empty()) slots_.erase(side);
    else slots_.insert_or_assign(side, std::move(selection));
  }

  freeide::plugins::PanelFileContext Resolve(Side side, std::string_view panel, std::string_view project,
                                             std::uint64_t revision) const {
    const auto it = slots_.find(side);
    if (it == slots_.end()) return {};
    const auto& item = it->second;
    if (item.panel_id != panel || item.project_id != project || item.catalog_revision != revision) return {};
    return {item.path};
  }

  bool operator==(const PanelFileTargets&) const = default;

private:
  std::map<Side, PanelSelection> slots_;
};

} // namespace folio
