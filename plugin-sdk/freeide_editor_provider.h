#pragma once

#include "freeide_contract_identity.h"
#include <huxerui/view.h>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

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

// Optional, independent environment value for local relative resources.
// Empty for untitled or non-local documents. Keep the v1 snapshot layout stable.
struct EditorPreviewLocation {
    std::string directory;
    static EditorPreviewLocation Default() { return {}; }
    bool operator==(const EditorPreviewLocation&) const = default;
};

// Optional browser service. Only the host owns the native platform factory.
// Pass a self-contained page. The renderer accepts no external navigation.
struct BrowserPreview {
    huxerui::View (*render)(std::shared_ptr<const std::string> page) = nullptr;
    static BrowserPreview Default() { return {}; }
    bool operator==(const BrowserPreview&) const = default;
};

// Optional host service. Tokens use byte offsets in the UTF-8 code block.
struct PreviewHighlighting {
    struct Token {
        std::size_t offset;
        std::size_t length;
        huxerui::Color color;
    };
    std::vector<Token> (*highlight)(std::string_view language, std::string_view code, bool dark) = nullptr;
    static PreviewHighlighting Default() { return {}; }
    bool operator==(const PreviewHighlighting&) const = default;
};

// Optional for providers declaring mode "edit". On the UI thread, replace a
// UTF-8 byte range (revision, offset, length, replacement) in the attached
// document. A stale revision, detached editor or active composition returns false.
struct PreviewEdits {
    using Replace = std::function<bool(std::uint64_t, std::size_t, std::size_t, std::string)>;
    std::shared_ptr<const Replace> replace;
    static PreviewEdits Default() { return {}; }
    bool operator==(const PreviewEdits&) const = default;
};

// v1 is a companion to a text editor. Content is created once per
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
