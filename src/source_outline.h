#pragma once

#include "document_content.h"

#include <stop_token>
#include <vector>

namespace folio {

struct OutlineSymbol {
  enum class Kind { Namespace, Type, Function, Heading };
  static constexpr std::size_t none = std::string::npos;
  Kind kind;
  std::string name;
  std::size_t line, end, parent, depth;
};

struct OutlineIndex {
  std::vector<OutlineSymbol> symbols;
  std::size_t AtLine(std::size_t line) const;
};

using Outline = std::shared_ptr<const OutlineIndex>;
Outline BuildOutline(std::stop_token stop, ce::DocumentSnapshot document, std::string language);
bool DeferOutline(const ce::DocumentSnapshot& document);

} // namespace folio
