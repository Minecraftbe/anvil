#pragma once

#include "i18n/translate.hpp"
#include "ui/view_types.hpp"
#include "web_view.hpp"

#include <algorithm>
#include <charconv>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace anvil::manager::ui {

using ::anvil::ui::ActStyle;
using ::anvil::ui::DialogAnswer;
using ::anvil::ui::Tone;

// One UI thread and one window. The renderer owns layout, scrolling,
// focus and animations. All choices and actions remain native.
inline web::View document;

inline std::string u8(const std::filesystem::path& path) {
    const auto text = path.u8string();
    return std::string(text.begin(), text.end());
}

inline std::string join(const std::vector<std::string>& items) {
    std::string out;
    for (const std::string& item : items) out += (out.empty() ? "" : ", ") + item;
    return out;
}

inline const char* tone(Tone value) {
    switch (value) {
        case Tone::Good: return "good";
        case Tone::Warn: return "warn";
        case Tone::Bad: return "bad";
        case Tone::Info: return "info";
    }
    return "";
}

inline void group(std::string_view style, std::string_view label = {}, std::string_view detail = {},
                  std::string_view icon = {}) {
    document.add("group", label, detail, style, icon);
}

inline void end() { document.add("end"); }
inline void actions() { group("actions"); }
inline void line() { document.add("divider"); }
inline void details(std::string_view label, bool expanded = false) {
    document.add("details", label).set("expanded", expanded);
}
inline void begin_surface(const char* id, std::string_view title = {}, std::string_view icon = {}) {
    group(std::string("surface ") + id, title, {}, icon);
}
inline void end_card() { end(); }
inline void begin_banner(const char* id, Tone value) {
    group(std::string("banner ") + tone(value) + " " + id, {}, {}, tone(value));
}
inline void end_banner(Tone) { end(); }
inline void banner(const char* id, Tone value, std::string_view text) {
    document.add("notice", text, {}, std::string(tone(value)) + " " + id, tone(value));
}
inline void heading(std::string_view title, std::string_view icon = {}) { document.add("heading", title, {}, {}, icon); }
inline void strong(std::string_view text) { document.add("strong", text); }
inline void wrapped(std::string_view text) { if (!text.empty()) document.add("text", text); }
inline void weak(std::string_view text) { if (!text.empty()) document.add("text", text, {}, "muted"); }
inline void weak_wrapped(std::string_view text) { weak(text); }
inline void colored_wrapped(Tone value, std::string_view text) { document.add("text", text, {}, tone(value)); }
inline void bullet(std::string_view text) { document.add("text", text, {}, "bullet"); }
inline void code(std::string_view text) { document.add("code", text); }
inline void tag(std::string_view text, bool warn = false, std::string_view tip = {}) {
    document.add("tag", text, tip, warn ? "warn" : "");
}
inline void state_row(Tone value, std::string_view text) { document.add("status", text, {}, tone(value), tone(value)); }
inline void progress(double value, std::string_view label = {}) {
    document.add("progress", label).set("value", std::clamp(value, 0.0, 1.0));
}
inline void fact(std::string_view name, std::string_view value) { document.add("fact", name, value); }
inline void cells(std::initializer_list<std::string_view> values, bool header = false) {
    Json& cells = document.add(header ? "columns" : "row").set("cells", Json::array());
    for (auto value : values) cells.push(std::string(value));
}
inline bool button(std::string_view label, std::string_view style = "tonal", std::string_view icon = {},
                   bool enabled = true, std::string_view detail = {}) {
    document.add("button", label, detail, style, icon);
    return document.action(enabled);
}
inline bool primary_button(std::string_view label, std::string_view icon = {}) { return button(label, "primary", icon); }
inline bool text_button(std::string_view label, std::string_view icon = {}) { return button(label, "text", icon); }
inline bool danger_button(std::string_view label) { return button(label, "danger"); }

inline bool option(std::string_view kind, std::string_view label, bool selected, std::string_view detail = {},
                   std::string_view icon = {}, bool enabled = true, std::string_view style = {}) {
    document.add(kind, label, detail, style, icon).set("selected", selected);
    return document.action(enabled);
}
inline bool chip(std::string_view label, bool active) { return option("chip", label, active); }
inline bool checkbox(std::string_view label, bool* checked, std::string_view detail = {}) {
    if (!option("checkbox", label, *checked, detail)) return false;
    *checked = !*checked;
    return true;
}
inline bool field(std::string_view label, std::string& value, std::string_view style = "text",
                  std::string_view hint = {}) {
    document.add("field", label, hint, style).set("value", value);
    std::string edited;
    if (!document.action(true, &edited) || value == edited) return false;
    value = std::move(edited);
    return true;
}

inline bool select(std::string_view label, const std::vector<std::string>& choices, int& selected,
                   std::string_view unknown = {}, std::string_view style = {}) {
    Json& item = document.add("select", label, unknown, style);
    item.set("value", selected);
    if (style == "font") {
        item.set("search", i18n::tr("Search fonts"));
        item.set("empty", i18n::tr("No matching fonts"));
    }
    Json& options = item.set("options", Json::array());
    for (const auto& choice : choices) options.push(choice);
    std::string value;
    if (!document.action(!choices.empty(), &value) || value.empty()) return false;
    int index = -1;
    auto parsed = std::from_chars(value.data(), value.data() + value.size(), index);
    if (parsed.ec != std::errc{} || parsed.ptr != value.data() + value.size() ||
        index < 0 || static_cast<size_t>(index) >= choices.size() || index == selected) return false;
    selected = index;
    return true;
}

inline bool begin_dialog(std::string_view id, std::string_view title) { return document.enter_dialog(id, title, {}); }
inline bool begin_dialog_captioned(std::string_view id, std::string_view caption) { return document.enter_dialog(id, {}, caption); }
inline DialogAnswer dialog_row(const char* cancel, std::string_view act, ActStyle style = ActStyle::Primary, bool enabled = true) {
    const bool danger = style == ActStyle::Danger;
    group("dialog-actions");
    const bool back = cancel && button(cancel, danger ? "primary cancel" : "text cancel");
    const bool apply = button(act, danger ? "danger" : cancel ? "primary" : "primary accept", {}, enabled);
    end();
    return back ? DialogAnswer::Cancel : apply ? DialogAnswer::Act : DialogAnswer::None;
}

}  // namespace anvil::manager::ui
