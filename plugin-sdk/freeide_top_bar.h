#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace freeide::plugins {

// A window-local contribution for bundled plugins. Supply a fresh immutable
// list via ProvideEnvironment when the active document or plugin set changes.
struct TopCommand {
    std::string id;
    std::string label;
    std::string menu; // Nonempty for a text menu on the left.
    std::string icon; // Nonempty for a button on the right.
    std::function<void()> execute;
    std::function<bool()> enabled;
};

struct TopBar {
    std::shared_ptr<const std::vector<TopCommand>> commands;
    static TopBar Default() { return {}; }
    bool operator==(const TopBar&) const = default;
};

} // namespace freeide::plugins
