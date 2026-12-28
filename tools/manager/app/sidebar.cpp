#include "sidebar.hpp"

#include "i18n/translate.hpp"
#include "ui/imgui_colors.hpp"
#include "ui/plugin_widgets.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace anvil::manager::ui {
namespace {

using namespace ::anvil::ui;

// The icons are drawn on a grid of 32 by 32, as in the prototype's SVG
// (tools/manager/prototype/app-shell.html on the branch prototype/app-shell).
struct Grid {
    ImVec2 at;
    float unit;
    ImVec2 operator()(float x, float y) const { return ImVec2(at.x + x * unit, at.y + y * unit); }
};

}  // namespace

void draw_nav_icon(ImDrawList* draw, ImVec2 at, float size, NavIcon icon, ImU32 color, bool selected) {
    const Grid p{at, size / 32.0f};
    const float t = std::max(1.25f, size * 0.085f);
    const float dot = std::max(1.0f, size * 0.06f);
    const ImU32 cutout = ImGui::GetColorU32(kSecondaryContainer);
    if (selected) {
        // Filled variants keep the current destination distinct on the collapsed rail.
        switch (icon) {
            case NavIcon::Overview: {
                const ImVec2 house[] = {p(3, 15), p(16, 4), p(29, 15), p(26, 15), p(26, 28),
                                        p(19, 28), p(19, 19), p(13, 19), p(13, 28), p(6, 28), p(6, 15)};
                draw->AddConcavePolyFilled(house, 11, color);
                return;
            }
            case NavIcon::Plugins:
                for (const ImVec2 cell : {ImVec2(4, 4), ImVec2(18, 4), ImVec2(4, 18), ImVec2(18, 18)}) {
                    draw->AddRectFilled(p(cell.x, cell.y), p(cell.x + 10, cell.y + 10), color, 2 * p.unit);
                }
                return;
            case NavIcon::Catalog: {
                const ImVec2 box[] = {p(4, 10), p(16, 3), p(28, 10), p(28, 23), p(16, 30), p(4, 23)};
                draw->AddConvexPolyFilled(box, 6, color);
                draw->AddLine(p(4, 10), p(16, 17), cutout, t);
                draw->AddLine(p(16, 17), p(28, 10), cutout, t);
                draw->AddLine(p(16, 17), p(16, 30), cutout, t);
                return;
            }
            case NavIcon::Crashes:
                draw->AddTriangleFilled(p(16, 3), p(30, 28), p(2, 28), color);
                draw->AddLine(p(16, 12), p(16, 20), cutout, t);
                draw->AddCircleFilled(p(16, 23), dot, cutout);
                return;
            case NavIcon::Benchmark:
                draw->PathArcTo(p(16, 20), 13 * p.unit, 3.14159265f, 6.2831853f);
                draw->PathFillConvex(color);
                draw->AddRectFilled(p(3, 19), p(29, 24), color, 2 * p.unit);
                draw->AddLine(p(16, 20), p(23, 12), cutout, t);
                draw->AddCircleFilled(p(16, 20), 1.3f * dot, cutout);
                return;
            case NavIcon::Log:
                draw->AddRectFilled(p(5, 4), p(27, 28), color, 3 * p.unit);
                draw->AddLine(p(9, 10), p(23, 10), cutout, t);
                draw->AddLine(p(9, 16), p(23, 16), cutout, t);
                draw->AddLine(p(9, 22), p(18, 22), cutout, t);
                return;
            case NavIcon::Appearance:
                draw->AddCircleFilled(p(16, 16), 13 * p.unit, color);
                draw->PathArcTo(p(16, 16), 9 * p.unit, -1.57079633f, 1.57079633f);
                draw->PathFillConvex(cutout);
                return;
            case NavIcon::About:
                draw->AddCircleFilled(p(16, 16), 13 * p.unit, color);
                draw->AddLine(p(16, 14), p(16, 23), cutout, t);
                draw->AddCircleFilled(p(16, 10), dot, cutout);
                return;
        }
    }
    switch (icon) {
        case NavIcon::Overview: {
            // A house (Forge 2's `home`): the roof, then the walls with a door.
            const ImVec2 house[] = {p(5, 15), p(16, 5), p(27, 15)};
            draw->AddPolyline(house, 3, color, t);
            const ImVec2 walls[] = {p(13, 27), p(8, 27), p(8, 13), p(24, 13), p(24, 27), p(19, 27)};
            draw->AddPolyline(walls, 6, color, t);
            const ImVec2 door[] = {p(13, 27), p(13, 20), p(19, 20), p(19, 27)};
            draw->AddPolyline(door, 4, color, t);
            break;
        }
        case NavIcon::Plugins:
            for (const ImVec2 cell : {ImVec2(6, 6), ImVec2(18, 6), ImVec2(6, 18), ImVec2(18, 18)}) {
                draw->AddRect(p(cell.x, cell.y), p(cell.x + 8, cell.y + 8), color, 1.0f, t);
            }
            break;
        case NavIcon::Catalog: {
            const ImVec2 box[] = {p(6, 10), p(16, 5), p(26, 10), p(26, 22), p(16, 27), p(6, 22)};
            draw->AddPolyline(box, 6, color, t, ImDrawFlags_Closed);
            const ImVec2 lid[] = {p(6, 10), p(16, 15), p(26, 10)};
            draw->AddPolyline(lid, 3, color, t);
            draw->AddLine(p(16, 15), p(16, 27), color, t);
            break;
        }
        case NavIcon::Benchmark:
            draw->PathArcTo(p(16, 22), 11 * p.unit, 3.14159265f, 2 * 3.14159265f);
            draw->PathStroke(color, t);
            draw->AddLine(p(16, 22), p(22, 15), color, t);
            draw->AddCircleFilled(p(16, 22), dot * 1.3f, color);
            break;
        case NavIcon::Crashes: {
            const ImVec2 sign[] = {p(16, 5), p(28, 26), p(4, 26)};
            draw->AddPolyline(sign, 3, color, t, ImDrawFlags_Closed);
            draw->AddLine(p(16, 12.5f), p(16, 19), color, t);
            draw->AddCircleFilled(p(16, 22.5f), dot, color);
            break;
        }
        case NavIcon::Log:
            draw->AddLine(p(7, 8), p(25, 8), color, t);
            draw->AddLine(p(7, 13), p(25, 13), color, t);
            draw->AddLine(p(7, 18), p(19, 18), color, t);
            draw->AddLine(p(7, 23), p(22, 23), color, t);
            break;
        case NavIcon::Appearance:
            draw->AddCircle(p(16, 16), 11 * p.unit, color, 0, t);
            draw->PathArcTo(p(16, 16), 8 * p.unit, 1.57079633f, 4.71238898f);
            draw->PathFillConvex(color);
            break;
        case NavIcon::About:
            draw->AddCircle(p(16, 16), 11 * p.unit, color, 0, t);
            draw->AddLine(p(16, 15), p(16, 22), color, t);
            draw->AddCircleFilled(p(16, 10.5f), dot, color);
            break;
    }
}

void draw_play_glyph(ImDrawList* draw, ImVec2 center, float size, ImU32 color) {
    const float h = size * 0.5f;
    draw->AddTriangleFilled(ImVec2(center.x - h * 0.75f, center.y - h), ImVec2(center.x + h, center.y),
                            ImVec2(center.x - h * 0.75f, center.y + h), color);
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
    const bool clicked = ImGui::Selectable("##nav", selected, ImGuiSelectableFlags_None, ImVec2(w, h));
    ImGui::PopStyleColor(3);
    const bool hovered = ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled);
    const bool focused = ImGui::IsItemFocused() && ImGui::GetIO().NavVisible;
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const char* label = i18n::tr(entry.id);
    if (selected || hovered || focused) {
        const float inset = std::round((rail ? 6 : 12) * px);
        const float dy = rail ? std::round(6 * px) : 0.0f;
        const ImVec2 a(at.x + inset, at.y + dy), b(at.x + w - inset, at.y + h - dy);
        if (selected) draw->AddRectFilled(a, b, ImGui::GetColorU32(kSecondaryContainer), h * 0.5f);
        if (focused) draw->AddRect(a, b, ImGui::GetColorU32(kEmber), h * 0.5f, 2.0f * px);
        if (hovered || ImGui::IsItemActive()) {
            const float opacity = ImGui::IsItemActive() ? 0.12f : 0.08f;
            draw->AddRectFilled(a, b, ImGui::GetColorU32(with_alpha(selected ? kTonal : kText, opacity)), h * 0.5f);
        }
    }
    const ImU32 icon_color = ImGui::GetColorU32(selected ? kTonal : hovered ? kText : kTextWeak);
    const ImVec4 count_color = entry.warn ? (entry.bad ? kBad : kWarn) : kInfo;
    const Glyph warn_glyph = entry.bad ? Glyph::Harmful : Glyph::Attention;
    if (rail) {
        const float size = std::round(26 * px);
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
        const float size = std::round(26 * px);
        draw_nav_icon(draw, ImVec2(at.x + pad, at.y + std::round((h - size) * 0.5f)), size, entry.icon, icon_color, selected);
        float right = at.x + w - pad;
        if (entry.count > 0) {
            // A pill on the right: the state's glyph and the number, in the state's colour.
            const std::string number = std::to_string(entry.count);
            const float tw = ImGui::CalcTextSize(number.c_str()).x;
            const float g = std::round(ImGui::GetTextLineHeight() * 0.62f);
            const float gap = std::round(4 * px);
            const float y = at.y + (h - ImGui::GetTextLineHeight()) * 0.5f;
            draw->AddText(ImVec2(right - tw, y), ImGui::GetColorU32(count_color), number.c_str());
            const ImVec2 glyph_at(right - tw - gap - g, at.y + std::round((h - g) * 0.5f));
            if (entry.warn) {
                draw_glyph(draw, glyph_at, g, warn_glyph);
            } else {
                draw_pending_dot(draw, ImVec2(glyph_at.x + g * 0.5f, glyph_at.y + g * 0.5f), g * 0.36f);
            }
            right = glyph_at.x - gap;
        }
        const float x = at.x + pad + size + std::round(10 * px);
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
