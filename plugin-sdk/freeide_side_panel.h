#pragma once

#include "freeide_contract_identity.h"
#include <huxerui/view.h>
#include <functional>
#include <memory>
#include <string>

namespace freeide::plugins {

/// The preferred side of the OmniFile workbench.
enum class SidePanelSide { Left = 0, Right = 1, Bottom = 2 };

/// Optional window service. Invoke on the UI thread with two UTF-8 snapshots.
/// The host owns both snapshots. Edits affect only an independent draft.
struct DiffViewer {
    using Open = std::function<void(std::string filename, std::string title,
                                    std::string original, std::string modified)>;
    std::shared_ptr<const Open> open;
    static DiffViewer Default() { return {}; }
    bool operator==(const DiffViewer&) const = default;
};

/// Optional window service for bottom-right notifications. Call on the UI thread.
/// The host supplies the panel title and keeps the full error text for Details.
struct PanelNotifications {
    enum class Tone { Success, Warning, Error };
    using Show = std::function<void(Tone, std::string message)>;
    std::shared_ptr<const Show> show;
    static PanelNotifications Default() { return {}; }
    bool operator==(const PanelNotifications&) const = default;
};

class SidePanel {
public:
    virtual ~SidePanel() = default;

    // Called on the UI thread when the host mounts the panel. Keep per-mount state here or in the view.
    // The host retains the extension until the returned view and its callbacks have been detached.
    virtual huxerui::View Content() = 0;
};

// Each manifest entry declares an id (unique within the package), a title, a side ("left", "right", or "bottom"),
// and an optional icon hint. OmniFile uses a default glyph when it does not recognize the hint.
inline constexpr huxerui::pluginkit::ExtensionPoint<SidePanel> SidePanels{"freeide.side-panels"};

} // namespace freeide::plugins

namespace huxerui::pluginkit {

// In-process C++ contract. Update the version and fingerprint for incompatible changes.
template<>
struct Contract<freeide::plugins::SidePanel> {
    static constexpr ContractInfo Info{"freeide.side-panel", 1,
        "1202cabaf4aa0e4795e29f920d94fbe7b652cd2fb8377474e61a787ffdf36800"};
};

static_assert(freeide::plugins::detail::ValidContract(freeide::plugins::SidePanels.id,
    Contract<freeide::plugins::SidePanel>::Info), "Invalid OmniFile side panel contract");

} // namespace huxerui::pluginkit
