#include "preview.h"

#include <freeide_editor_provider.h>
#include <huxerui/pluginkit/plugin.h>
#include <string_view>

namespace {
namespace fp = freeide::plugins;
namespace hpk = huxerui::pluginkit;
static_assert(std::string_view(hpk::detail::CppAbi) == FREEIDE_EXPECTED_PLUGIN_ABI);

class HtmlPreview final : public fp::EditorProvider {
public:
  explicit HtmlPreview(const hpk::PluginContext&) {}
  huxerui::View Content() override { return html_preview::Preview(); }
};

constexpr auto factory = hpk::BindExtension<fp::EditorProvider, HtmlPreview>(fp::EditorProviders);
} // namespace

HPK_EXPORT_PLUGIN(nullptr, nullptr, factory)
