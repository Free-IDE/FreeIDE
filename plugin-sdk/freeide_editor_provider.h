#pragma once

#include "freeide_contract_identity.h"
#include <huxerui/view.h>
#include <cstdint>
#include <memory>
#include <string>

namespace freeide::plugins {

// Read with UseEnvironment<EditorPreview>() inside a mounted Scope. Only
// committed UTF-8 text is shared, including unsaved edits. A revision orders
// snapshots within one document; a null text means no attached document.
struct EditorPreview {
    std::uint64_t document_id = 0;
    std::uint64_t revision = 0;
    std::string filename;
    std::shared_ptr<const std::string> text;

    static EditorPreview Default() { return {}; }
    bool operator==(const EditorPreview&) const = default;
};

// v1 is a read-only companion to a text editor. Content is created once per
// mount; use the environment rather than reading the file again from disk.
class EditorProvider {
public:
    virtual ~EditorProvider() = default;
    virtual huxerui::View Content() = 0;
};

inline constexpr huxerui::pluginkit::ExtensionPoint<EditorProvider> EditorProviders{"freeide.editor-providers"};

} // namespace freeide::plugins

namespace huxerui::pluginkit {
template<> struct Contract<freeide::plugins::EditorProvider> {
    static constexpr ContractInfo Info{"freeide.editor-provider", 1,
        "f8fe9cbcf3cf5e2a71a4f35511369c52294f4ba7d996d6de25558645bec5129c"};
};
static_assert(freeide::plugins::detail::ValidContract(freeide::plugins::EditorProviders.id,
    Contract<freeide::plugins::EditorProvider>::Info));
} // namespace huxerui::pluginkit
