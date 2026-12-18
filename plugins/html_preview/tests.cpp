#include "page.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <chrono>

int main() {
  using html_preview::Prepare;
  namespace fs = std::filesystem;
  auto require = [](bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
  };
  const auto base = fs::temp_directory_path() / ("freeide-html-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
  require(fs::create_directory(base), "temp directory");
  const auto root = base / "web";
  fs::create_directory(root);
  std::ofstream(root / "app demo.css") << "body{color:blue}";
  std::ofstream(root / "sample.png") << "png";
  std::ofstream(base / "secret.css") << "outside";
  std::error_code ec;
  fs::create_symlink(base / "secret.css", root / "escape.css", ec);
#ifndef _WIN32
  require(!ec, "symlink fixture");
#endif
  const std::string source = R"(<title>示例 &amp; test</title>
    <link rel="stylesheet" href="./app%20demo.css?1"><script>bad()</script>
    <h1>Unsaved</h1><p>Hello <b>world</b></p><img src="sample.png">
    <iframe src="https://example.org"></iframe>)";
  auto browser = Prepare(source, root.string(), true);
  require(browser.title == "示例 & test" && browser.html.contains("Unsaved"), "editor snapshot");
  require(browser.html.contains("data:text/css;base64,") && browser.html.contains("data:image/png;base64,cG5n"), "assets");
  require(!browser.html.contains("bad()") && !browser.html.contains("example.org"), "active content");
  auto basic = Prepare(source, root.string(), false);
  require(basic.blocks.size() == 3 && basic.blocks[0].heading == 1 &&
          basic.blocks[1].text == "Hello world" && basic.blocks[2].image == "png", "basic preview");
  for (auto path : {"app%20demo.css%00.txt", "../secret.css", "%2e%2e/secret.css", "escape.css", "https://example.org/x.css"}) {
    auto page = Prepare(std::string("<link rel=stylesheet href='") + path + "'>", root.string(), true);
    require(!page.html.contains("data:text/css"), "resource scope");
  }
  require(Prepare(std::string(2097153, 'x'), "", true).limited, "document limit");
  require(Prepare("", "", true).html.empty(), "empty");
  fs::remove_all(base);
}
