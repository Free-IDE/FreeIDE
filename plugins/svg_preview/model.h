#pragma once
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace svg_preview {
struct Paint {
  std::size_t offset = 0;
  std::string value;
};
struct Node {
  std::string label;
  std::size_t insert;
  std::optional<Paint> fill, stroke;
};
struct Change {
  std::size_t offset, length;
  std::string text;
};
struct Scene {
  std::vector<Node> nodes;
  int width = 0, height = 0;
  std::vector<std::byte> pixels;
  std::string error;
};
Scene Render(const std::string& source);
std::optional<Change> Recolor(const Node& node, bool stroke, std::string color);
} // namespace svg_preview
