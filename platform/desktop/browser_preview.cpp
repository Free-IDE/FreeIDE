#include <freeide_editor_provider.h>
#include <huxerui/huxerui.h>
#include <huxerui/webview.h>

#include <chrono>
#include <cstdlib>
#include <fstream>
#include <string_view>

namespace folio {
namespace {
using namespace huxerui;
using namespace std::chrono_literals;
using Page = std::shared_ptr<const std::string>;

[[huxerui::composable]]
View Browser(Page page) {
  const auto controller = UseWebViewController();
  const auto failed = UseState(false);
  const bool zh = UseEnvironment<Locale>().LanguageTag().starts_with("zh");
  Lifecycle([tasks = UseTaskScope(), controller, page, failed] {
    auto load = tasks.Launch([controller, page, failed]() -> Task<void> {
      // Native controls connect after the first layout.
      for (int i = 0; i < 40 && !controller.IsConnected(); ++i) co_await Delay(25ms);
      failed = !controller.LoadHtml({.content = *page});
    });
    return [load] { load.Cancel(); };
  }, page);

  return Column{
    failed.Get() ? Text(zh ? "网页加载失败，请刷新" : "Page failed to load. Refresh to retry.")
                       .With(Padding(8.0F)) : View{},
    WebView({.java_script_enabled = false}, controller)
        .On<WebViewEvents::NavigationRequested>([](const WebViewNavigationRequest& request) {
          return request.url == "about:blank" || request.url.starts_with("about:blank#");
        })
        .On<WebViewEvents::LoadFailed>([failed](const WebViewLoadError&) { failed = true; })
        .On<WebViewEvents::LoadFinished>([failed](const WebViewNavigationState&) { failed = false; })
        .With(Grow(), ClipChildren()),
  }.With(Grow(), CrossAlign(CrossAxisAlignment::Stretch));
}

bool BrowserAvailable() {
#if defined(__linux__)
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
