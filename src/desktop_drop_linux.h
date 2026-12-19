#pragma once

#if defined(__linux__) && !defined(__ANDROID__)
namespace folio {
int RunLinuxDesktop(int argc, char* argv[]);
} // namespace folio
#endif
