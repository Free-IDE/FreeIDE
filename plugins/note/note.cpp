#include <freeide_file_handler.h>
#include <huxerui/pluginkit/plugin.h>

#include <string_view>

static_assert(std::string_view(huxerui::pluginkit::detail::CppAbi) == FREEIDE_EXPECTED_PLUGIN_ABI,
              "Build with the configuration and C++ ABI of the published OmniFile plugin SDK");

namespace {

class NoteHandler final : public freeide::plugins::FileHandler {
public:
    std::optional<std::string> OpenText(const std::string&, const std::string& bytes) override {
        // Accept existing v1 notes written before the rename.
        for (std::string_view header : {"OmniFile Note v1\n", "OmniFile Note v1\r\n",
                                        "FreeIDE Note v1\n", "FreeIDE Note v1\r\n"}) {
            if (bytes.starts_with(header)) return bytes.substr(header.size());
        }
        return std::nullopt;
    }
};

} // namespace

HPK_EXPORT_PLUGIN(nullptr, nullptr,
    huxerui::pluginkit::BindExtension<freeide::plugins::FileHandler, NoteHandler>(freeide::plugins::FileHandlers))
