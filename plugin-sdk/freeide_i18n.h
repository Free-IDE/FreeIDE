#pragma once

#include "freeide_contract_identity.h"
#include <huxerui/pluginkit/plugin.h>
#include <huxerui/resource.h>

#include <map>
#include <memory>
#include <string>
#include <string_view>

namespace freeide::plugins {

/// Read from the environment inside a plugin view. A snapshot owns its strings
/// independently of the native module, even after a refresh or uninstall.
struct I18n {
    using Messages = std::map<std::string, std::string, std::less<>>;
    using Catalog = std::map<std::string, Messages, std::less<>>;
    huxerui::Locale locale = huxerui::Locale::Default();
    std::shared_ptr<const Catalog> catalog;

    static I18n Default() { return {}; }
    bool operator==(const I18n&) const = default;

    std::string Translate(std::string_view key, std::string_view fallback = {}) const {
        auto tag = locale.LanguageTag();
        while (catalog) {
            if (const auto language = catalog->find(tag); language != catalog->end()) {
                const auto message = language->second.find(key);
                if (message != language->second.end()) return message->second;
            }
            const auto split = tag.rfind('-');
            if (split == tag.npos) break;
            tag = tag.substr(0, split);
        }
        return std::string(fallback.empty() ? key : fallback);
    }
};

} // namespace freeide::plugins


namespace freeide::plugins {

// Declarative extension. Export one descriptor per matching manifest entry.
// The host validates metadata without instantiating the factory.
struct TranslationBundle { virtual ~TranslationBundle() = default; };
inline constexpr huxerui::pluginkit::ExtensionPoint<TranslationBundle> TranslationBundles{"freeide.i18n"};

} // namespace freeide::plugins

namespace huxerui::pluginkit {

template<>
struct Contract<freeide::plugins::TranslationBundle> {
    static constexpr ContractInfo Info{"freeide.i18n", 1,
        "a7863f6b60b5243f0e615d46f71391ad60a2433f60039c03b898fdc807e1b211"};
};

static_assert(freeide::plugins::detail::ValidContract(freeide::plugins::TranslationBundles.id,
    Contract<freeide::plugins::TranslationBundle>::Info));

} // namespace huxerui::pluginkit

namespace freeide::plugins {
inline constexpr auto TranslationBundleFactory =
    huxerui::pluginkit::BindExtension<TranslationBundle, TranslationBundle>(TranslationBundles);
} // namespace freeide::plugins
