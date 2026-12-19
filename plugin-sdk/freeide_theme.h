#pragma once

#include "freeide_contract_identity.h"
#include <huxerui/pluginkit/plugin.h>

namespace freeide::plugins {

// Declarative extension. Export one descriptor per matching manifest entry.
// The host validates metadata without instantiating the factory.
struct ColorTheme { virtual ~ColorTheme() = default; };
inline constexpr huxerui::pluginkit::ExtensionPoint<ColorTheme> ColorThemes{"freeide.themes"};

} // namespace freeide::plugins

namespace huxerui::pluginkit {

template<>
struct Contract<freeide::plugins::ColorTheme> {
    static constexpr ContractInfo Info{"freeide.theme", 1,
        "1333e227df70feb89831a4c14bf807d1f1e043be6c1faf4623a05e95f58df16f"};
};

static_assert(freeide::plugins::detail::ValidContract(freeide::plugins::ColorThemes.id,
    Contract<freeide::plugins::ColorTheme>::Info));

} // namespace huxerui::pluginkit

namespace freeide::plugins {
inline constexpr auto ColorThemeFactory =
    huxerui::pluginkit::BindExtension<ColorTheme, ColorTheme>(ColorThemes);
} // namespace freeide::plugins
