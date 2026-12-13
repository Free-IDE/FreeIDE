#pragma once

#include <optional>
#include <string>

#include <huxerui/semantics.h>
#include <huxerui/theme.h>

namespace folio {

/// Draws one line within its allocated width and exposes the complete label to accessibility.
huxerui::View EllipsizedLabel(std::string label, huxerui::Color color, huxerui::Semantics semantics = {},
                             std::optional<huxerui::Font> font = {});

/// Fills the space between the two groups of window status items.
huxerui::View StatusMessage(std::string message);

} // namespace folio
