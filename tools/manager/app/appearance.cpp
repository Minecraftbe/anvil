#include "manager_app.hpp"
#include "i18n/translate.hpp"
#include "ui.hpp"
#include "material.hpp"
#include "window_chrome.hpp"

#include <algorithm>
#include <cmath>

namespace anvil::manager {
namespace mui = ::anvil::ui;
using i18n::N_;
using i18n::tr;
using ui::weak;

namespace {
struct AccentOption {
    const char* id;
    const char* label;
    mui::Accent colors, light;
};
constexpr AccentOption accents[] = {
    {"lavender", N_("Lavender"), mui::lavender, mui::lavender_light},
    {"blue", N_("Sky blue"), {0xabc7ff, 0xd0e1ff, 0x8fb2ef, 0x002f65, 0xd7e3ff, 0x374d71},
     {0x235ba4, 0x184e93, 0x0b417e, 0xffffff, 0x10386c, 0xd8e5ff}},
    {"mint", N_("Mint"), {0x83dbc4, 0xa2ebd8, 0x6ac4ad, 0x00382e, 0xb2f5e2, 0x285449},
     {0x006957, 0x005b4c, 0x004c3f, 0xffffff, 0x004436, 0xc4f0e3}},
    {"peach", N_("Peach"), {0xffb68c, 0xffd2b8, 0xf19c69, 0x512300, 0xffdbc8, 0x66412c},
     {0x944719, 0x813b11, 0x6d310c, 0xffffff, 0x652906, 0xffdec9}},
    {"rose", N_("Rose"), {0xffb1c9, 0xffd3e1, 0xef96b5, 0x571434, 0xffdae6, 0x653448},
     {0x963159, 0x822348, 0x71183c, 0xffffff, 0x671a39, 0xffdae6}},
    {"teal", N_("Teal"), {0x81d5e5, 0xace9f3, 0x6bc1d3, 0x00363f, 0xb9edf7, 0x264f59},
     {0x006476, 0x005764, 0x004852, 0xffffff, 0x003e49, 0xc6eff5}},
};

const AccentOption& accent_for(std::string_view id) {
    for (const auto& option : accents) {
        if (id == option.id) return option;
    }
    return accents[0];
}

// A landscape swatch uses the same palette as the page. Draw both halves
// through the same coordinates for the system theme's day/night split.
void miniature(ImVec2 a, float w, float h, const mui::Accent& accent, bool light) {
    auto& draw = *ImGui::GetWindowDrawList();
    const auto p = [&](float x, float y) { return ImVec2(a.x + x * w, a.y + y * h); };
    const auto base = mui::rgb(accent.checked);
    const auto end = mui::rgb(light ? accent.primary : 0x141318);
    const auto tint = [&](float t) { return ImGui::GetColorU32(mui::blend(base, end, t)); };
    const float r = std::min(h * 0.18f, mui::px(16));
    draw.AddRectFilled(a, p(1, 1), tint(0), r);
    auto sky = ImGui::GetColorU32(mui::rgb(0xfff0b2));
    const float size = h * 0.21f;
    draw.AddCircleFilled(p(0.66f, 0.37f), size, sky);
    if (light) {
        const auto cloud = ImGui::GetColorU32(mui::rgb(0xffffff, 0.7f));
        draw.AddRectFilled(p(0.18f, 0.29f), p(0.41f, 0.35f), cloud, r);
        draw.AddRectFilled(p(0.23f, 0.23f), p(0.33f, 0.32f), cloud, r);
        draw.AddRectFilled(p(0.69f, 0.42f), p(0.89f, 0.47f), cloud, r);
    } else {
        draw.AddCircleFilled({a.x + w * 0.66f - size * 0.38f, a.y + h * 0.31f}, size * 0.87f, tint(0));
        for (const ImVec2 star : {p(0.19f, 0.30f), p(0.34f, 0.18f), p(0.47f, 0.35f), p(0.82f, 0.22f), p(0.9f, 0.34f)}) {
            draw.AddCircleFilled(star, h * 0.018f, sky);
        }
    }
    // Three ridges meet the two lower corners of the swatch.
    const auto finish = [&](ImU32 fill) {
        draw.PathArcTo({a.x + w - r, a.y + h - r}, r, 0, 1.57079633f);
        draw.PathArcTo({a.x + r, a.y + h - r}, r, 1.57079633f, 3.14159265f);
        draw.PathFillConcave(fill);
    };
    draw.PathLineTo(p(0, 0.62f));
    draw.PathBezierCubicCurveTo(p(0.15f, 0.87f), p(0.3f, 0.44f), p(0.48f, 0.56f));
    draw.PathBezierCubicCurveTo(p(0.73f, 0.74f), p(0.76f, 0.38f), p(1, 0.50f));
    finish(tint(0.27f));
    draw.PathLineTo(p(0, 0.53f));
    draw.PathBezierCubicCurveTo(p(0.31f, 0.36f), p(0.39f, 1.04f), p(1, 0.60f));
    finish(tint(0.55f));
    draw.PathLineTo(p(0, 0.78f));
    draw.PathBezierCubicCurveTo(p(0.50f, 1.12f), p(0.54f, 0.58f), p(1, 0.68f));
    finish(tint(0.88f));
}

void theme_picker(std::string& theme, const AccentOption& accent) {
    struct Mode { const char* id; const char* label; };
    constexpr Mode modes[] = {{"light", N_("Light")}, {"dark", N_("Dark")}, {"system", N_("System")}};
    const float em = ImGui::GetFontSize();
    const float width = ImGui::GetContentRegionAvail().x;
    const float gap = std::round(mui::px(12));
    const float tile = std::floor((width - 2 * gap) / 3);
    float need = 5.0f * em;
    for (const auto& mode : modes) need = std::max(need, ImGui::CalcTextSize(tr(mode.label)).x + 2.2f * em);
    const bool stack = tile < need;
    const float w = stack ? width : tile;
    const float h = stack ? 0.0f : std::min(w * 0.49f, 5.0f * em);
    for (const auto& mode : modes) {
        if (!stack && &mode != modes) ImGui::SameLine(0, gap);
        if (material::target(mode.id, {w, h + 2.25f * em})) theme = mode.id;
        const bool active = theme == mode.id;
        const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
        auto* draw = ImGui::GetWindowDrawList();
        const auto state = material::interaction();
        const float radius = std::round(mui::px(20 - 5 * state.press));
        const auto surface = active ? mui::kSecondaryContainer : mui::kWindow;
        const auto fill = mui::blend(surface, mui::kEmber, 0.08f * state.hover + 0.06f * state.press);
        draw->AddRectFilled(a, b, ImGui::GetColorU32(fill), radius);
        if (active) draw->AddRect(a, b, ImGui::GetColorU32(mui::kEmber), radius, mui::px(2));
        if (state.focus) {
            const float outset = mui::px(4);
            draw->AddRect({a.x - outset, a.y - outset}, {b.x + outset, b.y + outset}, ImGui::GetColorU32(mui::kEmber),
                          radius + outset, mui::px(2));
        }
        if (!stack) {
            const float margin = std::round(mui::px(6));
            const ImVec2 p(a.x + margin, a.y + margin);
            const bool split = std::string_view(mode.id) == "system";
            const bool light = std::string_view(mode.id) != "dark";
            miniature(p, w - 2 * margin, h - margin, light ? accent.light : accent.colors, light);
            if (split) {
                draw->PushClipRect({a.x + w * 0.5f, a.y}, b, true);
                miniature(p, w - 2 * margin, h - margin, accent.colors, false);
                draw->PopClipRect();
            }
        }
        const float y = b.y - 1.12f * em;
        draw->AddText({std::round(a.x + 0.7f * em), std::round(y - em * 0.5f)},
                      ImGui::GetColorU32(active ? mui::kTonal : mui::kText), tr(mode.label));
        if (active) {
            draw->AddCircleFilled({b.x - 1.15f * em, y}, em * 0.56f, ImGui::GetColorU32(mui::kEmber));
            material::check(*draw, {b.x - 1.15f * em, y}, em * 0.30f, ImGui::GetColorU32(mui::kOnEmber));
        }
    }
}

const AccentOption* accent_picker(const AccentOption* selected, bool light) {
    const float em = ImGui::GetFontSize();
    const float available = ImGui::GetContentRegionAvail().x;
    const float gap = std::round(mui::px(8));
    float need = 4.0f * em;
    for (const auto& option : accents) need = std::max(need, ImGui::CalcTextSize(tr(option.label)).x + em);
    // Six swatches always fill complete rows, including at the largest type size.
    const float capacity = (available + gap) / (need + gap);
    const int count = capacity >= 6 ? 6 : capacity >= 3 ? 3 : capacity >= 2 ? 2 : 1;
    const float width = std::floor((available + gap) / static_cast<float>(count)) - gap;
    const float radius = std::round(1.10f * em);
    int col = 0;
    for (const auto& option : accents) {
        if (col > 0) ImGui::SameLine(0, gap);
        col = (col + 1) % count;
        if (material::target(option.id, {width, em * 4.5f})) selected = &option;
        const bool active = &option == selected;
        const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
        const ImVec2 center(std::round((a.x + b.x) * 0.5f), a.y + 1.6f * em);
        const auto& colors = light ? option.light : option.colors;
        const auto primary = ImGui::GetColorU32(mui::rgb(colors.primary));
        auto* draw = ImGui::GetWindowDrawList();
        const auto state = material::interaction();
        const auto fill = mui::rgb(colors.primary, (active ? 0.105f : 0.0f) + 0.07f * state.hover + 0.06f * state.press);
        draw->AddRectFilled(a, b, ImGui::GetColorU32(fill), em);
        if (state.focus) draw->AddRect(a, b, primary, em, mui::px(2));
        // The primary, its container and the paired dark/light accent.
        draw->AddCircleFilled(center, radius, primary);
        draw->PathLineTo(center);
        draw->PathArcTo(center, radius, 0.0f, 1.57079633f);
        draw->PathFillConvex(ImGui::GetColorU32(mui::rgb(colors.checked)));
        draw->PathLineTo(center);
        draw->PathArcTo(center, radius, 1.57079633f, 3.14159265f);
        draw->PathFillConvex(ImGui::GetColorU32(mui::rgb(light ? option.colors.primary : option.light.primary)));
        if (active) {
            draw->AddCircle(center, radius + mui::px(4), primary, 0, mui::px(2));
            const auto mark = ImGui::GetColorU32(mui::rgb(colors.ink));
            draw->AddCircleFilled(center, radius * 0.53f, mark);
            material::check(*draw, center, radius * 0.29f, primary);
        }
        const char* label = tr(option.label);
        const float x = std::round(center.x - ImGui::CalcTextSize(label).x * 0.5f);
        draw->AddText({x, std::round(b.y - 1.38f * em)}, ImGui::GetColorU32(active ? mui::kTonal : mui::kTextWeak), label);
    }
    return selected;
}

// Keep the native ImGui popup, search and navigation. The field paints a
// floating label in the outline so long font names have their own baseline.
bool begin_font_field(const char* id, const char* label, const char* value, ImGuiComboFlags flags = 0) {
    const float em = ImGui::GetFontSize();
    const float width = ImGui::CalcItemWidth();
    const float inset = std::round(mui::px(14));
    const auto a = ImGui::GetCursorScreenPos();
    auto* draw = ImGui::GetWindowDrawList();
    // Include the caption in the hit box. A popup that opens upward must
    // clear the top half of the label as well as the field itself.
    const float extra = std::round(mui::px(6));
    ImGui::SetCursorScreenPos({a.x, a.y - 2 * extra});
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {inset, std::round(mui::px(16)) + extra});
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32_BLACK_TRANS);
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, IM_COL32_BLACK_TRANS);
    ImGui::PushStyleColor(ImGuiCol_NavCursor, IM_COL32_BLACK_TRANS);
    const ImVec2 b(a.x + width, a.y + ImGui::GetFrameHeight() - 2 * extra);
    const bool open = ImGui::BeginCombo(id, nullptr, flags | ImGuiComboFlags_NoArrowButton);
    ImGui::PopStyleColor(3);
    ImGui::PopStyleVar(2);
    const bool focus = open || (ImGui::IsItemFocused() && ImGui::GetIO().NavVisible);
    const bool hovered = !open && ImGui::IsItemHovered();
    const auto stroke = focus ? mui::kEmber : hovered ? mui::kText : mui::kControlOutline;
    if (hovered) draw->AddRectFilled(a, b, ImGui::GetColorU32(mui::kWindow), mui::px(8));
    const float y = (a.y + b.y) * 0.5f;
    draw->AddRect(a, b, ImGui::GetColorU32(stroke), mui::px(8), mui::px(focus ? 2.0f : 1.0f));
    const float caption = mui::meta_size();
    auto* font = ImGui::GetFont();
    const float title = font->CalcTextSizeA(caption, FLT_MAX, 0.0f, label).x;
    const float x = a.x + inset;
    draw->AddRectFilled({x - mui::px(4), a.y - mui::px(3)}, {x + title + mui::px(4), a.y + mui::px(3)},
                        ImGui::GetColorU32(mui::kPanel));
    draw->AddText(font, caption, {x, std::round(a.y - caption * 0.5f)},
                  ImGui::GetColorU32(focus ? mui::kEmber : mui::kTextWeak), label);
    const float arrow = b.x - mui::px(20);
    const float r = mui::px(5.5f);
    const float dy = open ? -r * 0.56f : r * 0.56f;
    const float dx = open ? -r : r;
    draw->AddTriangleFilled({arrow - dx, y - dy}, {arrow + dx, y - dy}, {arrow, y + dy}, ImGui::GetColorU32(mui::kTextWeak));
    bool cut = false;
    mui::draw_text_fit(draw, font, {x, std::round(y - em * 0.5f)}, arrow - inset, ImGui::GetColorU32(mui::kText), value, &cut);
    if (cut && !open && (focus || ImGui::IsItemHovered())) ImGui::SetTooltip("%s", value);
    return open;
}

}  // namespace

void ManagerApp::apply_accent(bool style_reset) {
    if (!style_reset && !accent_dirty_) return;
    light_theme_ = settings_.theme == "light" || (settings_.theme == "system" && ui::system_light_theme());
    const auto& accent = accent_for(settings_.accent);
    mui::apply_colors(light_theme_ ? accent.light : accent.colors, light_theme_, true);
    if (!screenshot_) ui::style_caption(window_, light_theme_);
    accent_dirty_ = false;
}

void ManagerApp::draw_appearance() {
    ui::begin_surface("colors", tr("Theme"));
    std::string theme = settings_.theme;
    theme_picker(theme, accent_for(settings_.accent));
    ImGui::Spacing();
    mui::heading(tr("Accent color"));
    const AccentOption* accent = accent_picker(&accent_for(settings_.accent), light_theme_);
    mui::end_card();
    ImGui::Spacing();
    ui::begin_surface("type", tr("Typography"));
    const ManagerFont* family = settings_.font;
    const float em = ImGui::GetFontSize();
    const float reset_width = std::round(mui::button_width(tr("Reset")) + mui::px(10));
    struct Weight { int value; const char* label; };
    constexpr Weight weights[] = {{400, N_("Regular")}, {600, N_("Semibold")}, {700, N_("Bold")}};
    int weight = settings_.font_weight;
    const char* current = nullptr;
    float weight_width = ImGui::CalcTextSize(tr("Font weight")).x;
    for (const auto& option : weights) {
        const char* label = tr(option.label);
        if (option.value == weight) current = label;
        weight_width = std::max(weight_width, mui::button_width(label) + ImGui::GetFrameHeight());
    }
    const float available = ImGui::GetContentRegionAvail().x;
    const float size_width = std::max(6.0f * em, ImGui::CalcTextSize(tr("Font size")).x);
    const float size_group = size_width + ImGui::GetStyle().ItemSpacing.x + reset_width;
    const bool wide = available >= 15 * em + weight_width + size_group;
    // Table cells share a baseline even when the font name and the label use different faces.
    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(std::round(em * 0.45f), std::round(mui::px(3))));
    const bool table = wide && ImGui::BeginTable("font-fields", 3, ImGuiTableFlags_NoSavedSettings | ImGuiTableFlags_NoPadOuterX);
    if (table) {
        ImGui::TableSetupColumn("family", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("weight", ImGuiTableColumnFlags_WidthFixed, weight_width);
        ImGui::TableSetupColumn("size", ImGuiTableColumnFlags_WidthFixed, size_group);
        ImGui::TableNextColumn();
    }
    ImGui::SetNextItemWidth(-1.0f);
    if (begin_font_field("##font-family", tr("Font"), family->name.c_str(), ImGuiComboFlags_HeightLarge)) {
        static ImGuiTextFilter search;
        if (ImGui::IsWindowAppearing()) {
            search.Clear();
            ImGui::SetKeyboardFocusHere();
        }
        ImGui::SetNextItemWidth(-1.0f);
        const bool filtered = search.DrawWithHint("##filter", tr("Search fonts"));
        const float height = std::min(9.0f * ImGui::GetTextLineHeightWithSpacing(), ImGui::GetMainViewport()->WorkSize.y * 0.4f);
        ImGui::BeginChild("families", ImVec2(0, height));
        if (filtered || ImGui::IsWindowAppearing()) ImGui::SetScrollY(0);
        bool found = false;
        const auto row = [&](const ManagerFont& font) {
            const std::string label = font.local_name.empty() ? font.name : font.name + " · " + font.local_name;
            if (!search.PassFilter(label.c_str())) return;
            found = true;
            if (ImGui::Selectable(label.c_str(), family == &font)) {
                family = &font;
                ImGui::CloseCurrentPopup();
            }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", label.c_str());
        };
        row(default_ui_font);
        for (const auto& font : installed_fonts()) row(font);
        if (!found) weak(tr("No matching fonts"));
        ImGui::EndChild();
        ImGui::EndCombo();
    }
    if (table) ImGui::TableNextColumn();
    else ImGui::Spacing();
    ImGui::SetNextItemWidth(-1.0f);
    if (begin_font_field("##font-weight", tr("Font weight"), current)) {
        for (const auto& option : weights) {
            if (ImGui::Selectable(tr(option.label), weight == option.value)) weight = option.value;
            if (weight == option.value) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
    if (table) ImGui::TableNextColumn();
    else ImGui::Spacing();
    int size = settings_.font_size;
    const bool alongside = available >= size_group;
    const float size_y = ImGui::GetCursorPosY();
    ImGui::SetNextItemWidth(alongside ? -reset_width - ImGui::GetStyle().ItemSpacing.x : -1.0f);
    const std::string preview = std::to_string(size) + " px";
    if (begin_font_field("##font-size", tr("Font size"), preview.c_str())) {
        for (int n = ManagerSettings::min_font_size; n <= ManagerSettings::max_font_size; ++n) {
            const std::string label = std::to_string(n) + " px";
            if (ImGui::Selectable(label.c_str(), n == size)) size = n;
            if (n == size) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
    if (alongside) {
        ImGui::SameLine();
        ImGui::SetCursorPosY(size_y + std::round(mui::px(6)));
    }
    ImGui::BeginDisabled(size == ManagerSettings::default_font_size);
    if (mui::tonal_button(tr("Reset"), {reset_width, std::round(mui::px(40))})) size = ManagerSettings::default_font_size;
    ImGui::EndDisabled();
    if (table) ImGui::EndTable();
    ImGui::PopStyleVar();
    ImGui::Spacing();
    const float sample = std::round(4 * em);
    if (available >= 21 * em) {
        const auto at = ImGui::GetCursorScreenPos();
        auto* draw = ImGui::GetWindowDrawList();
        draw->AddRectFilled(at, {at.x + sample, at.y + sample}, ImGui::GetColorU32(mui::kSecondaryContainer), em);
        ImGui::PushFont(nullptr, std::round(2.0f * em));
        const auto bounds = ImGui::CalcTextSize("Aa");
        draw->AddText({at.x + std::round((sample - bounds.x) * 0.5f), at.y + std::round((sample - bounds.y) * 0.5f)},
                      ImGui::GetColorU32(mui::kTonal), "Aa");
        ImGui::PopFont();
        ImGui::Dummy({sample, sample});
        ImGui::SameLine(0, em);
    }
    ImGui::BeginGroup();
    mui::heading("Anvil Manager");
    ui::wrapped(std::string(tr("Overview")) + "   ·   " + tr("Plugins") + "   ·   " + tr("Catalog") + "   ·   " + tr("Appearance"));
    mui::begin_meta();
    ui::weak_wrapped("Aa Bb Cc Dd Ee Ff Gg   0123456789");
    mui::end_meta();
    ImGui::EndGroup();
    mui::end_card();
    if (!screenshot_ && (weight != settings_.font_weight || size != settings_.font_size || family != settings_.font ||
                         settings_.accent != accent->id || settings_.theme != theme)) {
        accent_dirty_ = settings_.accent != accent->id || settings_.theme != theme;
        settings_.theme = theme;
        settings_.accent = accent->id;
        settings_.font = family;
        settings_.font_size = size;
        settings_.font_weight = weight;
        std::string error;
        save_manager_settings(settings_, error);
    }
}

}  // namespace anvil::manager
