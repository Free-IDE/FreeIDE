#pragma once

#include <huxerui/codeeditor/model.h>
#include <huxerui/file.h>

namespace folio {

// Stages text before replacement and rejects a file changed since it was opened.
huxerui::IoResult<void> CommitSourceFile(const huxerui::File& target,
                                         const huxerui::codeeditor::DocumentSnapshot& expected,
                                         const huxerui::codeeditor::DocumentSnapshot& text);

} // namespace folio
