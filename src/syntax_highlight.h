#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

#include <huxerui/text.h>
#include <huxerui/color.h>

namespace folio {

/// Foreground color for a half-open UTF-16 range in source text.
struct SyntaxHighlight {
  huxerui::TextRange range;
  huxerui::Color foreground;
};

/// SweetLine state at the start of the next logical line, private to one analysis pass.
struct SyntaxState {
  std::int32_t id = 0;
};

/// Analyzes one UTF-8 line and advances the lexical state. Results use line-relative UTF-16 offsets.
using SyntaxHighlighter = std::function<std::vector<SyntaxHighlight>(
    const std::string& line, std::string_view language, huxerui::Color background, SyntaxState& state)>;

inline constexpr std::size_t max_syntax_line_bytes = 2048;

/// A language available in the syntax menu and understood by the highlighter.
struct SyntaxLanguage {
  std::string id;                  ///< Unique lowercase identifier, such as "python". "text" is reserved.
  std::string label;               ///< Display name.
  std::vector<std::string> aliases; ///< Lowercase alternative identifiers recognized as the language.
};

/// Catalog and highlighter for built-in syntaxes. Plain text is always available.
struct SyntaxPresentation {
  /// Menu order. Each ID and alias identifies one language within the catalog.
  std::vector<SyntaxLanguage> languages;
  /// Optional syntax coloring. An empty function displays uncolored code.
  SyntaxHighlighter highlight;
};

/// Returns the built-in SweetLine catalog and highlighter with process lifetime.
/// Unknown languages and oversized lines display as plain text.
const SyntaxPresentation& DefaultSyntaxPresentation();

/// Compiles a standalone SweetLine JSON grammar. The result can be shared across threads.
/// Invalid grammars raise std::invalid_argument.
SyntaxHighlighter CompileSyntaxHighlighter(std::string grammar, std::string name);

} // namespace folio
