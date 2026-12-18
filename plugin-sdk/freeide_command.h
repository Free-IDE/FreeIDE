#pragma once

#include "freeide_contract_identity.h"
#include "freeide_project.h"

#include <string>

namespace freeide::plugins {

enum class CommandOrigin { Palette, FileMenu, Tree, Tab, TopMenu, TopButton };
enum class CommandOutcome { Completed, Cancelled, Unavailable, Failed };

// Borrowed for Execute only. For a window command project and relative_path
// are empty. A file command always refers to a mounted project, not the current
// selection at some later time. The path is not an operating system path.
struct CommandRequest {
    std::string id; // package-qualified command id
    std::string window_id;
    CommandOrigin origin = CommandOrigin::Palette;
    ProjectContext project;
    std::string relative_path;
};

struct CommandResult {
    CommandOutcome outcome = CommandOutcome::Completed;
    std::string message;
};

// Short, synchronous UI-thread calls only. The host creates an instance on
// dispatch and releases it after Execute. Do not retain callbacks or start
// detached work: this contract does not grant a background task lifetime.
class CommandProvider {
public:
    virtual ~CommandProvider() = default;
    virtual CommandResult Execute(const CommandRequest& request) = 0;
};

inline constexpr huxerui::pluginkit::ExtensionPoint<CommandProvider> Commands{"freeide.commands"};

} // namespace freeide::plugins

namespace huxerui::pluginkit {
template<> struct Contract<freeide::plugins::CommandProvider> {
    static constexpr ContractInfo Info{"freeide.command-provider", 1,
        "35f1d0b0892d36a44016a7d81456eaf93c8ce525d146a72d7c9e626c73ef25f1"};
};
static_assert(freeide::plugins::detail::ValidContract(freeide::plugins::Commands.id,
    Contract<freeide::plugins::CommandProvider>::Info));
} // namespace huxerui::pluginkit
