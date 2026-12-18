#pragma once

#include "file_source.h"

#include <huxerui/window.h>
#include <huxerui/codeeditor/model.h>

namespace folio {

// Opens ordinary external text as source, independently of syntax highlighting.
// A successful empty result lets the caller offer the system's opening options.
using SourceOpenResult = huxerui::IoResult<std::optional<huxerui::codeeditor::DocumentSnapshot>>;
huxerui::Task<SourceOpenResult> ResolveFileOpen(FileSource source);
bool OpenWithSystem(const huxerui::WindowHandle& window, const huxerui::File& file);

} // namespace folio
