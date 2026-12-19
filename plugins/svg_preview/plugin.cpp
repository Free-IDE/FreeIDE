#include <freeide_editor_provider.h>
#include <huxerui/pluginkit/plugin.h>

namespace svg_preview {
huxerui::View Preview();
namespace fp = freeide::plugins;
namespace hpk = huxerui::pluginkit;
static_assert(std::string_view(hpk::detail::CppAbi) == FREEIDE_EXPECTED_PLUGIN_ABI);

class SvgProvider final : public fp::EditorProvider {
public:
  explicit SvgProvider(const hpk::PluginContext&) {}
  huxerui::View Content() override { return Preview(); }
};
constexpr auto factory = hpk::BindExtension<fp::EditorProvider, SvgProvider>(fp::EditorProviders);
} // namespace svg_preview

HPK_EXPORT_PLUGIN(nullptr, nullptr, svg_preview::factory)
