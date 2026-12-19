#include <freeide_editor_provider.h>
#include <huxerui/huxerui.h>
#include <huxerui/webview.h>

#include <chrono>
#include <cstdlib>
#include <fstream>
#ifdef _WIN32
#include <filesystem>
#include <windows.h>
#endif
#include <string_view>

namespace folio {
namespace {
using namespace huxerui;
using namespace std::chrono_literals;
using Page = std::shared_ptr<const std::string>;

[[huxerui::composable]]
View Browser(Page page) {
  const auto controller = UseWebViewController();
  const auto failure = UseState(std::string{});
  const bool zh = UseEnvironment<Locale>().LanguageTag().starts_with("zh");
  Lifecycle([tasks = UseTaskScope(), controller, page, failure] {
    auto load = tasks.Launch([controller, page, failure]() -> Task<void> {
      // Native controls connect after the first layout.
      for (int i = 0; i < 200 && !controller.IsConnected(); ++i) co_await Delay(25ms);
      if (!controller.LoadHtml({.content = *page})) failure = std::string("webview/not-connected");
    });
    return [load] { load.Cancel(); };
  }, page);

  return Column{
    failure.Get().empty() ? View{} :
        View(Text((zh ? "网页加载失败，可切换到简化预览。 " : "Page load failed. Try basic preview. ") +
                  failure.Get()).With(Padding(8.0F))),
    WebView({.java_script_enabled = false}, controller)
        .On<WebViewEvents::NavigationRequested>([](const WebViewNavigationRequest& request) {
          return request.url == "about:blank" || request.url.starts_with("about:blank#");
        })
        .On<WebViewEvents::LoadFailed>([failure](const WebViewLoadError& error) {
          failure = error.code.empty() ? std::string("webview/load-failed") : error.code;
        })
        .On<WebViewEvents::LoadFinished>([failure](const WebViewNavigationState&) { failure = std::string{}; })
        .With(Grow(), ClipChildren()),
  }.With(Grow(), CrossAlign(CrossAxisAlignment::Stretch));
}

bool BrowserAvailable() {
#if defined(_WIN32)
  // WebView2 otherwise tries to create the profile beside the installed executable.
  constexpr auto variable = L"WEBVIEW2_USER_DATA_FOLDER";
  if (GetEnvironmentVariableW(variable, nullptr, 0) != 0) return true;
  const auto size = GetEnvironmentVariableW(L"LOCALAPPDATA", nullptr, 0);
  if (!size) return false;
  std::wstring local(size, L'\0');
  const auto written = GetEnvironmentVariableW(L"LOCALAPPDATA", local.data(), size);
  if (!written || written >= size) return false;
  local.resize(written);
  const auto profile = std::filesystem::path(local) / L"FreeIDE" / L"WebView2";
  std::error_code error;
  std::filesystem::create_directories(profile, error);
  return !error && SetEnvironmentVariableW(variable, profile.c_str()) != 0;
#elif defined(__linux__)
  // In restricted Linux containers bubblewrap may abort the entire host
  // before WebKit can emit LoadFailed. Never change the sandbox setting here.
  const auto* override = std::getenv("WEBKIT_DISABLE_SANDBOX_THIS_IS_DANGEROUS");
  if (override && std::string_view(override) == "1") return true;
  return std::ifstream("/proc/sys/kernel/overflowuid").good() &&
         std::ifstream("/proc/sys/kernel/overflowgid").good();
#else
  return true;
#endif
}
} // namespace

freeide::plugins::BrowserPreview BrowserService() {
  static const bool available = BrowserAvailable();
  return {available ? +[](Page page) -> View { return Scope(Browser, std::move(page)); } : nullptr};
}
} // namespace folio
