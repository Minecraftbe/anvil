// A small vector landscape for Overview. It is anchored to the lower right
// of the header, leaving the text and its wrapping independent of the scene.
#pragma once

#include "ui/imgui_colors.hpp"

#include <imgui.h>
#include <imgui_internal.h>

#include <algorithm>
#include <cmath>

namespace anvil::manager::ui {

inline void overview_landscape(ImDrawList& draw, ImVec2 a, ImVec2 b, float width, float radius, bool light, bool connected) {
    namespace m = ::anvil::ui;
    const auto sky = m::blend(m::kSecondaryContainer, m::kPanel, light ? 0.30f : 0.20f);
    const auto horizon = m::blend(m::kSecondaryContainer, m::kEmber, light ? 0.07f : 0.14f);
    const auto color = [](ImVec4 c) { return ImGui::GetColorU32(c); };
    const int first = draw.VtxBuffer.Size;
    draw.AddRectFilled(a, b, color(sky), radius, connected ? ImDrawFlags_RoundTop : ImDrawFlags_RoundAll);
    if (width <= 0) return;
    ImGui::ShadeVertsLinearColorGradientKeepAlpha(&draw, first, draw.VtxBuffer.Size, {b.x - width, a.y}, b,
                                                   color(sky), color(horizon));

    // The master drawing is 440 x 165. Heights are measured from the bottom
    // edge so longer translations can grow the header above it.
    const float s = width / 440.0f;
    const auto p = [&](float x, float y) { return ImVec2(b.x + (x - 440) * s, b.y + (y - 165) * s); };
    const auto rect = [&](float x, float y, float w, float h, ImU32 ink, float r = 0.0f) {
        draw.AddRectFilled(p(x, y), p(x + w, y + h), ink, r * s);
    };
    const auto shade = [&](float t) { return color(m::blend(horizon, light ? m::kEmber : m::kBackground, t)); };
    const ImU32 ivory = color(m::rgb(light ? 0xfffbeb : 0xffe6a6));
    const ImU32 foreground = light ? color(m::kTonal) : shade(0.96f);
    const ImU32 stone = light ? ivory : color(m::blend(m::kEmber, horizon, 0.24f));
    const ImU32 roof = light ? shade(0.90f) : shade(0.69f);
    const ImU32 cloud = color(m::with_alpha(m::kPanel, 0.74f));
    const auto finish = [&](ImU32 ink) {
        if (connected) draw.PathLineTo(b);
        else draw.PathArcTo({b.x - radius, b.y - radius}, radius, 0, 1.57079633f);
        draw.PathFillConcave(ink);
    };

    if (light) {
        draw.AddCircleFilled(p(188, 73), 50 * s, color(m::rgb(0xfff5bf, 0.28f)));
        draw.AddCircleFilled(p(188, 73), 40 * s, color(m::rgb(0xffefae)));
        // Two small cloud banks cross the sun at different depths.
        rect(100, 63, 80, 7, cloud, 4);
        rect(121, 56, 35, 9, cloud, 5);
        rect(348, 42, 72, 6, cloud, 3);
        rect(363, 36, 30, 8, cloud, 4);
        for (const ImVec2 bird : {ImVec2(232, 37), ImVec2(246, 28), ImVec2(253, 44)}) {
            const auto x = bird.x, y = bird.y;
            draw.PathLineTo(p(x - 6, y - 2));
            draw.PathBezierQuadraticCurveTo(p(x - 2, y - 2), p(x, y + 1));
            draw.PathBezierQuadraticCurveTo(p(x + 1, y - 3), p(x + 6, y - 4));
            draw.PathStroke(roof, std::max(1.0f, 1.6f * s));
        }
    } else {
        // Use a crescent path so the sky gradient shows through the cutout.
        draw.PathArcTo(p(190, 52), 26 * s, -1.45f, 2.68f);
        draw.PathBezierCubicCurveTo(p(189, 70), p(205, 45), p(193, 26));
        draw.PathFillConcave(ivory);
        for (const ImVec2 star : {ImVec2(122, 69), ImVec2(246, 33), ImVec2(378, 47), ImVec2(156, 30), ImVec2(235, 80)}) {
            const auto x = star.x, y = star.y;
            const ImVec2 glint[] = {p(x, y - 4), p(x + 1, y - 1), p(x + 3.5f, y), p(x + 1, y + 1),
                                    p(x, y + 4), p(x - 1, y + 1), p(x - 3.5f, y), p(x - 1, y - 1)};
            draw.AddConcavePolyFilled(glint, 8, ivory);
        }
    }

    // Distant peaks and a soft valley. Keep the leading slope low so it
    // stays below the subtitle even on narrow screens.
    draw.PathLineTo(p(0, 165));
    draw.PathBezierCubicCurveTo(p(80, 155), p(115, 112), p(150, 103));
    draw.PathLineTo(p(184, 82));
    draw.PathLineTo(p(205, 94));
    draw.PathLineTo(p(249, 60));
    draw.PathLineTo(p(308, 103));
    draw.PathLineTo(p(347, 77));
    draw.PathLineTo(p(367, 82));
    draw.PathLineTo(p(410, 60));
    draw.PathLineTo(p(440, 75));
    finish(shade(0.20f));
    draw.AddTriangleFilled(p(185, 110), p(249, 60), p(232, 115), shade(0.31f));
    const ImVec2 snow[] = {p(220, 83), p(249, 60), p(275, 79), p(250, 72), p(245, 78), p(241, 74)};
    draw.AddConcavePolyFilled(snow, 6, color(m::with_alpha(light ? m::kPanel : m::kTonal, light ? 0.77f : 0.30f)));
    draw.PathLineTo(p(0, 165));
    draw.PathBezierCubicCurveTo(p(84, 163), p(127, 79), p(192, 104));
    draw.PathBezierCubicCurveTo(p(243, 125), p(300, 78), p(358, 98));
    draw.PathLineTo(p(440, 80));
    finish(shade(0.36f));

    // Reflect the light on the lake between the two headlands.
    draw.PathLineTo(p(86, 165));
    draw.PathLineTo(p(129, 120));
    draw.PathLineTo(p(312, 120));
    draw.PathLineTo(p(242, 165));
    draw.PathFillConvex(color(m::blend(sky, m::kEmber, light ? 0.17f : 0.09f)));
    for (const ImVec2 glint : {ImVec2(190, 125), ImVec2(178, 130), ImVec2(197, 135), ImVec2(187, 141)}) {
        rect(glint.x - 13, glint.y, 26, 2, ivory, 1);
    }

    // A fortified town above the lake. Each tower has a lit and a shaded face.
    const auto tower = [&](float x, float y, float w) {
        rect(x, y, w, 118 - y, stone);
        rect(x + w * 0.6f, y, w * 0.4f, 118 - y, shade(0.43f));
        const float tip = y - w * 1.32f;
        draw.AddTriangleFilled(p(x - 2, y), p(x + w * 0.5f, tip), p(x + w + 2, y), roof);
        draw.AddTriangleFilled(p(x - 2, y), p(x + w * 0.5f, tip), p(x + w * 0.35f, y), shade(0.72f));
        rect(x + w * 0.2f, y + 5, 3, 7, light ? roof : ivory, 1.4f);
    };
    tower(321, 67, 17);
    tower(283, 76, 14);
    rect(276, 88, 82, 30, stone);
    rect(276, 81, 84, 8, roof);
    tower(301, 56, 21);
    tower(341, 72, 18);
    tower(267, 87, 13);
    for (const float x : {286.0f, 293.0f, 325.0f, 332.0f}) rect(x, 95, 3, 6, light ? roof : ivory, 1);
    rect(310.5f, 13, 1.8f, 17, foreground);
    const ImVec2 flag[] = {p(312, 13), p(334, 16), p(327, 20), p(333, 24), p(312, 21)};
    draw.AddConcavePolyFilled(flag, 5, color(m::rgb(0xf47751)));

    const auto tree = [&](float x, float y, float h, ImU32 ink) {
        draw.AddTriangleFilled(p(x - h * 0.20f, y), p(x, y - h), p(x + h * 0.20f, y), ink);
    };
    const auto hill = shade(0.65f);
    tree(255, 122, 34, hill);
    tree(244, 126, 25, hill);
    tree(369, 115, 28, hill);
    tree(382, 115, 39, hill);
    draw.PathLineTo(p(210, 165));
    draw.PathBezierCubicCurveTo(p(245, 117), p(284, 94), p(336, 108));
    draw.PathBezierCubicCurveTo(p(386, 119), p(406, 81), p(440, 87));
    finish(hill);

    const auto trees = shade(0.82f);
    tree(96, 148, 32, trees);
    tree(109, 146, 42, trees);
    tree(122, 149, 24, trees);
    draw.PathLineTo(p(43, 165));
    draw.PathBezierCubicCurveTo(p(108, 100), p(166, 164), p(267, 165));
    draw.PathFillConcave(trees);
    tree(393, 131, 50, foreground);
    tree(409, 127, 69, foreground);
    tree(426, 132, 48, foreground);
    draw.PathLineTo(p(170, 165));
    draw.PathBezierCubicCurveTo(p(223, 144), p(260, 161), p(313, 140));
    draw.PathBezierCubicCurveTo(p(360, 122), p(401, 111), p(440, 117));
    finish(foreground);
}

}  // namespace anvil::manager::ui
