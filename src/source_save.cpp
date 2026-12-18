#include "source_save.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <span>

namespace folio {
namespace {
std::string StageName() {
  static std::atomic<unsigned> serial{0};
  return ".freeide-" + std::to_string(std::chrono::system_clock::now().time_since_epoch().count()) +
      "-" + std::to_string(serial.fetch_add(1, std::memory_order_relaxed));
}
} // namespace

using namespace huxerui;

IoResult<void> CommitSourceFile(const File& target, const codeeditor::DocumentSnapshot& expected,
                                const codeeditor::DocumentSnapshot& text) {
  const auto parent = target.Parent();
  if (!parent) return IoResult<void>::Failure({IoErrorCode::Unsupported, "The file has no parent directory"});

  const auto staged = parent->Child(StageName() + ".tmp");
  auto output = staged.OpenRandomAccess(FileAccessMode::WriteOnly, FileOpenMode::CreateNew);
  if (!output.Succeeded()) return IoResult<void>::Failure(output.Error());
  auto written = IoResult<void>::Success();
  for (std::size_t offset = 0; offset < text.GetByteLength() && written.Succeeded();) {
    const auto chunk = text.GetByteChunk(offset);
    written = output.Value().WriteAt(offset, std::as_bytes(std::span(chunk)));
    offset += chunk.size();
  }
  const auto closed = output.Value().Close();
  if (!written.Succeeded() || !closed.Succeeded()) {
    (void)staged.Delete();
    return written.Succeeded() ? closed : written;
  }
  const auto verify = [&]() -> IoResult<void> {
    auto input = target.OpenRead();
    if (!input.Succeeded()) return IoResult<void>::Failure(input.Error());
    std::array<std::byte, 64 * 1024> buffer;
    std::size_t offset = 0;
    while (true) {
      const auto chunk = expected.GetByteChunk(offset);
      const auto count = chunk.empty() ? 1 : std::min(chunk.size(), buffer.size());
      auto read = input.Value().Read(std::span(buffer).first(count));
      if (!read.Succeeded()) return IoResult<void>::Failure(read.Error());
      if (!read.Value() && chunk.empty()) return IoResult<void>::Success();
      if (!read.Value() || chunk.substr(0, read.Value()) !=
                               std::string_view(reinterpret_cast<const char*>(buffer.data()), read.Value())) {
        return IoResult<void>::Failure({IoErrorCode::AlreadyExists, "The original file changed outside " FREEIDE_APP_NAME});
      }
      offset += read.Value();
    }
  }();
  if (!verify.Succeeded()) {
    (void)staged.Delete();
    return verify;
  }
#if !defined(_WIN32) && !defined(__EMSCRIPTEN__)
  // Replacing a source file must preserve its executable and access bits.
  const auto path = [](const File& file) {
    const auto utf8 = file.Path();
    return std::filesystem::path(std::u8string(utf8.begin(), utf8.end()));
  };
  std::error_code error;
  const auto permissions = std::filesystem::status(path(target), error).permissions();
  if (!error) std::filesystem::permissions(path(staged), permissions, error);
  if (error) {
    (void)staged.Delete();
    return IoResult<void>::Failure({IoErrorCode::Io, error.message()});
  }
#endif
  if (!staged.MoveTo(target, true)) {
    (void)staged.Delete();
    return IoResult<void>::Failure({IoErrorCode::Io, "Could not commit " + target.Name()});
  }
  return IoResult<void>::Success();
}

} // namespace folio
