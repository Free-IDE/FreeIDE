#pragma once

#include <memory>
#include <string>
#include <string_view>

namespace folio {

struct CompiledSyntax;
using SyntaxHighlighter = std::shared_ptr<const CompiledSyntax>;

// Compiled grammars are immutable. Each editor keeps its own incremental analyzer.
SyntaxHighlighter BuiltinSyntax(std::string_view language);
SyntaxHighlighter CompileSyntaxHighlighter(const std::string& grammar, std::string_view name);

} // namespace folio
