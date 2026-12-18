#include "source_outline.h"

#include <algorithm>
#include <cctype>
#include <string_view>

namespace folio {
namespace {
using Kind = OutlineSymbol::Kind;
using View = std::string_view;

View Trim(View s) {
  const auto start = s.find_first_not_of(" \t\r\n");
  if (start == View::npos) return {};
  return s.substr(start, s.find_last_not_of(" \t\r\n") - start + 1);
}

bool Identifier(unsigned char c) {
  return std::isalnum(c) || c == '_' || c == '$' || c >= 128;
}

View Name(View s) {
  std::size_t n = 0;
  while (n < s.size() && Identifier(s[n])) ++n;
  return s.substr(0, n);
}

View LastName(View s) {
  s = Trim(s);
  auto start = s.size();
  while (start && Identifier(s[start - 1])) --start;
  return s.substr(start);
}

// This is a lightweight declaration index. It never executes the document or
// invokes a compiler, and retains only symbol names and logical line ranges.
class OutlineBuilder {
 public:
  explicit OutlineBuilder(std::string language) : language_(std::move(language)) {}
  std::shared_ptr<OutlineIndex> result = std::make_shared<OutlineIndex>();

  void Line(View text, std::size_t line) {
    const auto trimmed = Trim(text);
    if (language_ == "markdown") {
      if (trimmed.starts_with("~~~") || trimmed.starts_with("\x60\x60\x60")) {
        if (!fence_) fence_ = trimmed.front();
        else if (fence_ == trimmed.front()) fence_ = 0;
      }
      if (fence_ || !trimmed.starts_with('#')) return;
      const auto level = trimmed.find_first_not_of('#');
      if (level > 6 || !std::isspace(static_cast<unsigned char>(trimmed[level]))) return;
      Close(level, line);
      Add(Kind::Heading, Trim(trimmed.substr(level)), line, level);
    } else if (language_ == "python") {
      if (!triple_.empty()) {
        if (text.find(triple_) != View::npos) triple_.clear();
        return;
      }
      if (trimmed.empty() || trimmed.starts_with('#')) return;
      const auto indent = text.find_first_not_of(" \t");
      Close(indent, line);
      for (View delimiter : {"\"\"\"", "''" "'"}) {
        const auto pos = text.find(delimiter);
        if (pos != View::npos && pos < text.find('#') && text.find(delimiter, pos + 3) == View::npos) triple_ = delimiter;
      }
      auto header = trimmed;
      if (header.starts_with("async ")) header = Trim(header.substr(6));
      if (header.starts_with("class ")) Add(Kind::Type, Name(Trim(header.substr(6))), line, indent);
      if (header.starts_with("def ")) Add(Kind::Function, Name(Trim(header.substr(4))), line, indent);
    } else {
      Braces(trimmed, line);
    }
  }

 private:
  struct Scope { std::size_t index, level; };
  std::string language_;
  std::vector<Scope> scopes_;
  std::size_t level_ = 0;
  std::size_t start_ = 0;
  std::string header_, triple_;
  bool comment_ = false;
  char fence_ = 0, quote_ = 0;

  void Close(std::size_t level, std::size_t end) {
    while (!scopes_.empty() && scopes_.back().level >= level) {
      result->symbols[scopes_.back().index].end = end;
      scopes_.pop_back();
    }
  }

  void Add(Kind kind, View name, std::size_t line, std::size_t level) {
    if (name.empty() || name.size() > 512 || scopes_.size() >= 64) return;
    const auto parent = scopes_.empty() ? OutlineSymbol::none : scopes_.back().index;
    result->symbols.push_back({kind, std::string(name), line, OutlineSymbol::none, parent, scopes_.size()});
    scopes_.push_back({result->symbols.size() - 1, level});
  }

  void Declaration(View header) {
    if (header.empty()) return;
    // A call with a lambda or a braced argument is not a method declaration.
    if (!scopes_.empty() && result->symbols[scopes_.back().index].kind == Kind::Function &&
        language_ != "javascript" && language_ != "typescript") return;
    const auto paren = header.find('(');
    const auto prefix = Trim(header.substr(0, paren));
    if (prefix.starts_with("namespace ") || prefix.starts_with("inline namespace ")) {
      Add(Kind::Namespace, Trim(prefix.substr(prefix.find("namespace ") + 10)), start_, level_);
      return;
    }
    if (language_ == "go" && prefix.starts_with("type ")) {
      Add(Kind::Type, Name(Trim(prefix.substr(5))), start_, level_);
      return;
    }
    for (View word : {"class ", "struct ", "interface ", "enum ", "trait ", "union ", "impl "}) {
      const auto pos = prefix.rfind(word);
      if (pos == View::npos || (pos && Identifier(prefix[pos - 1]))) continue;
      auto suffix = Trim(prefix.substr(pos + word.size()));
      if (suffix.find('>') != View::npos && suffix.find('<') == View::npos) continue;
      Add(Kind::Type, Name(suffix), start_, level_);
      return;
    }
    if (header.find("=>") != View::npos && prefix.find('=') != View::npos) {
      Add(Kind::Function, LastName(prefix.substr(0, prefix.find('='))), start_, level_);
      return;
    }
    if (paren == View::npos || header.find(')', paren) == View::npos) return;
    auto name = LastName(prefix);
    const auto before = Trim(prefix.substr(0, prefix.size() - name.size()));
    if (before.ends_with('.') || before.ends_with("->")) return;
    if (name == "func" && language_ == "go") {
      name = Name(Trim(header.substr(header.find(')', paren) + 1)));
    }
    for (View keyword : {"if", "for", "switch", "while", "catch", "match", "return", "sizeof", "alignas",
                         "requires", "synchronized", "function", "with", "decltype", "assert"}) {
      if (name == keyword) return;
    }
    if (prefix.find('=') != View::npos || prefix.ends_with("]") || prefix.starts_with("return ")) return;
    Add(Kind::Function, name, start_, level_);
  }

  void Braces(View text, std::size_t line) {
    if (!comment_ && !quote_ && text.starts_with('#')) return;
    for (std::size_t i = 0; i < text.size(); ++i) {
      const char c = text[i];
      const char next = i + 1 < text.size() ? text[i + 1] : 0;
      if (comment_) {
        if (c == '*' && next == '/') { ++i; comment_ = false; }
        continue;
      }
      if (quote_) {
        if (c == '\\') ++i;
        else if (c == quote_) quote_ = 0;
        continue;
      }
      if (c == '/' && next == '/') break;
      if (c == '/' && next == '*') { ++i; comment_ = true; continue; }
      if (c == '"' || c == '\'' || c == '\x60') { quote_ = c; continue; }
      if (c == '{') {
        ++level_;
        Declaration(Trim(header_));
        header_.clear();
      } else if (c == '}' || c == ';') {
        if (c == '}' && level_) Close(level_--, line + 1);
        header_.clear();
      } else if (header_.size() < 2048) {
        if (header_.empty()) {
          if (c == ' ' || c == '\t') continue;
          start_ = line;
        }
        header_ += c;
      }
    }
    if (quote_ != '\x60') quote_ = 0;
    if (header_.empty()) return;
    if (header_ == "public:" || header_ == "private:" || header_ == "protected:" ||
        header_.starts_with("[[") || header_.starts_with('@') || header_.size() >= 2048) header_.clear();
    else header_ += ' ';
  }
};
} // namespace

std::size_t OutlineIndex::AtLine(std::size_t line) const {
  const auto after = std::ranges::upper_bound(symbols, line, {}, &OutlineSymbol::line);
  if (after == symbols.begin()) return OutlineSymbol::none;
  auto i = static_cast<std::size_t>(after - symbols.begin() - 1);
  while (i != OutlineSymbol::none && symbols[i].end <= line) i = symbols[i].parent;
  return i;
}

bool DeferOutline(const ce::DocumentSnapshot& document) {
  return document.GetByteLength() >= 4 * 1024 * 1024 || document.GetLineCount() > 100000;
}

Outline BuildOutline(std::stop_token stop, ce::DocumentSnapshot document, std::string language) {
  if (stop.stop_requested()) return {};
  OutlineBuilder builder(language);
  if (language.empty() || language == "text" || language == "json" || language == "yaml" ||
      language == "css" || language == "html" || language == "sql" || language == "lua") return builder.result;
  // Scan shared pieces directly. Only lines crossing a piece boundary need scratch storage.
  std::string scratch;
  std::size_t line = 0;
  bool cr = false, skip = false;
  for (std::size_t pos = 0; pos < document.GetByteLength();) {
    if (stop.stop_requested()) return {};
    auto block = document.GetByteChunk(pos).substr(0, 65536);
    if (block.empty()) break;
    pos += block.size();
    while (!block.empty()) {
      if (cr && block.front() == '\n') block.remove_prefix(1);
      cr = false;
      const auto end = block.find_first_of("\r\n");
      const auto part = block.substr(0, end);
      skip |= scratch.size() + part.size() > 16384;
      if (end == View::npos) {
        if (!skip) scratch += part;
        break;
      }
      if (!skip) {
        if (scratch.empty()) builder.Line(part, line);
        else { scratch += part; builder.Line(scratch, line); }
      }
      ++line;
      skip = false;
      scratch.clear();
      cr = block[end] == '\r';
      block.remove_prefix(end + 1);
    }
  }
  if (!skip && !scratch.empty()) builder.Line(scratch, line);
  return builder.result;
}

} // namespace folio
