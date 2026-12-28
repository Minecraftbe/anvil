// The Overview header's landscape is drawn in the selected palette. Keep it
// decorative: the actual installation state and all actions are live widgets.
#pragma once

#include "ui/imgui_colors.hpp"

#include <imgui.h>

#include <algorithm>
#include <cmath>

namespace anvil::manager::ui {

inline void overview_landscape(ImDrawList& draw, ImVec2 right_bottom, float width, float corner, bool light) {
    namespace mui = ::anvil::ui;
    // A 360 by 144 drawing anchored to the lower right. Match the card's
    // bottom corner on every ridge so nothing escapes the rounded surface.
    const float s = width / 360.0f;
    const auto p = [&](float x, float y) {
        return ImVec2(right_bottom.x + (x - 360) * s, right_bottom.y + (y - 144) * s);
    };
    const auto tint = [&](float t) {
        const ImVec4 a = mui::kSecondaryContainer, b = light ? mui::kEmber : mui::kBackground;
        return ImGui::GetColorU32({a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, 1.0f});
    };
    const ImU32 sky = ImGui::GetColorU32(mui::kSecondaryContainer);
    const ImU32 glow = ImGui::GetColorU32(mui::rgb(light ? 0xfff3c7 : 0xffe5ad));
    const ImU32 wall = light ? ImGui::GetColorU32(mui::rgb(0xfff9e9)) : ImGui::GetColorU32(mui::kEmber);
    const ImU32 roof = tint(0.86f);
    const ImU32 front = light ? ImGui::GetColorU32(mui::kTonal) : tint(0.98f);
    const auto rect = [&](float x, float y, float w, float h, ImU32 ink) {
        draw.AddRectFilled(p(x, y), p(x + w, y + h), ink);
    };
    const auto finish_hill = [&](ImU32 color) {
        draw.PathArcTo({right_bottom.x - corner, right_bottom.y - corner}, corner, 0.0f, 1.57079633f);
        draw.PathFillConcave(color);
    };

    draw.AddCircleFilled(p(149, 63), 32 * s, glow);
    if (!light) draw.AddCircleFilled(p(138, 55), 28 * s, sky);
    const ImU32 haze = ImGui::GetColorU32(mui::with_alpha(light ? mui::kPanel : mui::kTonal, light ? 0.68f : 0.18f));
    draw.AddRectFilled(p(67, 56), p(143, 61), haze, 3 * s);
    draw.AddRectFilled(p(89, 51), p(121, 59), haze, 5 * s);
    draw.AddRectFilled(p(278, 43), p(350, 48), haze, 3 * s);
    draw.AddRectFilled(p(294, 38), p(328, 47), haze, 5 * s);
    const auto bird = [&](float x, float y, float r) {
        draw.PathLineTo(p(x - r, y - r * 0.4f));
        draw.PathBezierQuadraticCurveTo(p(x - 1, y - r * 0.4f), p(x, y));
        draw.PathBezierQuadraticCurveTo(p(x + 1, y - r * 0.6f), p(x + r, y - r * 0.7f));
        draw.PathStroke(roof, std::max(1.0f, s * 1.4f));
    };
    bird(177, 32, 6);
    bird(190, 24, 4);
    bird(198, 38, 5);

    draw.PathLineTo(p(0, 144));
    draw.PathBezierCubicCurveTo(p(40, 122), p(79, 53), p(120, 82));
    draw.PathBezierCubicCurveTo(p(178, 118), p(175, 46), p(230, 75));
    draw.PathBezierCubicCurveTo(p(290, 104), p(322, 47), p(360, 65));
    finish_hill(tint(0.19f));
    draw.PathLineTo(p(24, 144));
    draw.PathBezierCubicCurveTo(p(82, 38), p(116, 143), p(225, 90));
    draw.PathBezierCubicCurveTo(p(276, 66), p(312, 105), p(360, 76));
    finish_hill(tint(0.36f));

    // Castle walls, lit faces, towers and a small pennant.
    const auto tower = [&](float x, float y, float w, float h) {
        rect(x, y, w, h, wall);
        rect(x + w * 0.58f, y, w * 0.42f, h, light ? tint(0.48f) : tint(0.24f));
        draw.AddTriangleFilled(p(x - 2, y), p(x + w * 0.5f, y - w * 1.38f), p(x + w + 2, y), roof);
        rect(x + w * 0.22f, y + 5, 2.2f, 5, light ? roof : glow);
    };
    tower(256, 61, 15, 43);
    tower(212, 76, 12, 30);
    rect(214, 80, 76, 28, wall);
    rect(217, 74, 68, 7, roof);
    tower(232, 53, 19, 50);
    tower(273, 68, 16, 41);
    rect(241, 14, 1.5f, 15, front);
    draw.AddTriangleFilled(p(242, 14), p(257, 17), p(242, 21), ImGui::GetColorU32(mui::rgb(0xe77654)));
    for (float x : {226.0f, 256.0f, 263.0f, 269.0f}) rect(x, 85, 2, 5, light ? roof : glow);
    draw.PathLineTo(p(103, 144));
    draw.PathBezierCubicCurveTo(p(153, 129), p(192, 86), p(243, 96));
    draw.PathBezierCubicCurveTo(p(296, 108), p(307, 79), p(360, 93));
    finish_hill(tint(0.65f));

    const auto pine = [&](float x, float y, float h, ImU32 color) {
        draw.AddTriangleFilled(p(x - h * 0.19f, y), p(x, y - h), p(x + h * 0.19f, y), color);
    };
    for (float x : {185.0f, 195.0f, 302.0f, 312.0f}) pine(x, x < 200 ? 110.0f : 99.0f, 24.0f, tint(0.65f));
    pine(323, 115, 45, front);
    pine(339, 108, 64, front);
    pine(351, 112, 40, front);
    pine(90, 136, 32, tint(0.8f));
    pine(102, 135, 45, tint(0.8f));
    draw.PathLineTo(p(51, 144));
    draw.PathBezierCubicCurveTo(p(111, 85), p(167, 151), p(241, 138));
    draw.PathLineTo(p(267, 144));
    draw.PathFillConcave(tint(0.8f));
    draw.PathLineTo(p(151, 144));
    draw.PathBezierCubicCurveTo(p(192, 121), p(225, 131), p(270, 118));
    draw.PathBezierCubicCurveTo(p(308, 109), p(324, 92), p(360, 103));
    finish_hill(front);
}

}  // namespace anvil::manager::ui
