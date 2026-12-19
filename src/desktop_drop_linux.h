#pragma once

#include "desktop_drop.h"

#if defined(__linux__) && !defined(__ANDROID__)
namespace folio {

// Install and call the returned cleanup on the GTK application thread.
// An empty function means the window's GTK content widget is not available yet.
std::function<void()> InstallLinuxDrop(huxerui::WindowHandle window, DesktopDropCallbacks callbacks);

// Tests effective write access without modifying the entry or its directory.
bool LinuxDropCanWrite(const huxerui::File& file, huxerui::FileType type);
// Deliver local launch arguments after the workbench has installed its services.
int RunLinuxDesktop(int argc, char* argv[]);
void OnLinuxOpen(std::function<void(std::vector<huxerui::File>)> handler);
bool LinuxPointerOutsideApplication(const std::vector<huxerui::WindowHandle>& windows);

} // namespace folio
#endif
