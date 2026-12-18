#include "page.h"

#include <libxml/uri.h>
#include <cstdint>
#include <libxml/HTMLparser.h>
#include <libxml/HTMLtree.h>

#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string_view>

namespace html_preview {
namespace {
namespace fs = std::filesystem;

std::string Take(xmlChar* value) {
  if (!value) return {};
  std::string result(reinterpret_cast<char*>(value));
  xmlFree(value);
  return result;
}

std::string Attribute(xmlNode* node, const char* name) {
  return Take(xmlGetProp(node, BAD_CAST name));
}

std::string Base64(std::string_view data) {
  constexpr char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  std::string result;
  result.reserve((data.size() + 2) / 3 * 4);
  unsigned bits = 0;
  unsigned count = 0;
  for (unsigned char byte : data) {
    bits = (bits << 8) | byte;
    count += 8;
    while (count >= 6) {
      count -= 6;
      result += alphabet[(bits >> count) & 63];
    }
  }
  if (count) result += alphabet[(bits << (6 - count)) & 63];
  while (result.size() % 4) result += '=';
  return result;
}

struct Resources {
  std::string directory;
  unsigned count = 0;
  size_t remaining = 8 * 1024 * 1024;

  std::string Read(std::string path, bool css, std::string& mime) {
    if (directory.empty() || path.empty() || path.size() > 4096 || count >= 40) return {};
    path = path.substr(0, path.find_first_of("?#"));
    if (path.find("%00") != path.npos || path.find('\0') != path.npos) return {};
    std::unique_ptr<char, xmlFreeFunc> decoded(xmlURIUnescapeString(path.c_str(), 0, nullptr), xmlFree);
    if (!decoded || strpbrk(decoded.get(), ":\\")) return {};
    const auto name = fs::u8path(decoded.get());
    if (name.is_absolute()) return {};
    auto ext = name.extension().string();
    for (char& c : ext) if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    if (css && ext == ".css") mime = "text/css";
    else if (!css && (ext == ".jpg" || ext == ".jpeg")) mime = "image/jpeg";
    else if (!css && (ext == ".png" || ext == ".webp" || ext == ".gif")) mime = "image/" + ext.substr(1);
    else return {};

    ++count;
    std::error_code error;
    const auto root = fs::canonical(fs::u8path(directory), error);
    if (error) return {};
    const auto file = fs::canonical(root / name, error);
    if (error) return {};
    const auto relative = file.lexically_relative(root);
    if (relative.empty() || *relative.begin() == ".." || !fs::is_regular_file(file, error)) return {};
    const auto size = fs::file_size(file, error);
    if (error || !size || size > remaining || size > 4 * 1024 * 1024) return {};
    std::string data(size, '\0');
    if (!std::ifstream(file, std::ios::binary).read(data.data(), size)) return {};
    remaining -= size;
    return data;
  }
};

struct Builder {
  Resources resources;
  bool browser;
  Page page;
  Block current;
  int level = 0;

  void Flush() {
    if (!current.text.empty() || !current.image.empty()) {
      page.blocks.push_back(std::move(current));
      current = {};
    }
  }

  void Visit(xmlNode* node) {
    while (node) {
      auto* next = node->next;
      if (page.blocks.size() >= 1500) {
        page.limited = true;
        return;
      }
      if (node->type == XML_ELEMENT_NODE) {
        const std::string_view tag(reinterpret_cast<const char*>(node->name));
        const bool sheet = tag == "link" && xmlStrcasecmp(BAD_CAST Attribute(node, "rel").c_str(), BAD_CAST "stylesheet") == 0;
        if (tag == "title") page.title = Take(xmlNodeGetContent(node));
        if (tag == "script" || tag == "base" || tag == "meta" || tag == "iframe" || tag == "object" ||
            tag == "embed" || (tag == "link" && !sheet)) {
          xmlUnlinkNode(node);
          xmlFreeNode(node);
        } else if (tag == "img" || sheet) {
          std::string mime;
          const auto key = sheet ? "href" : "src";
          const auto src = Attribute(node, key);
          auto data = resources.Read(src, sheet, mime);
          if (browser) {
            xmlUnsetProp(node, BAD_CAST "srcset");
            if (!data.empty()) {
              const auto uri = "data:" + mime + ";base64," + Base64(data);
              xmlSetProp(node, BAD_CAST key, BAD_CAST uri.c_str());
            } else if (!src.starts_with("data:")) xmlUnsetProp(node, BAD_CAST key);
          } else if (!sheet) {
            Flush();
            current = {Attribute(node, "alt"), 0, std::move(data)};
            Flush();
          }
        } else if (tag != "title" && tag != "style") {
          const bool heading = tag.size() == 2 && tag[0] == 'h' && tag[1] >= '1' && tag[1] <= '6';
          const bool block = heading || tag == "p" || tag == "div" || tag == "li" || tag == "br" ||
              tag == "section" || tag == "article" || tag == "tr" || tag == "pre" || tag == "hr";
          if (block) Flush();
          const auto previous = level;
          if (heading) level = tag[1] - '0';
          if (!browser && tag == "li") current.text = "• ";
          Visit(node->children);
          level = previous;
          if (block) Flush();
        }
      } else if (!browser && node->type == XML_TEXT_NODE && !xmlIsBlankNode(node)) {
        current.heading = level;
        current.text += reinterpret_cast<const char*>(node->content);
      }
      node = next;
    }
  }
};
} // namespace

Page Prepare(const std::string& source, const std::string& directory, bool browser) {
  if (source.size() > 2 * 1024 * 1024) return {.limited = true};
  if (source.empty()) return {};
  std::unique_ptr<xmlDoc, decltype(&xmlFreeDoc)> doc(
      htmlReadMemory(source.data(), source.size(), nullptr, "UTF-8",
                     HTML_PARSE_NONET | HTML_PARSE_NOERROR | HTML_PARSE_NOWARNING | HTML_PARSE_NODEFDTD),
      xmlFreeDoc);
  if (!doc) return {};
  Builder builder{{directory}, browser};
  auto* root = xmlDocGetRootElement(doc.get());
  builder.Visit(root);
  builder.Flush();
  root = xmlDocGetRootElement(doc.get());
  if (browser && root) {
    // Install policy before any authored content, including malformed head tags.
    builder.page.html = R"(<!doctype html><meta charset="utf-8"><meta http-equiv="Content-Security-Policy" content="default-src 'none'; style-src 'unsafe-inline' data:; img-src data:; font-src data:; form-action 'none'; base-uri 'none'"><meta http-equiv="x-dns-prefetch-control" content="off">)";
    std::unique_ptr<xmlBuffer, decltype(&xmlBufferFree)> buffer(xmlBufferCreate(), xmlBufferFree);
    if (buffer && htmlNodeDump(buffer.get(), doc.get(), root) >= 0)
      builder.page.html += reinterpret_cast<const char*>(xmlBufferContent(buffer.get()));
  }
  return std::move(builder.page);
}
} // namespace html_preview
