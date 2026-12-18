#pragma once

#include <cstddef>
#include <vector>

namespace folio {

struct TopBarFit {
  std::size_t menus = 0;
  std::size_t buttons = 0;
};

// The Edit menu is accounted for by the caller. Keep a stable prefix on each
// side. Reserve a slot for More only when something actually overflows.
inline TopBarFit FitTopBar(float budget, const std::vector<float>& widths, std::size_t buttons, float step) {
  float total = buttons * step;
  for (auto width : widths) total += width;
  if (total <= budget) return {widths.size(), buttons};
  budget -= step;
  TopBarFit fit;
  for (auto width : widths) {
    if (width > budget) break;
    budget -= width;
    ++fit.menus;
  }
  while (fit.buttons < buttons && budget >= step) {
    budget -= step;
    ++fit.buttons;
  }
  return fit;
}

} // namespace folio
