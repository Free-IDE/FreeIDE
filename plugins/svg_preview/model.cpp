#include "model.h"
#include <expat.h>
#include <lunasvg.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <cctype>
#include <memory>

namespace svg_preview {
namespace {
using namespace std::literals;
std::string_view Trim(std::string_view s) {
  while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) s.remove_prefix(1);
  while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.remove_suffix(1);
  return s;
}

// Expat validates XML and locates start tags. Keep exact source byte ranges
// so comments, quoting, whitespace and unrelated attributes survive edits.
struct Parser {
  XML_Parser xml;
  const std::string& source;
  Scene& scene;
  int depth = 0;
  std::size_t count = 0;
  void Stop(const char* reason) {
    scene.error = reason;
    XML_StopParser(xml, XML_FALSE);
  }
  void Start(std::string_view name, const char** attrs) {
    if (++depth > 80 || ++count > 12000) return Stop("limit");
    if (depth == 1 && name != "svg") return Stop("xml");
    if (name == "image" || name == "script" || name == "foreignObject") return Stop("external");
    constexpr std::string_view shapes[] = {"path", "circle", "ellipse", "rect", "polygon", "polyline",
                                           "line", "text", "tspan", "g", "use"};
    if (std::ranges::find(shapes, name) == std::end(shapes)) return;
    const auto start = static_cast<std::size_t>(XML_GetCurrentByteIndex(xml));
    auto tag = std::string_view(source).substr(start, XML_GetCurrentByteCount(xml));
    if (tag.empty() || tag.back() != '>') return Stop("xml");
    std::string id;
    for (; *attrs; attrs += 2) if (attrs[0] == "id"sv) id = attrs[1];
    Node node{std::string(name) + (id.empty() ? " · " + std::to_string(scene.nodes.size()+1) : "  #" + id),
              start + name.size() + 1};
    const auto paint = [&](std::string_view value) {
      return Paint{static_cast<std::size_t>(value.data() - source.data()), std::string(value)};
    };
    std::string_view style;
    tag.remove_prefix(name.size()+1);
    while (!(tag = Trim(tag)).empty() && tag.front() != '/' && tag.front() != '>') {
      auto equal = tag.find('=');
      if (equal == tag.npos) return Stop("xml");
      const auto key = Trim(tag.substr(0, equal));
      tag = Trim(tag.substr(equal+1));
      if (tag.empty()) return Stop("xml");
      auto end = tag.find(tag.front(), 1);
      if (end == tag.npos) return Stop("xml");
      auto value = tag.substr(1, end-1);
      if (key == "fill") node.fill = paint(value);
      if (key == "stroke") node.stroke = paint(value);
      if (key == "style") style = value;
      tag.remove_prefix(end+1);
    }
    // Inline declarations have priority over presentation attributes.
    while (!style.empty()) {
      auto semi = style.find(';');
      auto declaration = style.substr(0, semi);
      auto colon = declaration.find(':');
      if (colon != declaration.npos) {
        auto key = Trim(declaration.substr(0, colon));
        auto value = Trim(declaration.substr(colon+1));
        if (value.ends_with("!important")) value = Trim(value.substr(0, value.size()-10));
        if (key == "fill") node.fill = paint(value);
        if (key == "stroke") node.stroke = paint(value);
      }
      if (semi == style.npos) break;
      style.remove_prefix(semi+1);
    }
    scene.nodes.push_back(std::move(node));
  }
};
} // namespace

Scene Render(const std::string& source) {
  if (source.size() > 4*1024*1024) return {.error="limit"};
  Scene scene;
  std::unique_ptr<XML_ParserStruct, decltype(&XML_ParserFree)> xml(XML_ParserCreate("UTF-8"), XML_ParserFree);
  if (!xml) return {.error="xml"};
  Parser parser{xml.get(), source, scene};
  XML_SetUserData(xml.get(), &parser);
  XML_SetStartDoctypeDeclHandler(xml.get(), [](void* p, const char*, const char*, const char*, int) {
    static_cast<Parser*>(p)->Stop("external");
  });
  XML_SetElementHandler(xml.get(), [](void* p, const char* name, const char** attrs) {
    auto& parser = *static_cast<Parser*>(p);
    try { parser.Start(name, attrs); } catch (...) { parser.Stop("xml"); }
  }, [](void* p, const char*) { --static_cast<Parser*>(p)->depth; });
  if (XML_Parse(xml.get(), source.data(), static_cast<int>(source.size()), XML_TRUE) != XML_STATUS_OK)
    return {.error=scene.error.empty() ? "xml" : scene.error};
  auto doc = lunasvg::Document::loadFromData(source);
  if (!doc) return {.error="xml"};
  const double w = doc->width(), h = doc->height();
  if (!(w > 0 && h > 0 && std::isfinite(w) && std::isfinite(h))) return {.error="size"};
  const auto longest = std::max(w, h);
  scene.width = std::max(1, static_cast<int>(std::round(w/longest*1024)));
  scene.height = std::max(1, static_cast<int>(std::round(h/longest*1024)));
  auto bitmap = doc->renderToBitmap(scene.width, scene.height);
  if (!bitmap.data()) return {.error="size"};
  bitmap.convertToRGBA();
  scene.pixels.resize(scene.width * scene.height * 4);
  for (int y = 0; y < scene.height; ++y)
    std::memcpy(scene.pixels.data() + y*scene.width*4, bitmap.data() + y*bitmap.stride(), scene.width*4);
  return scene;
}

std::optional<Change> Recolor(const Node& node, bool stroke, std::string color) {
  if (color != "none" && ((color.size() != 4 && color.size() != 7) || color.front() != '#' ||
      color.find_first_not_of("0123456789abcdefABCDEF", 1) != color.npos)) return {};
  const auto& paint = stroke ? node.stroke : node.fill;
  if (paint) return Change{paint->offset, paint->value.size(), std::move(color)};
  return Change{node.insert, 0, std::string(stroke ? " stroke=\"" : " fill=\"") + color + "\""};
}
} // namespace svg_preview
