#pragma once

#include "appearance.h"

#include <algorithm>

namespace folio::desktop {

// Logical pixels. Keep pointer targets usable at small font scales and let
// text rows expand when the user increases the UI font size.
inline constexpr float icon = 16.0F;
inline constexpr float file_icon = 14.0F;
inline constexpr float gap = 4.0F;
inline constexpr float inset = 6.0F;
inline constexpr float button = 26.0F;
inline constexpr float rail_button = 30.0F;
inline constexpr float rail = rail_button + gap;
inline constexpr float title_bar = 34.0F;
inline constexpr float editor_line_spacing = 1.0F;

inline float FileRow(const huxerui::ThemeSpec& theme) {
  return 24.0F * std::max(1.0F, UiFontScale(theme));
}

inline float TabStrip(const huxerui::ThemeSpec& theme) {
  return std::max(button + gap, FileRow(theme) + gap);
}

} // namespace folio::desktop
