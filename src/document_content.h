#pragma once

#include <huxerui/state.h>

#include <cstdint>
#include <memory>
#include <string>
#include <utility>

namespace folio {

// A revision orders edits within one document. It is not a saved/dirty flag:
// undo can produce the saved bytes again at a later revision.
struct TextSnapshot {
  std::uint64_t revision;
  std::string text;

  using Ptr = std::shared_ptr<const TextSnapshot>;

  static Ptr Create(std::string text, std::uint64_t revision = 0) {
    return std::make_shared<const TextSnapshot>(TextSnapshot{revision, std::move(text)});
  }
};

// The editor owns input and undo. Consumers retain immutable snapshots, never
// the editor controller or a reference into the current reactive value.
class DocumentContent {
public:
  explicit DocumentContent(TextSnapshot::Ptr initial) : current_(std::move(initial)) {}

  TextSnapshot::Ptr Snapshot() const { return current_.Get(); }

  void Publish(std::string text) {
    const auto before = Snapshot();
    if (before->text != text) current_ = TextSnapshot::Create(std::move(text), before->revision + 1);
  }

  bool Dirty(const TextSnapshot::Ptr& baseline) const {
    const auto current = Snapshot();
    if (!baseline) return !current->text.empty();
    return current != baseline && current->text != baseline->text;
  }

private:
  huxerui::State<TextSnapshot::Ptr> current_;
};

} // namespace folio
