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

// Overview groups use filled surfaces. The title belongs to the group it names.
inline void begin_overview_card(const char* id, const char* title = nullptr, float width = 0.0f) {
    namespace mui = ::anvil::ui;
    const float pad = std::round(mui::px(width > 0.0f ? 16.0f : 20.0f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, mui::kRaised);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, mui::px(20));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(pad, pad));
    ImGui::BeginChild(id, {width, 0}, ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding,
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
    ImGui::Bullet();
    ImGui::SameLine();
    wrapped(text);
}

// Modals: centred on every frame, a fixed width and the height of their contents.
inline void next_modal(float width_in_fonts) {
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(ImGui::GetFontSize() * width_in_fonts, 0), ImGuiCond_Always);
}

inline std::string join(const std::vector<std::string>& items) {
    std::string out;
    for (const std::string& item : items) out += (out.empty() ? "" : ", ") + item;
    return out;
}

}  // namespace anvil::manager::ui
