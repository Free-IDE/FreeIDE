#include <freeide_theme.h>
#include <freeide_i18n.h>

namespace fp = freeide::plugins;

static_assert(huxerui::pluginkit::detail::CppAbi == std::string_view(FREEIDE_EXPECTED_PLUGIN_ABI));
HPK_EXPORT_PLUGIN(nullptr, nullptr, fp::ColorThemeFactory, fp::ColorThemeFactory,
                  fp::TranslationBundleFactory)
