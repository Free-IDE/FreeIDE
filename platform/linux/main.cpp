#include <huxerui/app.h>

#include "cli.h"
#include "desktop_drop_linux.h"

int main(int argc, char* argv[]) {
  if (const auto code = folio::RunCliIfRequested(argc, argv)) {
    return *code;
  }
  return folio::RunLinuxDesktop(argc, argv);
}
