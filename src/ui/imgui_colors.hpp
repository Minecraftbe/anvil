// Material 3 surfaces and a shared accent for both interfaces.
// Keep the existing token names for the shared widgets.
#pragma once

#include <imgui.h>

namespace anvil::ui {

constexpr ImVec4 rgb(int hex, float alpha = 1.0f) {
    return ImVec4(static_cast<float>((hex >> 16) & 0xff) / 255.0f, static_cast<float>((hex >> 8) & 0xff) / 255.0f,
                  static_cast<float>(hex & 0xff) / 255.0f, alpha);
}

// The initial palette also serves widgets drawn before the first style update.
inline ImVec4 kBackground = rgb(0x0f0d13);
inline ImVec4 kWindow = rgb(0x141218);
inline ImVec4 kPanel = rgb(0x211f26);
inline ImVec4 kRaised = rgb(0x2b2930);
inline ImVec4 kFrame = rgb(0x36343b);
inline ImVec4 kFrameHovered = rgb(0x413e49);
inline ImVec4 kFrameActive = rgb(0x4b4656);
inline ImVec4 kLine = rgb(0x49454f);
inline ImVec4 kBorder = rgb(0x706b79);
inline ImVec4 kBorderHovered = rgb(0x938f99);
inline ImVec4 kControlOutline = rgb(0x938f99);
inline ImVec4 kText = rgb(0xe6e0e9);
inline ImVec4 kTextWeak = rgb(0xcac4d0);
inline ImVec4 kTextDim = rgb(0xbbb5c2);
struct Accent {
    int primary, hover, active, ink, tonal, checked;
};
inline constexpr Accent lavender{0xd0bcff, 0xe1d4ff, 0xb9a1f1, 0x381e72, 0xe8def8, 0x54446e};
inline ImVec4 kEmber = rgb(lavender.primary);
inline ImVec4 kEmberHovered = rgb(lavender.hover);
inline ImVec4 kEmberActive = rgb(lavender.active);
inline ImVec4 kOnEmber = rgb(lavender.ink);
inline ImVec4 kTonal = rgb(lavender.tonal);
inline ImVec4 kSel = rgb(lavender.primary, 0.14f);
inline ImVec4 kTint = rgb(lavender.primary, 0.12f);
// States: good (loads, allowed), warning (needs a look), bad (failed), info (waits for the next start).
inline ImVec4 kGood = rgb(0x91d5ac);
inline ImVec4 kWarn = rgb(0xffd180);
inline ImVec4 kBad = rgb(0xffb4ab);
inline ImVec4 kInfo = rgb(0xa8c7fa);

// The body text's size at a scale of 1 (docs/ui-forge-2.md §4): a length of N px in the
// prototype's forge.css is N / kBodyPx of the body's font size.
inline constexpr float kBodyPx = 19.0f;

inline ImVec4 with_alpha(ImVec4 color, float alpha) {
    color.w = alpha;
    return color;
}

inline constexpr Accent lavender_light{0x64469c, 0x55388b, 0x492d7f, 0xffffff, 0x432675, 0xe7dcff};
inline void apply_colors(const Accent& accent, bool light = false);

// Sets the whole style, colours and sizes, at a scale of 1.
inline void use_anvil_style() {
    ImGuiStyle& style = ImGui::GetStyle();
    style = ImGuiStyle();
    // A button and a field are 32 px high on a 19 px text, with 12 px at their sides.
    style.WindowPadding = ImVec2(14, 14);
    style.FramePadding = ImVec2(12, 6.5f);
    style.ItemSpacing = ImVec2(8, 7);
    style.ItemInnerSpacing = ImVec2(7, 4);
    style.WindowRounding = 20;
    style.ChildRounding = 16;
    style.PopupRounding = 16;
    style.FrameRounding = 10;
    style.GrabRounding = 16;
    style.TabRounding = 12;
    style.WindowBorderSize = 1;
    style.ChildBorderSize = 1;
    style.PopupBorderSize = 1;
    style.FrameBorderSize = 1;
    style.ScrollbarSize = 12;
    style.ScrollbarRounding = 12;
    style.TabBarOverlineSize = 2;
    // A section label: its text at the left, a hairline to the right edge.
    style.SeparatorTextBorderSize = 1;
    style.SeparatorTextAlign = ImVec2(0, 0.5f);
    style.SeparatorTextPadding = ImVec2(0, 4);

    apply_colors(lavender);
}

// Apply between frames without resetting DPI-scaled metrics or rebuilding fonts.
inline void apply_colors(const Accent& accent, bool light) {
    kBackground = rgb(light ? 0xf2eff7 : 0x0f0d13);
    kWindow = rgb(light ? 0xfaf8ff : 0x141218);
    kPanel = rgb(light ? 0xffffff : 0x211f26);
    kRaised = rgb(light ? 0xf0edf6 : 0x2b2930);
    kFrame = rgb(light ? 0xeae7f0 : 0x36343b);
    kFrameHovered = rgb(light ? 0xe2deec : 0x413e49);
    kFrameActive = rgb(light ? 0xd9d4e5 : 0x4b4656);
    kLine = rgb(light ? 0xddd8e5 : 0x49454f);
    kBorder = rgb(light ? 0xb8b1c4 : 0x706b79);
    kBorderHovered = rgb(light ? 0x797385 : 0x938f99);
    kControlOutline = rgb(light ? 0x706a7b : 0x938f99);
    kText = rgb(light ? 0x1c1b20 : 0xe6e0e9);
    kTextWeak = rgb(light ? 0x474451 : 0xcac4d0);
    kTextDim = rgb(light ? 0x575263 : 0xbbb5c2);
    kGood = rgb(light ? 0x14633e : 0x91d5ac);
    kWarn = rgb(light ? 0x754800 : 0xffd180);
    kBad = rgb(light ? 0x9f201c : 0xffb4ab);
    kInfo = rgb(light ? 0x174b85 : 0xa8c7fa);

    kEmber = rgb(accent.primary);
    kEmberHovered = rgb(accent.hover);
    kEmberActive = rgb(accent.active);
    kOnEmber = rgb(accent.ink);
    kTonal = rgb(accent.tonal);
    kSel = rgb(accent.primary, 0.14f);
    kTint = rgb(accent.primary, 0.12f);
    ImVec4* c = ImGui::GetStyle().Colors;
    c[ImGuiCol_Text] = kText;
    c[ImGuiCol_TextDisabled] = kTextDim;
    c[ImGuiCol_WindowBg] = kWindow;
    c[ImGuiCol_ChildBg] = kPanel;
    c[ImGuiCol_PopupBg] = kPanel;
    c[ImGuiCol_Border] = kBorder;
    c[ImGuiCol_BorderShadow] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_FrameBg] = kFrame;
    c[ImGuiCol_FrameBgHovered] = kFrameHovered;
    c[ImGuiCol_FrameBgActive] = kFrameActive;
    c[ImGuiCol_TitleBg] = kBackground;
    c[ImGuiCol_TitleBgActive] = kRaised;
    c[ImGuiCol_TitleBgCollapsed] = with_alpha(kBackground, 0.85f);
    c[ImGuiCol_MenuBarBg] = kRaised;
    c[ImGuiCol_ScrollbarBg] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_ScrollbarGrab] = kBorder;
    c[ImGuiCol_ScrollbarGrabHovered] = kBorderHovered;
    c[ImGuiCol_ScrollbarGrabActive] = kEmber;
    // checkbox() in forge_widgets.hpp draws Forge's box itself; ImGui's own keeps an
    // lavender tick on a lavender-tinted box, which stays readable while hovered.
    c[ImGuiCol_CheckMark] = kEmber;
    c[ImGuiCol_CheckboxSelectedBg] = rgb(accent.checked);
    c[ImGuiCol_SliderGrab] = kEmber;
    c[ImGuiCol_SliderGrabActive] = kEmberHovered;
    // Buttons are secondary by default; primary_button() draws the one main action.
    c[ImGuiCol_Button] = kFrame;
    c[ImGuiCol_ButtonHovered] = kFrameHovered;
    c[ImGuiCol_ButtonActive] = kFrameActive;
    // Selectables, tree nodes, collapsing headers: the lavender tint of a selection.
    c[ImGuiCol_Header] = kSel;
    c[ImGuiCol_HeaderHovered] = with_alpha(kEmber, 0.20f);
    c[ImGuiCol_HeaderActive] = with_alpha(kEmber, 0.26f);
    c[ImGuiCol_Separator] = kLine;
    c[ImGuiCol_SeparatorHovered] = with_alpha(kEmber, 0.60f);
    c[ImGuiCol_SeparatorActive] = kEmber;
    c[ImGuiCol_ResizeGrip] = with_alpha(kBorder, 0.40f);
    c[ImGuiCol_ResizeGripHovered] = with_alpha(kEmber, 0.60f);
    c[ImGuiCol_ResizeGripActive] = kEmber;
    c[ImGuiCol_InputTextCursor] = kEmber;
    // Tabs: flat text; the current one raised, with an accent overline.
    c[ImGuiCol_Tab] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_TabHovered] = kRaised;
    c[ImGuiCol_TabSelected] = kSel;
    c[ImGuiCol_TabSelectedOverline] = kEmber;
    c[ImGuiCol_TabDimmed] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_TabDimmedSelected] = kRaised;
    c[ImGuiCol_TabDimmedSelectedOverline] = kEmber;
    c[ImGuiCol_PlotLines] = kInfo;
    c[ImGuiCol_PlotLinesHovered] = kEmberHovered;
    c[ImGuiCol_PlotHistogram] = kEmber;  // progress bars
    c[ImGuiCol_PlotHistogramHovered] = kEmberHovered;
    c[ImGuiCol_TableHeaderBg] = kRaised;
    c[ImGuiCol_TableBorderStrong] = kBorder;
    c[ImGuiCol_TableBorderLight] = kLine;
    c[ImGuiCol_TableRowBg] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_TableRowBgAlt] = with_alpha(kText, 0.035f);
    c[ImGuiCol_TextLink] = kEmber;
    c[ImGuiCol_TextSelectedBg] = with_alpha(kEmber, 0.35f);
    c[ImGuiCol_TreeLines] = kBorder;
    c[ImGuiCol_DragDropTarget] = kEmber;
    c[ImGuiCol_DragDropTargetBg] = with_alpha(kEmber, 0.16f);
    c[ImGuiCol_UnsavedMarker] = kText;
    c[ImGuiCol_NavCursor] = kEmber;
    c[ImGuiCol_NavWindowingHighlight] = with_alpha(kEmber, 0.70f);
    c[ImGuiCol_NavWindowingDimBg] = rgb(0x100e18, 0.48f);
    c[ImGuiCol_ModalWindowDimBg] = rgb(0x100e18, light ? 0.36f : 0.66f);
}

// The semibold font, Segoe UI Semibold with the CJK fonts merged into it, loaded
// at the body's size and drawn at the sizes of the type scale (page titles,
// headings, names); null where Windows has none, and the text's font stands in.
inline ImFont* g_title_font = nullptr;
// Logs and reports: Consolas with the CJK fonts merged into it; null where the
// app has none, and the text's font stands in.
inline ImFont* g_mono_font = nullptr;
// The body text's size in pixels, the app's scale included; each app's font
// loader sets it. 0 until then, and the current font's size stands in.
inline float g_body_size = 0.0f;

// A length of `n` px of the prototype at the current text's size.
inline float px(float n) { return n * ImGui::GetFontSize() / kBodyPx; }

// The solid button: the one action a screen wants ("Play EU4", a dialog's confirm,
// "Restart now"), lavender with dark text. A screen shows one (docs/ui-forge-2.md §1,
// decision 3); a page's own main action is tonal_button, everything else plain.
inline bool primary_button(const char* label, const ImVec2& size = ImVec2(0, 0)) {
    ImGui::PushStyleColor(ImGuiCol_Button, kEmber);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, kEmberHovered);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, kEmberActive);
    ImGui::PushStyleColor(ImGuiCol_Border, kEmber);
    ImGui::PushStyleColor(ImGuiCol_Text, kOnEmber);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, ImGui::GetFrameHeight());
    const bool pressed = ImGui::Button(label, size);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(5);
    return pressed;
}

}  // namespace anvil::ui
