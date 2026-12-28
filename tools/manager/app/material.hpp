// Shape and interaction details shared by the Manager's custom controls.
// All sizes are in units of the active font. Keep the actual ImGui hit target
// fixed while the surface inside it responds to pointing and keyboard input.
#pragma once

#include "ui/forge_widgets.hpp"

#include <imgui.h>

#include <algorithm>
#include <cmath>

namespace anvil::manager::material {

namespace mui = ::anvil::ui;

struct Interaction {
    float hover;
    float press;
    bool focus;
};

// ImGui still owns the hit box and keyboard navigation. These controls draw
// their own focus outline so it follows the visible shape exactly.
inline bool target(const char* id, ImVec2 size) {
    ImGui::PushStyleColor(ImGuiCol_NavCursor, IM_COL32_BLACK_TRANS);
    const bool clicked = ImGui::InvisibleButton(id, size, ImGuiButtonFlags_EnableNav);
    ImGui::PopStyleColor();
    return clicked;
}

// A state layer eases out in about a tenth of a second. Paint the keyboard
// outline immediately and keep it independent of the selected state.
inline Interaction interaction() {
    const auto id = ImGui::GetItemID();
    const auto approach = [id](ImGuiID key, bool on) {
        auto* storage = ImGui::GetStateStorage();
        const float previous = storage->GetFloat(id ^ key);
        const float step = ImGui::GetIO().DeltaTime * (on ? 16.0f : 9.0f);
        const float next = std::clamp(previous + (on ? step : -step), 0.0f, 1.0f);
        if (previous != next) storage->SetFloat(id ^ key, next);
        return next * (2.0f - next);
    };
    return {approach(0x6491e3b2u, ImGui::IsItemHovered()), approach(0x18f087cdu, ImGui::IsItemActive()),
            ImGui::IsItemFocused() && ImGui::GetIO().NavVisible};
}

// Connected choices keep large corners on the outside and small corners
// on adjacent edges. Reuse the exact outline for keyboard focus.
inline void surface(ImDrawList& draw, ImVec2 a, ImVec2 b, ImU32 fill, float radius, ImDrawFlags ends, float inner,
                    bool focus) {
    const auto edge = [&](ImDrawFlags flag) { return (ends & flag) != 0 ? radius : inner; };
    const float tl = edge(ImDrawFlags_RoundTopLeft), tr = edge(ImDrawFlags_RoundTopRight);
    const float bl = edge(ImDrawFlags_RoundBottomLeft), br = edge(ImDrawFlags_RoundBottomRight);
    constexpr float quarter = 1.57079633f;
    const auto path = [&] {
        draw.PathArcTo({a.x + tl, a.y + tl}, tl, 2 * quarter, 3 * quarter);
        draw.PathArcTo({b.x - tr, a.y + tr}, tr, 3 * quarter, 4 * quarter);
        draw.PathArcTo({b.x - br, b.y - br}, br, 0, quarter);
        draw.PathArcTo({a.x + bl, b.y - bl}, bl, quarter, 2 * quarter);
    };
    path();
    draw.PathFillConvex(fill);
    if (focus) {
        path();
        draw.PathStroke(ImGui::GetColorU32(mui::kEmber), mui::px(2), ImDrawFlags_Closed);
    }
}

inline void info(ImDrawList& draw, ImVec2 center, float r, ImU32 ink) {
    draw.AddCircle(center, r, ink, 0, r * 0.18f);
    draw.AddCircleFilled({center.x, center.y - r * 0.42f}, r * 0.13f, ink);
    draw.AddRectFilled({center.x - r * 0.11f, center.y - r * 0.10f}, {center.x + r * 0.11f, center.y + r * 0.58f},
                       ink, r * 0.1f);
}

inline void history(ImDrawList& draw, ImVec2 center, float r, ImU32 ink) {
    const auto p = [&](float x, float y) { return ImVec2(center.x + r * x, center.y + r * y); };
    draw.PathArcTo(center, r, 3.48f, 8.67f);
    draw.PathStroke(ink, r * 0.22f);
    draw.AddTriangleFilled(p(-1.3f, -0.79f), p(-0.54f, -0.14f), p(-1.3f, -0.14f), ink);
    const ImVec2 hands[] = {p(0, -0.58f), center, p(0.47f, 0.31f)};
    draw.AddPolyline(hands, 3, ink, r * 0.19f);
}

inline void check(ImDrawList& draw, ImVec2 c, float r, ImU32 ink) {
    const ImVec2 points[] = {{c.x - r, c.y}, {c.x - 0.28f * r, c.y + 0.68f * r}, {c.x + r, c.y - 0.68f * r}};
    draw.AddPolyline(points, 3, ink, std::max(1.6f, r * 0.32f));
}

inline void download(ImDrawList& draw, ImVec2 center, ImU32 ink) {
    const float u = mui::px(1);
    const auto p = [=](float x, float y) { return ImVec2(center.x + x * u, center.y + y * u); };
    draw.AddLine(p(0, -9), p(0, 3), ink, 2 * u);
    const ImVec2 head[] = {p(-5, -1), p(0, 4), p(5, -1)};
    draw.AddPolyline(head, 3, ink, 2 * u);
    draw.AddRectFilled(p(-8, 7), p(8, 9), ink, u);
}

// The action uses the selected face, including its real advance for CJK.
inline bool install_button(const char* id, const char* label) {
    ImGui::PushFont(mui::g_title_font, ImGui::GetFontSize());
    const auto text = ImGui::CalcTextSize(label);
    const float height = std::round(mui::px(44));
    const bool icon = text.x + mui::px(68) <= ImGui::GetContentRegionAvail().x;
    const float width = text.x + std::round(mui::px(icon ? 68.0f : 40.0f));
    const bool clicked = ImGui::InvisibleButton(id, {width, height}, ImGuiButtonFlags_EnableNav);
    const auto state = interaction();
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    auto& draw = *ImGui::GetWindowDrawList();
    const auto ink = ImGui::GetColorU32(mui::kOnEmber);
    const auto base = mui::blend(mui::kEmber, mui::kEmberHovered, state.hover);
    const float radius = height * 0.5f - state.press * mui::px(8);
    draw.AddRectFilled(a, b, ImGui::GetColorU32(mui::blend(base, mui::kEmberActive, state.press)), radius);
    const float y = a.y + height * 0.5f;
    if (icon) download(draw, {a.x + mui::px(26), y}, ink);
    draw.AddText({std::round(b.x - text.x - mui::px(20)), std::round(y - text.y * 0.5f)}, ink, label);
    ImGui::PopFont();
    return clicked;
}

}  // namespace anvil::manager::material
