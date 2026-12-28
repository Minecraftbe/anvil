#pragma once

#include <imgui.h>

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "ui/forge_widgets.hpp"
#include "ui/imgui_colors.hpp"

// Small drawing helpers the Manager's tabs share.
namespace anvil::manager::ui {

// Match text_wrapped_at when sizing an illustration or a row of choices.
inline float wrapped_height(std::string_view text, float width) {
    namespace mui = ::anvil::ui;
    if (!mui::needs_own_breaks(text)) return ImGui::CalcTextSize(text.data(), text.data() + text.size(), false, width).y;
    auto* font = ImGui::GetFont();
    const float size = ImGui::GetFontSize();
    const auto lines = mui::wrap_starts(text, std::max(width, size), [&](const char* begin, const char* end) {
        return font->CalcTextSizeA(size, FLT_MAX, 0.0f, begin, end).x;
    });
    return static_cast<float>(lines.size()) * size;
}

// When the description needs two lines, prefer a complete sentence on each.
// Leave longer translations to the usual word and punctuation rules.
inline void break_sentences(std::string& text, float width) {
    if (ImGui::CalcTextSize(text.c_str()).x <= width) return;
    for (std::string_view stop : {". ", "。"}) {
        const auto at = text.find(stop);
        if (at == std::string::npos) continue;
        const auto split = at + stop.size();
        if (split == text.size()) continue;
        const char* next = text.c_str() + split;
        if (ImGui::CalcTextSize(text.c_str(), next).x <= width && ImGui::CalcTextSize(next).x <= width) {
            text.insert(split, 1, '\n');
            return;
        }
    }
}

// Keep translated actions together as long as the next one fits in full.
inline void same_line_if_fits(float width) {
    const float right = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
    if (ImGui::GetItemRectMax().x + ImGui::GetStyle().ItemSpacing.x + width <= right) ImGui::SameLine();
}

// Filled page surfaces keep the heading with the group it names.
inline void begin_surface(const char* id, const char* title = nullptr, float width = 0.0f) {
    namespace mui = ::anvil::ui;
    const float pad = std::round(mui::px(width > 0.0f ? 16.0f : 20.0f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, mui::kPanel);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, mui::px(24));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(pad, pad));
    ImGui::BeginChild(id, {width, 0},
                      ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding | ImGuiChildFlags_NavFlattened,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor();
    if (title) {
        ImGui::PushFont(mui::g_title_font, mui::heading_size());
        mui::text_wrapped(title);
        ImGui::PopFont();
        ImGui::Spacing();
    }
}

// The state colours of the shared style (src/ui/imgui_colors.hpp).
using ::anvil::ui::kGood;
using ::anvil::ui::kWarn;
using ::anvil::ui::kBad;
using ::anvil::ui::kInfo;
using ::anvil::ui::primary_button;
using ::anvil::ui::strong;
using ::anvil::ui::chip;
using ::anvil::ui::state_note;
using ::anvil::ui::begin_mono;
using ::anvil::ui::end_mono;
using ::anvil::ui::Tone;
using ::anvil::ui::banner;
using ::anvil::ui::begin_banner;
using ::anvil::ui::end_banner;
using ::anvil::ui::begin_card;
using ::anvil::ui::end_card;
using ::anvil::ui::begin_facts;
using ::anvil::ui::fact;
using ::anvil::ui::end_facts;
using ::anvil::ui::text_button;
using ::anvil::ui::tag;
using ::anvil::ui::state_row;
using ::anvil::ui::begin_dialog;
using ::anvil::ui::begin_dialog_captioned;
using ::anvil::ui::ActStyle;
using ::anvil::ui::DialogAnswer;
using ::anvil::ui::danger_button;
using ::anvil::ui::dialog_row;

inline std::string u8(const std::filesystem::path& path) {
    const auto text = path.u8string();
    return std::string(text.begin(), text.end());
}

inline void wrapped(const std::string& text) { ::anvil::ui::text_wrapped(text); }

inline void colored_wrapped(const ImVec4& color, const std::string& text) {
    ImGui::PushStyleColor(ImGuiCol_Text, color);
    wrapped(text);
    ImGui::PopStyleColor();
}

inline void weak(const std::string& text) { ImGui::TextDisabled("%s", text.c_str()); }

inline void weak_wrapped(const std::string& text) {
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    wrapped(text);
    ImGui::PopStyleColor();
}

inline void bullet(const std::string& text) {
    const auto at = ImGui::GetCursorScreenPos();
    const float em = ImGui::GetFontSize();
    ImGui::GetWindowDrawList()->AddCircleFilled({at.x + 0.45f * em, at.y + 0.5f * em}, 0.125f * em,
                                               ImGui::GetColorU32(::anvil::ui::kTextWeak));
    ImGui::Indent(em);
    wrapped(text);
    ImGui::Unindent(em);
}

// Keep large type and long dialogs inside the work area, with room for the scrim.
inline void next_modal(float width_in_fonts) {
    const auto* viewport = ImGui::GetMainViewport();
    const float margin = std::round(::anvil::ui::px(32));
    const float width = std::max(1.0f, std::min(ImGui::GetFontSize() * width_in_fonts, viewport->WorkSize.x - margin));
    ImGui::SetNextWindowPos(viewport->GetWorkCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(width, 0), ImGuiCond_Always);
    ImGui::SetNextWindowSizeConstraints({width, 0}, {width, std::max(1.0f, viewport->WorkSize.y - margin)});
}

inline std::string join(const std::vector<std::string>& items) {
    std::string out;
    for (const std::string& item : items) out += (out.empty() ? "" : ", ") + item;
    return out;
}

}  // namespace anvil::manager::ui
