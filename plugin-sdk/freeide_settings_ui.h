#pragma once

#include <huxerui/huxerui.h>

#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// Source-only helpers for SettingsPage::Content and built-in settings. Controls
// report proposals to their owner; none owns a store or changes a plugin ABI.
namespace freeide::plugins::settings {

inline huxerui::View Heading(huxerui::StringVariant title, const huxerui::ThemeSpec& theme) {
  using namespace huxerui;
  const auto font = Font::FromFamily(theme.typography.family, theme.typography.label_large);
  return Text(std::move(title), TextRole::Label)
      .Style(TextStyle{font.WithWeight(FontWeight::SemiBold), theme.colors.on_surface})
      .With(Semantics{.role = SemanticRole::Heading, .heading_level = 2});
}

inline huxerui::View Section(huxerui::StringVariant title, const huxerui::ThemeSpec& theme,
                             huxerui::Views children) {
  using namespace huxerui;
  return Column{Heading(std::move(title), theme),
                Column(std::move(children)).With(Spacing(8.0F), CrossAlign(CrossAxisAlignment::Stretch))}
      .With(Spacing(6.0F), CrossAlign(CrossAxisAlignment::Stretch));
}

inline huxerui::View SettingRow(huxerui::View label, huxerui::View control, bool stacked = false) {
  using namespace huxerui;
  if (stacked) {
    return Column{std::move(label), std::move(control)}.With(Spacing(6.0F), CrossAlign(CrossAxisAlignment::Stretch));
  }
  return Row{std::move(label).With(Grow()), std::move(control)}
      .With(Spacing(8.0F), CrossAlign(CrossAxisAlignment::Center));
}

inline huxerui::View Toggle(std::string id, huxerui::StringVariant label, bool checked,
                            std::function<void(bool)> commit) {
  using namespace huxerui;
  return Switch(std::move(label), checked).OnChanged(std::move(commit))
      .With(Semantics{.identifier = id}).Key(id);
}

inline huxerui::View Segments(std::string id, std::vector<huxerui::StringVariant> labels,
                              std::size_t selected, std::function<void(std::size_t)> commit) {
  using namespace huxerui;
  return SegmentedButton(std::move(labels), selected).OnChanged(std::move(commit))
      .With(Semantics{.identifier = id}).Key(id);
}

// The caller keeps the entire editing value so selection and IME composition
// survive recomposition. Editing a field is never an implicit disk write.
inline huxerui::View TextInput(std::string id, huxerui::StringVariant label, huxerui::StringVariant placeholder,
                               huxerui::State<huxerui::TextEditingValue> draft) {
  using namespace huxerui;
  return TextField(draft).Label(std::move(label)).Placeholder(std::move(placeholder))
      .Variant(TextFieldVariant::Outlined)
      .OnChanged([draft](const TextEditingValue& value) { draft = value; })
      .With(Semantics{.identifier = id}).Key(id);
}

inline huxerui::View ApplyText(huxerui::StringVariant label, huxerui::State<huxerui::TextEditingValue> draft,
                               std::function<bool(const std::string&)> valid,
                               std::function<void(std::string)> commit) {
  using namespace huxerui;
  const auto ready = [draft, valid = std::move(valid)] {
    return !draft->composition && (!valid || valid(draft->text));
  };
  return Button(std::move(label)).OnClick([draft, ready, commit = std::move(commit)] {
    if (ready()) commit(draft->text);
  }).With(Enabled(ready()));
}

struct IntegerRange {
  int minimum;
  int maximum;
  int step = 1;
};

// Use a stable key per field. Draft state belongs to this mount only: a drag
// previews locally; cancel or unmount discards it without invoking commit.
inline huxerui::View IntegerSlider(std::string id, huxerui::StringVariant title, int value, IntegerRange range,
                                   std::function<void(int)> commit, std::string suffix = {}) {
  using namespace huxerui;
  return Scope([id, title = std::move(title), value, range, commit = std::move(commit), suffix = std::move(suffix)] {
    const auto draft = UseState(std::optional<int>{});
    const auto& theme = UseTheme();
    const int shown = draft.Get().value_or(value);
    auto label = Text(std::to_string(shown) + suffix, TextRole::Label)
        .With(Foreground(theme.colors.on_surface_variant));
    return Column{
        SettingRow(Heading(title, theme), std::move(label)),
        Slider(static_cast<float>(shown)).Range(static_cast<float>(range.minimum), static_cast<float>(range.maximum))
            .Step(static_cast<float>(range.step))
            .OnChanged([draft](float next) { draft = static_cast<int>(next); })
            .OnCommitted([draft, commit, value](float next) {
              draft = std::nullopt;
              if (static_cast<int>(next) != value) commit(static_cast<int>(next));
            })
            .OnCanceled([draft] { draft = std::nullopt; })
            .With(Semantics{.label = title, .identifier = id}),
    }.With(Spacing(6.0F), CrossAlign(CrossAxisAlignment::Stretch));
  }).Key(id);
}

} // namespace freeide::plugins::settings
