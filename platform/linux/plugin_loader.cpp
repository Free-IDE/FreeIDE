#include <array>
#include <cerrno>
#include <charconv>
#include <cstdlib>
#include <dlfcn.h>
#include <fcntl.h>
#include <string_view>
#include <sys/stat.h>
#include <unistd.h>

extern "C" void* __real_dlopen(const char*, int);

namespace {

// Some Linux containers can read the verified module but cannot map /proc/self/fd.
// Keep using the descriptor held by PluginKit. Never reopen the original pathname.
bool CopyModule(int source, int target, off_t size) {
  std::array<char, 32768> buffer;
  for (off_t offset = 0; offset < size;) {
    const auto count = pread(source, buffer.data(), buffer.size(), offset);
    if (count < 0 && errno == EINTR) continue;
    if (count <= 0 || count > size - offset) return false;
    for (ssize_t pos = 0; pos < count;) {
      const auto written = write(target, buffer.data() + pos, count - pos);
      if (written < 0 && errno == EINTR) continue;
      if (written <= 0) return false;
      pos += written;
    }
    offset += count;
  }
  return true;
}

} // namespace

extern "C" void* __wrap_dlopen(const char* path, int flags) {
  auto* module = __real_dlopen(path, flags);
  if (module || !path || flags != (RTLD_NOW | RTLD_LOCAL)) return module;
  constexpr std::string_view prefix = "/proc/self/fd/";
  const std::string_view name(path);
  if (!name.starts_with(prefix)) return nullptr;
  int source = -1;
  const auto end = name.data() + name.size();
  const auto parsed = std::from_chars(name.data() + prefix.size(), end, source);
  struct stat info {};
  if (parsed.ec != std::errc{} || parsed.ptr != end || source < 0 ||
      fstat(source, &info) != 0 || !S_ISREG(info.st_mode) || info.st_size <= 0) return nullptr;

  char temporary[] = "/tmp/freeide-module-XXXXXX.so";
  const int file = mkostemps(temporary, 3, O_CLOEXEC);
  if (file < 0) return nullptr;
  const bool copied = CopyModule(source, file, info.st_size) && fchmod(file, S_IRUSR) == 0;
  if (close(file) == 0 && copied) {
    dlerror();
    module = __real_dlopen(temporary, flags);
  }
  unlink(temporary);
  return module;
}
