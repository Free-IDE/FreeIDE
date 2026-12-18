#pragma once

#include <functional>
#include <string>
#include <vector>

#include <huxerui/presentation.h>
#include <huxerui/task.h>

#include "shortcuts.h"

namespace folio {

struct CommandState {
  bool enabled = false;
};

// Contributions own their labels and IDs, never references into a reloadable
// catalog. Both callbacks belong to the host, not the native plugin.
struct PaletteAction {
  std::string id;
  std::string label;
  std::string alias;
  std::function<bool()> enabled;
  std::function<void()> execute;
  std::function<std::optional<KeyCombination>()> shortcut;
  std::string menu, icon;
};

/// Supplies the active workbench's command state and the focus policy for this invocation.
struct CommandPaletteOptions {
  huxerui::ViewHandle initial_focus;
  huxerui::TaskScope window_tasks;
  /// Reads availability and checked state from the original window and editor.
  std::function<CommandState(const ShortcutCommand&)> state;
  /// Applies an editor command to its retained selection or prepares a workbench action.
  /// An empty continuation means the command became unavailable. The continuation runs after dismissal.
  std::function<std::function<void()>(const ShortcutCommand&)> invoke;
  /// Runs in the owning window after the layer is unmounted, before the chosen command's continuation.
  std::function<void(bool invoked)> on_closed;
  std::vector<PaletteAction> actions;
};

huxerui::View CommandPalette(huxerui::DialogContext context, CommandPaletteOptions options);

} // namespace folio
