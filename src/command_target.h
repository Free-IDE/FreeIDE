#pragma once

#include <memory>

namespace folio {

// A menu can outlive its tab, and Save As can rebind the same tab to a new
// resource. Neither the display name nor the active tab alone identifies it.
class CommandTarget {
public:
  CommandTarget(const std::shared_ptr<const void>& tab, const std::shared_ptr<const void>& resource)
      : tab_(tab), resource_(resource) {}

  bool Matches(const std::shared_ptr<const void>& tab, const std::shared_ptr<const void>& resource) const {
    return SameOwner(tab_, tab) && SameOwner(resource_, resource);
  }

private:
  static bool SameOwner(const std::weak_ptr<const void>& original, const std::shared_ptr<const void>& current) {
    return !original.owner_before(current) && !current.owner_before(original);
  }

  std::weak_ptr<const void> tab_;
  std::weak_ptr<const void> resource_;
};

} // namespace folio
