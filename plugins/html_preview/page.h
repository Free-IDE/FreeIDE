#pragma once
#include <string>
#include <vector>

namespace html_preview {
struct Block {
  std::string text;
  int heading = 0;
  std::string image;
};
struct Page {
  std::string title;
  std::string html;
  std::vector<Block> blocks;
  bool limited = false;
};
Page Prepare(const std::string& source, const std::string& directory, bool browser);
} // namespace html_preview
