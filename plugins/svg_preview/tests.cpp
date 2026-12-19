#include "model.h"
#include <iostream>
#include <stdexcept>
using namespace svg_preview;
void check(bool value) { if (!value) throw std::runtime_error("SVG edit failed"); }
int main() {
  std::string src = "<svg viewBox='0 0 32 32' xmlns='http://www.w3.org/2000/svg'>\r\n"
      "<!--🌲--><rect width='32' height='32' fill='red' style='fill: #0000ff; opacity:1'/>"
      "<circle id='点' cx='16' cy='16' r='5'/></svg>";
  auto scene = Render(src);
  check(scene.error.empty() && scene.nodes.size()==2 && scene.pixels.at(2)==std::byte{255});
  auto change = Recolor(scene.nodes.at(0), false, "#00ff00").value();
  src.replace(change.offset,change.length,change.text);
  auto updated = Render(src);
  check(updated.pixels.at(1)==std::byte{255} && src.find("fill='red' style='fill: #00ff00; opacity:1'")!=src.npos);
  change = Recolor(updated.nodes.at(1),true,"none").value();
  src.replace(change.offset,change.length,change.text);
  check(Render(src).nodes.at(1).stroke->value=="none");
  check(!Recolor(scene.nodes.at(1),false,"#bad\"").has_value());
  check(!Render("<svg><path></svg>").error.empty());
  check(!Render("<!DOCTYPE svg><svg/>").error.empty());
  check(!Render("<svg><image href='file:///foo'/></svg>").error.empty());
  std::cout << "SVG rendering and source edits passed\n";
}
