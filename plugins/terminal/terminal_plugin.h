#pragma once

#include "freeide_tool_window.h"
#include <memory>
#include <string>

namespace freeide::plugins {
namespace detail { struct TerminalToolModel; }

struct TerminalLabels {
    std::string title = "Terminal";
    std::string create = "New Terminal";
    std::string close = "Close";
    static TerminalLabels Default() { return {}; }
    bool operator==(const TerminalLabels&) const = default;
};

// One instance belongs to one workbench window. Construct on the UI thread,
// retain while hidden, and await CloseAsync before releasing the window owner.
class BuiltinTerminal final : public ToolWindow {
public:
    BuiltinTerminal();
    ~BuiltinTerminal() override;
    huxerui::View Content() override;
    huxerui::Task<void> CloseAsync() override;

private:
    std::shared_ptr<detail::TerminalToolModel> model_;
};

std::shared_ptr<ToolWindow> CreateTerminalTool();
} // namespace freeide::plugins
