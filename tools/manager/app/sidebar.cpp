#include "sidebar.hpp"
#include "material.hpp"

#include "i18n/translate.hpp"
#include "ui/imgui_colors.hpp"
#include "ui/plugin_widgets.hpp"

#include <algorithm>
#include <cmath>

namespace anvil::manager::ui {
namespace {

using namespace ::anvil::ui;

// Rounded line icons share a 24-unit box and a two-unit stroke. A filled
// silhouette marks the current destination even on a monochrome display.
struct Grid {
    ImVec2 at;
    float unit;
    ImVec2 operator()(float x, float y) const { return ImVec2(at.x + x * unit, at.y + y * unit); }
};

}  // namespace

void draw_nav_icon(ImDrawList* draw, ImVec2 at, float size, NavIcon icon, ImU32 color, bool selected) {
    const Grid p{at, size / 24.0f};
    const float t = std::max(1.3f, size / 12.0f);
    const ImU32 detail = selected ? ImGui::GetColorU32(kSecondaryContainer) : color;
    const auto line = [&](ImVec2 a, ImVec2 b) {
        draw->AddLine(a, b, detail, t);
        draw->AddCircleFilled(a, t * 0.50f, detail);
        draw->AddCircleFilled(b, t * 0.50f, detail);
    };
    const auto finish = [&] {
        if (selected) draw->PathFillConcave(color);
        else draw->PathStroke(color, t, ImDrawFlags_Closed);
    };
    switch (icon) {
        case NavIcon::Overview:
            draw->PathLineTo(p(3.5f, 10));
            draw->PathLineTo(p(10.5f, 3.8f));
            draw->PathBezierQuadraticCurveTo(p(12, 2.5f), p(13.5f, 3.8f));
            draw->PathLineTo(p(20.5f, 10));
            draw->PathLineTo(p(20.5f, 19));
            draw->PathBezierQuadraticCurveTo(p(20.5f, 21), p(18.5f, 21));
            draw->PathLineTo(p(14.5f, 21));
            draw->PathLineTo(p(14.5f, 14));
            draw->PathLineTo(p(9.5f, 14));
            draw->PathLineTo(p(9.5f, 21));
            draw->PathLineTo(p(5.5f, 21));
            draw->PathBezierQuadraticCurveTo(p(3.5f, 21), p(3.5f, 19));
            finish();
            break;
        case NavIcon::Plugins:
            draw->PathLineTo(p(4, 5));
            draw->PathArcTo(p(11.5f, 5), 2.5f * p.unit, 3.14159265f, 6.28318530f);
            draw->PathLineTo(p(19, 5));
            draw->PathArcTo(p(19, 12.5f), 2.5f * p.unit, -1.57079633f, 1.57079633f);
            draw->PathLineTo(p(19, 20));
            draw->PathArcTo(p(11.5f, 20), 2.5f * p.unit, 0, -3.14159265f);
            draw->PathLineTo(p(4, 20));
            draw->PathArcTo(p(4, 12.5f), 2.5f * p.unit, 1.57079633f, -1.57079633f);
            finish();
            break;
        case NavIcon::Catalog: {
            // A storefront. The scalloped edge sits above the open sides of the shop.
            draw->PathLineTo(p(20, 9));
            draw->PathLineTo(p(20, 19));
            draw->PathBezierQuadraticCurveTo(p(20, 21), p(18, 21));
            draw->PathLineTo(p(6, 21));
            draw->PathBezierQuadraticCurveTo(p(4, 21), p(4, 19));
            draw->PathLineTo(p(4, 9));
            if (selected) draw->PathFillConvex(color);
            else draw->PathStroke(color, t);
            draw->PathLineTo(p(2, 9));
            draw->PathLineTo(p(4, 4));
            draw->PathLineTo(p(20, 4));
            draw->PathLineTo(p(22, 9));
            if (selected) {
                draw->PathFillConvex(color);
                draw->PathLineTo(p(22, 9));
            }
            for (float x : {19.5f, 14.5f, 9.5f, 4.5f}) {
                draw->PathBezierQuadraticCurveTo(p(x, 13), p(x - 2.5f, 9));
            }
            draw->PathStroke(detail, t);
            break;
        }
        case NavIcon::Crashes:
            draw->PathLineTo(p(10.4f, 4.8f));
            draw->PathBezierQuadraticCurveTo(p(12, 2), p(13.6f, 4.8f));
            draw->PathLineTo(p(21.5f, 18));
            draw->PathBezierQuadraticCurveTo(p(23, 20.5f), p(20, 20.5f));
            draw->PathLineTo(p(4, 20.5f));
            draw->PathBezierQuadraticCurveTo(p(1, 20.5f), p(2.5f, 18));
            finish();
            line(p(12, 9.5f), p(12, 13.3f));
            draw->AddCircleFilled(p(12, 17), 1.15f * p.unit, detail);
            break;
        case NavIcon::Benchmark:
            draw->PathArcTo(p(12, 14), 9.5f * p.unit, 2.58f, 6.85f);
            finish();
            line(p(12, 14), p(16.5f, 9.5f));
            draw->AddCircleFilled(p(12, 14), 1.9f * p.unit, detail);
            break;
        case NavIcon::Log:
            draw->PathLineTo(p(17.5f, 3));
            draw->PathBezierQuadraticCurveTo(p(20, 3), p(20, 5.5f));
            draw->PathLineTo(p(20, 18.5f));
            draw->PathBezierQuadraticCurveTo(p(20, 21), p(17.5f, 21));
            draw->PathLineTo(p(6.5f, 21));
            draw->PathBezierQuadraticCurveTo(p(4, 21), p(4, 18.5f));
            draw->PathLineTo(p(4, 5.5f));
            draw->PathBezierQuadraticCurveTo(p(4, 3), p(6.5f, 3));
            finish();
            line(p(8, 8), p(16, 8));
            line(p(8, 12), p(16, 12));
            line(p(8, 16), p(13, 16));
            break;
        case NavIcon::Appearance:
            draw->PathLineTo(p(12, 2.5f));
            draw->PathBezierCubicCurveTo(p(24, 2.5f), p(25, 16), p(16, 15));
            draw->PathBezierCubicCurveTo(p(11, 14), p(17, 22), p(11, 21.5f));
            draw->PathBezierCubicCurveTo(p(-1, 20), p(0, 3.5f), p(11.8f, 2.5f));
            finish();
            for (const ImVec2 dot : {p(7, 12), p(9, 7.5f), p(13.5f, 6.6f), p(17.5f, 10)}) {
                draw->AddCircleFilled(dot, 1.42f * p.unit, detail);
            }
            break;
        case NavIcon::About:
            if (selected) draw->AddCircleFilled(p(12, 12), 10 * p.unit, color);
            else draw->AddCircle(p(12, 12), 9.25f * p.unit, color, 0, t);
            line(p(12, 11.6f), p(12, 16.2f));
            draw->AddCircleFilled(p(12, 7.7f), 1.25f * p.unit, detail);
            break;
    }
}

bool play_control(const char* label, float width, bool rail, bool secondary, bool running) {
    const float height = std::round(px(56));
    ImGui::PushFont(g_title_font, ImGui::GetFontSize());
    const auto text = ImGui::CalcTextSize(label);
    const bool icon = rail || (!running && text.x + px(64) < width);
    const bool clicked = ImGui::InvisibleButton("###play", {width, height}, ImGuiButtonFlags_EnableNav);
    const auto state = material::interaction();
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    auto& draw = *ImGui::GetWindowDrawList();
    const float radius = px(17 + 7 * state.press);
    const auto ink = secondary ? kTextWeak : kTonal;
    if (!secondary && ImGui::GetStyle().Alpha == 1.0f) {
        // Low elevation on the extended action. Bring it down to the surface when pressed.
        const float lift = (1.0f + state.hover * 0.5f) * (1.0f - state.press);
        const auto shade = ImGui::GetColorU32(with_alpha(rgb(0x10131b), 0.018f * lift));
        for (int i = 0; i < 5; ++i) {
            const float spread = px(static_cast<float>(i)) * 0.75f;
            draw.AddRectFilled({a.x - spread, a.y - spread + px(2) * lift}, {b.x + spread, b.y + spread + px(2) * lift},
                               shade, radius + spread);
        }
    }
    const auto fill = secondary ? kFrame : blend(kSecondaryContainer, kEmber, 0.10f);
    draw.AddRectFilled(a, b, ImGui::GetColorU32(blend(fill, ink, state.hover * 0.045f + state.press * 0.025f)), radius);
    const float cy = a.y + height * 0.5f;
    const float x = rail ? a.x + width * 0.5f : a.x + (width - text.x - (icon ? px(32) : 0.0f)) * 0.5f;
    const ImU32 color = ImGui::GetColorU32(ink);
    if (icon) {
        const float cx = x + (rail ? 0.0f : px(11));
        const auto point = [&](float dx, float dy) { return ImVec2(cx + px(dx), cy + px(dy)); };
        draw.PathLineTo(point(-6, -7.5f));
        draw.PathBezierQuadraticCurveTo(point(-6, -10), point(-3.5f, -8.5f));
        draw.PathLineTo(point(8, -1.5f));
        draw.PathBezierQuadraticCurveTo(point(10.5f, 0), point(8, 1.5f));
        draw.PathLineTo(point(-3.5f, 8.5f));
        draw.PathBezierQuadraticCurveTo(point(-6, 10), point(-6, 7.5f));
        draw.PathFillConvex(color);
    }
    if (!rail) draw.AddText({std::round(x + (icon ? px(32) : 0.0f)), std::round(cy - text.y * 0.5f)}, color, label);
    ImGui::PopFont();
    return clicked;
}

float nav_item_height() { return std::round(::anvil::ui::px(48)); }

bool nav_item(const NavEntry& entry, bool selected, bool rail) {
    const float px = ImGui::GetFontSize() / kBodyPx;  // the Manager's scale: its text is 19 px at 100 %
    const float h = nav_item_height();
    ImGui::PushID(entry.id);
    const ImVec2 at = ImGui::GetCursorScreenPos();
    const float w = ImGui::GetContentRegionAvail().x;
    // The drawer uses a full pill, the rail a compact indicator around its icon.
    ImGui::PushStyleColor(ImGuiCol_Header, IM_COL32_BLACK_TRANS);
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, IM_COL32_BLACK_TRANS);
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, IM_COL32_BLACK_TRANS);
    ImGui::PushStyleColor(ImGuiCol_NavCursor, IM_COL32_BLACK_TRANS);
    const bool clicked = ImGui::Selectable("##nav", selected, ImGuiSelectableFlags_None, ImVec2(w, h));
    ImGui::PopStyleColor(4);
    const auto state = material::interaction();
    const bool hovered = ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled);
    const bool focused = state.focus;
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const char* label = i18n::tr(entry.id);
    if (selected || state.hover > 0 || state.press > 0 || focused) {
        const float inset = std::round((rail ? 6 : 12) * px);
        const float dy = rail ? std::round(6 * px) : 0.0f;
        const ImVec2 a(at.x + inset, at.y + dy), b(at.x + w - inset, at.y + h - dy);
        if (selected) draw->AddRectFilled(a, b, ImGui::GetColorU32(kSecondaryContainer), h * 0.5f);
        if (focused) draw->AddRect(a, b, ImGui::GetColorU32(kEmber), h * 0.5f, 2.0f * px);
        if (state.hover > 0 || state.press > 0) {
            const float opacity = state.hover * 0.08f + state.press * 0.06f;
            draw->AddRectFilled(a, b, ImGui::GetColorU32(with_alpha(selected ? kTonal : kText, opacity)), h * 0.5f);
        }
    }
    const ImU32 icon_color = ImGui::GetColorU32(selected ? kTonal : hovered ? kText : kTextWeak);
    const ImVec4 count_color = entry.warn ? (entry.bad ? kBad : kWarn) : kInfo;
    const Glyph warn_glyph = entry.bad ? Glyph::Harmful : Glyph::Attention;
    if (rail) {
        const float size = std::round(25 * px);
        draw_nav_icon(draw, ImVec2(at.x + std::round((w - size) * 0.5f), at.y + std::round((h - size) * 0.5f)), size, entry.icon,
                      icon_color, selected);
        if (entry.count > 0) {
            // The count's glyph in the icon's corner; the number is in the tooltip.
            const float g = std::round(9 * px);
            const ImVec2 corner(at.x + w - std::round(10 * px) - g, at.y + std::round(4 * px));
            if (entry.warn) {
                draw_glyph(draw, corner, g, warn_glyph);
            } else {
                draw_pending_dot(draw, ImVec2(corner.x + g * 0.5f, corner.y + g * 0.5f), g * 0.36f);
            }
        }
        if (hovered || focused) {
            ImGui::SetTooltip("%s", entry.tip.empty() ? label : entry.tip.c_str());
        }
    } else {
        const float pad = std::round(28 * px);
        const float size = std::round(25 * px);
        draw_nav_icon(draw, ImVec2(at.x + pad, at.y + std::round((h - size) * 0.5f)), size, entry.icon, icon_color, selected);
        float right = at.x + w - pad;
        if (entry.count > 0) {
            // A pill on the right: the state's glyph and the number, in the state's colour.
            const std::string number = std::to_string(entry.count);
            const float tw = ImGui::CalcTextSize(number.c_str()).x;
            const float g = std::round(ImGui::GetTextLineHeight() * 0.62f);
            const float gap = std::round(4 * px);
            const float y = at.y + (h - ImGui::GetTextLineHeight()) * 0.5f;
            const float badge = std::round(12 * px);
            const float mid = at.y + h * 0.5f;
            draw->AddRectFilled({right - tw - gap - g - 8 * px, mid - badge}, {right + 8 * px, mid + badge},
                                ImGui::GetColorU32(with_alpha(count_color, 0.12f)), badge);
            draw->AddText(ImVec2(right - tw, y), ImGui::GetColorU32(count_color), number.c_str());
            const ImVec2 glyph_at(right - tw - gap - g, at.y + std::round((h - g) * 0.5f));
            if (entry.warn) {
                draw_glyph(draw, glyph_at, g, warn_glyph);
            } else {
                draw_pending_dot(draw, ImVec2(glyph_at.x + g * 0.5f, glyph_at.y + g * 0.5f), g * 0.36f);
            }
            right = glyph_at.x - gap - 8 * px;
        }
        const float x = at.x + pad + size + std::round(14 * px);
        const ImVec4 clip(x, at.y, right, at.y + h);
        draw->AddText(selected ? g_title_font : nullptr, ImGui::GetFontSize(), ImVec2(x, at.y + std::round((h - ImGui::GetTextLineHeight()) * 0.5f)),
                      ImGui::GetColorU32(selected ? kTonal : kText), label, nullptr, 0.0f, &clip);
        if ((hovered || focused) && (!entry.tip.empty() || ImGui::CalcTextSize(label).x > right - x)) {
            ImGui::SetTooltip("%s", entry.tip.empty() ? label : entry.tip.c_str());
        }
    }
    ImGui::PopID();
    return clicked;
}

}  // namespace anvil::manager::ui
