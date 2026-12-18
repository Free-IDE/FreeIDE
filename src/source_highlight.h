#pragma once

#include <functional>
#include <stop_token>

#include <huxerui/codeeditor.h>
#include "syntax_highlight.h"
#include <vector>

namespace folio {
namespace ce = huxerui::codeeditor;

struct CodeBlockToken {
  std::size_t offset;
  std::size_t length;
  huxerui::Color color;
};
std::vector<CodeBlockToken> HighlightCodeBlock(
    std::string_view language, std::string_view code, bool dark);

void ConfigureSyntaxColors(ce::EditorTheme& theme);

// Calls are serialized by the provider's WorkerSequence. Send the viewport
// immediately and optionally refine it once exact cross-line state is known.
class SourceAnalysis {
 public:
  explicit SourceAnalysis(std::string language, SyntaxHighlighter syntax = {});
  ~SourceAnalysis();
  void Analyze(const ce::DecorationContext& context, const std::function<bool(ce::DecorationResult)>& publish,
               const std::function<bool()>& cancelled, std::stop_token stop = {});

 private:
  struct State;
  std::unique_ptr<State> state_;
};

} // namespace folio
