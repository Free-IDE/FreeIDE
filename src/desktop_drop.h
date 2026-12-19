#pragma once

#include <cstddef>
#include <functional>
#include <optional>
#include <vector>

#include <huxerui/file.h>
#include <huxerui/geometry.h>
#include <huxerui/window.h>
#include <huxerui/gesture.h>

namespace folio {

enum class DesktopDropKind { File, Folder, Mixed };

struct DesktopDropPreview {
  huxerui::Point point;
  DesktopDropKind kind;
  std::size_t count;
  bool operator==(const DesktopDropPreview&) const = default;
};

struct DesktopDropCallbacks {
  std::function<bool(const DesktopDropPreview&)> hover;
  std::function<void()> leave;
  std::function<bool(huxerui::Point, std::vector<huxerui::File>)> drop;
  // Return nullopt for an unrelated marker, false for a rejected location, or true for an accepted location.
  std::function<std::optional<bool>(huxerui::Point)> tab_hover{};
  std::function<bool(huxerui::Point)> tab_drop{};
};

// Native transports also handle folders and mixed batches, which FileDropTarget excludes.
std::function<void()> InstallDesktopDrop(huxerui::WindowHandle window, DesktopDropCallbacks callbacks);
bool DesktopDropCanWrite(const huxerui::File& file, huxerui::FileType type);
void OnDesktopOpen(std::function<void(std::vector<huxerui::File>)> handler);

// Resolve a completed gesture only. Canceled gestures never detach a tab.
bool ShouldDetachTab(const huxerui::DragDropResult& result, huxerui::WindowHandle source,
                     const std::vector<huxerui::WindowHandle>& windows);

} // namespace folio
