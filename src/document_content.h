#pragma once

#include <huxerui/state.h>
#include <huxerui/codeeditor/model.h>

#include <algorithm>

#include <cstdint>
#include <memory>
#include <string>
#include <utility>

namespace folio {

namespace ce = huxerui::codeeditor;

// Previously shared pages cost only a pointer comparison. Different piece boundaries
// (e.g. undo and replace-all) must still compare by exact bytes, including CRLF.
inline bool SameText(const ce::DocumentSnapshot& a, const ce::DocumentSnapshot& b) {
  const auto size = a.GetByteLength();
  if (size != b.GetByteLength() || a.GetLineCount() != b.GetLineCount()) return false;
  for (std::size_t pos = 0; pos < size;) {
    const auto left = a.GetByteChunk(pos);
    const auto right = b.GetByteChunk(pos);
    const auto count = std::min(left.size(), right.size());
    if (!count || (left.data() != right.data() && left.substr(0, count) != right.substr(0, count))) return false;
    pos += count;
  }
  return true;
}

// A revision orders edits within one document. It is not a saved/dirty flag:
// undo can produce the saved bytes again at a later revision.
struct TextSnapshot {
  std::uint64_t revision;
  ce::DocumentSnapshot document;

  using Ptr = std::shared_ptr<const TextSnapshot>;

  static Ptr Create(std::string text, std::uint64_t revision = 0) {
    return Capture(ce::Document(std::move(text)).CreateSnapshot(), revision);
  }

  static Ptr Capture(ce::DocumentSnapshot document, std::uint64_t revision = 0) {
    return std::make_shared<const TextSnapshot>(TextSnapshot{revision, std::move(document)});
  }
};

// The editor owns input and undo. Consumers retain immutable snapshots, never
// the editor controller or a reference into the current reactive value.
class DocumentContent {
public:
  explicit DocumentContent(TextSnapshot::Ptr initial) : current_(std::move(initial)) {}

  TextSnapshot::Ptr Snapshot() const { return current_.Get(); }

  void Publish(ce::DocumentSnapshot document) {
    const auto before = Snapshot();
    if (!SameText(before->document, document)) {
      current_ = TextSnapshot::Capture(std::move(document), before->revision + 1);
    }
  }

  bool Dirty(const TextSnapshot::Ptr& baseline) const {
    const auto current = Snapshot();
    if (!baseline) return current->document.GetByteLength() != 0;
    if (current == baseline) return false;
    if (checked_current_.lock() != current || checked_baseline_.lock() != baseline) {
      dirty_ = !SameText(current->document, baseline->document);
      checked_current_ = current;
      checked_baseline_ = baseline;
    }
    return dirty_;
  }

private:
  huxerui::State<TextSnapshot::Ptr> current_;
  mutable std::weak_ptr<const TextSnapshot> checked_current_, checked_baseline_;
  mutable bool dirty_ = false;
};

} // namespace folio
