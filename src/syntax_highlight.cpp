#include "source_highlight.h"

#include <atomic>

#include <algorithm>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>

#include <sweetline/sweetline.h>

namespace folio {
namespace {

struct SyntaxProfile {
  struct {
    std::string_view id;
    std::string_view label;
  } language;
  std::string_view syntax;
};

#include "freeide_syntax_profiles.inc"

std::optional<huxerui::Color> TokenColor(std::string_view name, bool dark) {
  using huxerui::Color;
  if (name == "keyword" || name == "preprocessor" || name == "macro") {
    return dark ? Color::Rgb(218, 178, 255) : Color::Rgb(105, 48, 149);
  }
  if (name == "string" || name == "character" || name == "escape") {
    return dark ? Color::Rgb(164, 214, 162) : Color::Rgb(36, 104, 54);
  }
  if (name == "number" || name == "constant") {
    return dark ? Color::Rgb(255, 193, 137) : Color::Rgb(151, 64, 15);
  }
  if (name == "comment") {
    return dark ? Color::Rgb(166, 174, 186) : Color::Rgb(88, 98, 113);
  }
  if (name == "class" || name == "type" || name == "annotation" || name == "function" ||
      name == "method" || name == "builtin" || name == "selector" || name == "url") {
    return dark ? Color::Rgb(143, 204, 251) : Color::Rgb(25, 91, 148);
  }
  return std::nullopt;
}

constexpr const char* style_names[] = {
    "keyword", "preprocessor", "macro", "string", "character", "escape", "number", "constant", "comment",
    "class", "type", "annotation", "function", "builtin", "selector", "url", "method"};
constexpr std::uint32_t style_base = 0x01000000U;

std::uint32_t CountBreaks(std::string_view text) {
  std::uint32_t breaks = 0;
  for (std::size_t i = 0; i < text.size(); ++i) {
    if (text[i] == '\r' || text[i] == '\n') ++breaks;
    if (text[i] == '\r' && i + 1 < text.size() && text[i + 1] == '\n') ++i;
  }
  return breaks;
}

class SnapshotLines final : public sweetline::LineSource {
 public:
  ce::DocumentSnapshot document;

  std::uint32_t lineCount() const override {
    return static_cast<std::uint32_t>(std::min<std::size_t>(document.GetLineCount(), UINT32_MAX));
  }

  bool readLine(std::uint32_t line, std::string_view& view, std::string& scratch) const override {
    if (line >= lineCount()) return false;
    constexpr std::size_t limit = 24576;
    scratch = document.GetLineColumns(line) > limit ? document.GetLineSlice(line, 0, limit)
                                                    : document.GetLineText(line);
    view = scratch;
    return true;
  }
};

} // namespace

void ConfigureSyntaxColors(ce::EditorTheme& theme) {
  const auto bg = theme.background_color;
  const bool dark = 0.2126F * bg.red + 0.7152F * bg.green + 0.0722F * bg.blue < 0.5F;
  for (std::uint32_t i = 0; i < std::size(style_names); ++i) {
    if (auto color = TokenColor(style_names[i], dark)) {
      theme.text_styles.insert_or_assign(style_base + i + 1, ce::EditorTextStyle{*color});
    }
  }
}

struct CompiledSyntax {
  sweetline::Engine engine;
  std::shared_ptr<const sweetline::Syntax> syntax;
};

SyntaxHighlighter CompileSyntaxHighlighter(const std::string& grammar, std::string_view name) {
  auto compiled = std::make_shared<CompiledSyntax>();
  for (std::uint32_t i = 0; i < std::size(style_names); ++i) compiled->engine.registerStyle(style_names[i], i + 1);
  try {
    compiled->syntax = compiled->engine.compileJson(grammar);
  } catch (const sweetline::SyntaxCompileError& error) {
    throw std::invalid_argument(error.what());
  }
  if (!compiled->syntax || compiled->syntax->name() != name) {
    throw std::invalid_argument("The syntax name does not match the grammar");
  }
  return compiled;
}

SyntaxHighlighter BuiltinSyntax(std::string_view language) {
  static std::mutex mutex;
  static std::unordered_map<std::string_view, SyntaxHighlighter> cache;
  const auto profile = std::ranges::find_if(profiles, [&](const auto& p) { return p.language.id == language; });
  if (profile == std::end(profiles)) return {};
  const std::scoped_lock lock(mutex);
  auto& compiled = cache[profile->language.id];
  if (!compiled) compiled = CompileSyntaxHighlighter(std::string(profile->syntax), language);
  return compiled;
}

struct SourceAnalysis::State {
  std::string language;
  SyntaxHighlighter grammar;
  std::shared_ptr<SnapshotLines> lines = std::make_shared<SnapshotLines>();
  std::unique_ptr<sweetline::Analyzer> analyzer;
  sweetline::HighlightResult tokens;
  std::uint64_t generation = 0;
  std::uint64_t revision = 0;

  void Update(const ce::DecorationContext& context, const std::atomic<bool>& cancelled) {
    lines->document = context.document;
    const bool same = analyzer && context.document_generation == generation;
    if (same && revision == context.text_revision) return;
    if (same && revision == context.previous_text_revision && !context.text_changes.empty()) {
      std::vector<sweetline::LineEdit> edits;
      edits.reserve(context.text_changes.size());
      for (const auto& change : context.text_changes) {
        const auto start = static_cast<std::uint32_t>(change.range.start.line);
        edits.push_back({start, static_cast<std::uint32_t>(change.range.end.line), start + CountBreaks(change.new_text)});
      }
      analyzer->applyEdits(edits.data(), edits.size(), {32, 0, 2000, &cancelled});
    } else {
      // A cancelled request may have consumed an intervening edit batch.
      analyzer = grammar->engine.createAnalyzer(grammar->syntax, lines,
          {.max_line_bytes = 16384, .enable_indent_guides = false, .enable_bracket_pairs = false});
    }
    generation = context.document_generation;
    revision = context.text_revision;
  }

  ce::DecorationResult Decorations() const {
    ce::DecorationResult result;
    auto& spans = result.syntax_spans;
    spans.mode = ce::ApplyMode::ReplaceRange;
    for (std::size_t i = 0; i < tokens.lines.size(); ++i) {
      for (const auto& token : tokens.tokensOfLine(i)) {
        if (!token.length || token.style_id <= 0 || token.style_id > static_cast<int>(std::size(style_names))) continue;
        spans.values[tokens.start_line + i].push_back({token.start, token.length, style_base + token.style_id});
      }
    }
    return result;
  }
};

SourceAnalysis::SourceAnalysis(std::string language, SyntaxHighlighter syntax) : state_(std::make_unique<State>()) {
  state_->language = std::move(language);
  state_->grammar = std::move(syntax);
}

SourceAnalysis::~SourceAnalysis() = default;

void SourceAnalysis::Analyze(const ce::DecorationContext& context,
                             const std::function<bool(ce::DecorationResult)>& publish,
                             const std::function<bool()>& cancelled, std::stop_token stop) {
  auto& state = *state_;
  const auto visible = context.visible_line_range;
  if (!context.document.IsValid() || visible.isEmpty() || stop.stop_requested() || cancelled()) return;
  if (!state.grammar) state.grammar = BuiltinSyntax(state.language);
  if (!state.grammar) {
    ce::DecorationResult plain;
    plain.syntax_spans.mode = ce::ApplyMode::ReplaceAll;
    publish(std::move(plain));
    return;
  }
  std::atomic<bool> halted{false};
  std::stop_callback on_stop(stop, [&] { halted.store(true); });
  state.Update(context, halted);
  if (halted || cancelled()) return;
  const auto start = static_cast<std::uint32_t>(visible.start);
  const auto count = static_cast<std::uint32_t>(visible.length());
  sweetline::HighlightQueryOptions options{sweetline::ColumnUnit::UTF16_CODE_UNITS,
                                         sweetline::HighlightMode::APPROXIMATE, {0, 0, 6000, &halted}};
  state.analyzer->queryHighlight(start, count, state.tokens, options);
  if (halted || cancelled() || !publish(state.Decorations()) || !state.tokens.is_approximate) return;

  // As in CodeEditor Preview, limit convergence work per jump and retain the frontier.
  for (int pass = 0; pass < 16 && !halted && !cancelled(); ++pass) {
    const auto progress = state.analyzer->advanceHighlight(visible.end, {0, 0, 15000, &halted});
    if (progress.status == sweetline::AdvanceStatus::CANCELLED) return;
    if (progress.exact_frontier_line <= static_cast<std::uint32_t>(visible.end)) continue;
    options.mode = sweetline::HighlightMode::EXACT;
    state.analyzer->queryHighlight(start, count, state.tokens, options);
    if (!halted && !cancelled() && !state.tokens.is_approximate) publish(state.Decorations());
    break;
  }
}

} // namespace folio
