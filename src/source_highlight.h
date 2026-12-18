#pragma once

#include <cmath>
#include <map>

#include <huxerui/codeeditor.h>

#include "syntax_highlight.h"

namespace folio {

namespace ce = huxerui::codeeditor;

struct SourceHighlightResult {
  ce::DecorationResult decorations;
  std::map<std::uint32_t, ce::EditorTextStyle> styles;
};

inline SourceHighlightResult HighlightSource(const ce::DocumentSnapshot& document, ce::IntRange visible,
                                             const SyntaxHighlighter& highlight, std::string_view language,
                                             huxerui::Color background, const std::function<bool()>& cancelled) {
  SourceHighlightResult result;
  auto& spans = result.decorations.syntax_spans;
  spans.mode = ce::ApplyMode::ReplaceRange;
  if (!highlight || visible.isEmpty()) return result;

  // Preserve full context in small files. Bound the work on distant jumps in large documents.
  constexpr std::size_t lookback = 64;
  const auto first = static_cast<std::size_t>(visible.start);
  const auto last = static_cast<std::size_t>(visible.end);
  const auto start = first > lookback && document.GetByteLength() > 64 * 1024 ? first - lookback : 0;
  SyntaxState state;
  for (auto row = start; row <= last; ++row) {
    if (cancelled()) return {};
    // UTF-16 column count is a lower bound on UTF-8 bytes. Avoid copying huge lines.
    if (document.GetLineColumns(row) > max_syntax_line_bytes) {
      // The state after an arbitrary prefix is unknowable. Reset it so one pathological row
      // cannot disable syntax coloring on every following visible line.
      state = {};
      continue;
    }
    const auto text = document.GetLineText(row);
    if (text.size() > max_syntax_line_bytes) {
      state = {};
      continue;
    }
    const auto highlights = highlight(text, language, background, state);
    if (row < first) continue;
    for (const auto& [range, color] : highlights) {
      const auto channel = [](float value) { return static_cast<std::uint32_t>(std::lround(value * 255.0F)); };
      const auto id = 0x01000000U | (channel(color.red) << 16U) | (channel(color.green) << 8U) | channel(color.blue);
      result.styles.try_emplace(id, ce::EditorTextStyle{color});
      spans.values[row].push_back({static_cast<std::uint32_t>(range.start),
                                   static_cast<std::uint32_t>(range.end - range.start), id});
    }
  }
  return result;
}

} // namespace folio
