#include "manager_app.hpp"
#include "i18n/translate.hpp"
#include "ui.hpp"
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

void draw_tick(ImVec2 center, float r, ImU32 ink) {
    const ImVec2 points[] = {{center.x - r, center.y}, {center.x - 0.3f * r, center.y + 0.65f * r},
                             {center.x + r, center.y - 0.7f * r}};
    ImGui::GetWindowDrawList()->AddPolyline(points, 3, ink, std::max(1.5f, r * 0.33f));
}

// Draw the same layout in both palettes so the split preview shows the system option.
void miniature(ImVec2 at, float w, float h, const mui::Accent& accent, bool light) {
    auto* draw = ImGui::GetWindowDrawList();
    const auto point = [&](float x, float y) { return ImVec2(at.x + x * w, at.y + y * h); };
    const auto ink = [](int hex) { return ImGui::GetColorU32(mui::rgb(hex)); };
    const auto block = [&](float x, float y, float width, float height, ImU32 color, float radius = 0.05f) {
        draw->AddRectFilled(point(x, y), point(x + width, y + height), color, radius * h);
    };
    const auto primary = ink(accent.primary);
    const auto surface = ink(light ? 0xffffff : 0x25242b);
    const auto line = ink(light ? 0xb7bbc1 : 0x716d7d);
    const auto tinted = ImGui::GetColorU32(mui::rgb(accent.primary, 0.13f));
    block(0, 0, 1, 1, ink(light ? 0xffffff : 0x121116), 0.11f);
    block(0, 0, 1, 1, tinted, 0.11f);
    block(0.035f, 0.11f, 0.215f, 0.13f, primary, 0.07f);
    block(0.035f, 0.33f, 0.215f, 0.13f, ink(accent.checked), 0.07f);
    for (int i = 0; i < 4; ++i) {
        const float y = 0.395f + 0.145f * i;
        const auto color = i == 0 ? primary : line;
        draw->AddCircleFilled(point(0.07f, y), h * 0.025f, color);
        block(0.10f, y - 0.014f, 0.11f, 0.028f, color);
    }
    block(0.285f, 0.06f, 0.68f, 0.88f, surface, 0.10f);
    block(0.32f, 0.13f, 0.61f, 0.36f, ink(accent.checked), 0.08f);
    block(0.36f, 0.23f, 0.20f, 0.052f, ink(accent.tonal));
    block(0.36f, 0.34f, 0.29f, 0.03f, primary);
    draw->AddCircleFilled(point(0.78f, 0.29f), h * 0.075f, ink(0xfff1c2));
    if (!light) draw->AddCircleFilled(point(0.77f, 0.27f), h * 0.065f, ink(accent.checked));
    draw->AddTriangleFilled(point(0.67f, 0.49f), point(0.75f, 0.34f), point(0.83f, 0.49f), primary);
    draw->AddTriangleFilled(point(0.735f, 0.49f), point(0.83f, 0.265f), point(0.90f, 0.49f), ink(accent.tonal));
    block(0.32f, 0.56f, 0.30f, 0.04f, ink(light ? 0x48434e : 0xe6e0e9));
    for (int i = 0; i < 3; ++i) {
        const float x = 0.32f + i * 0.21f;
        block(x, 0.655f, 0.19f, 0.21f, tinted);
        draw->AddCircleFilled(point(x + 0.04f, 0.72f), h * 0.028f, primary);
        block(x + 0.026f, 0.78f, 0.13f, 0.024f, line);
    }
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
    const float h = stack ? 0.0f : std::min(w * 0.54f, 5.6f * em);
    for (const auto& mode : modes) {
        if (!stack && &mode != modes) ImGui::SameLine(0, gap);
        if (ImGui::InvisibleButton(mode.id, {w, h + 2.25f * em}, ImGuiButtonFlags_EnableNav)) theme = mode.id;
        const bool active = theme == mode.id;
        const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
        auto* draw = ImGui::GetWindowDrawList();
        const float radius = em * 0.90f;
        draw->AddRectFilled(a, b, ImGui::GetColorU32(active ? mui::kSecondaryContainer : mui::kRaised), radius);
        if (ImGui::IsItemHovered() || ImGui::IsItemActive()) {
            draw->AddRectFilled(a, b, ImGui::GetColorU32(mui::with_alpha(mui::kText, ImGui::IsItemActive() ? 0.12f : 0.06f)), radius);
        }
        if (active || ImGui::IsItemFocused()) draw->AddRect(a, b, ImGui::GetColorU32(mui::kEmber), radius, mui::px(2));
        if (!stack) {
            const ImVec2 p(a.x + em * 0.5f, a.y + em * 0.5f);
            const bool split = std::string_view(mode.id) == "system";
            const bool light = std::string_view(mode.id) != "dark";
            miniature(p, w - em, h - em * 0.45f, light ? accent.light : accent.colors, light);
            if (split) {
                draw->PushClipRect({a.x + w * 0.5f, a.y}, b, true);
                miniature(p, w - em, h - em * 0.45f, accent.colors, false);
                draw->PopClipRect();
            }
        }
        const float y = b.y - 1.12f * em;
        draw->AddText({std::round(a.x + 0.7f * em), std::round(y - em * 0.5f)},
                      ImGui::GetColorU32(active ? mui::kTonal : mui::kText), tr(mode.label));
        if (active) {
            draw->AddCircleFilled({b.x - 1.15f * em, y}, em * 0.56f, ImGui::GetColorU32(mui::kEmber));
            draw_tick({b.x - 1.15f * em, y}, em * 0.30f, ImGui::GetColorU32(mui::kOnEmber));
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
    const float radius = std::round(1.08f * em);
    int col = 0;
    for (const auto& option : accents) {
        if (col > 0) ImGui::SameLine(0, gap);
        col = (col + 1) % count;
        if (ImGui::InvisibleButton(option.id, {width, em * 4.5f}, ImGuiButtonFlags_EnableNav)) selected = &option;
        const bool active = &option == selected;
        const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
        const ImVec2 center(std::round((a.x + b.x) * 0.5f), a.y + 1.6f * em);
        const auto& colors = light ? option.light : option.colors;
        const auto primary = ImGui::GetColorU32(mui::rgb(colors.primary));
        auto* draw = ImGui::GetWindowDrawList();
        if (active || ImGui::IsItemHovered() || ImGui::IsItemFocused()) {
            draw->AddRectFilled(a, b, ImGui::GetColorU32(mui::rgb(colors.primary, active ? 0.13f : 0.08f)), em * 0.9f);
        }
        // Each swatch shows the primary and its container, like the sidebar and the page.
        draw->AddCircleFilled(center, radius, primary);
        draw->PathArcTo(center, radius, 0.0f, 3.14159265f);
        draw->PathFillConvex(ImGui::GetColorU32(mui::rgb(colors.checked)));
        if (active) {
            draw->AddCircle(center, radius + mui::px(3), primary, 0, mui::px(2));
            draw->AddCircleFilled(center, radius * 0.60f, primary);
            draw_tick(center, radius * 0.34f, ImGui::GetColorU32(mui::rgb(colors.ink)));
        }
        const char* label = tr(option.label);
        const float x = std::round(center.x - ImGui::CalcTextSize(label).x * 0.5f);
        draw->AddText({x, std::round(b.y - 1.38f * em)}, ImGui::GetColorU32(active ? mui::kTonal : mui::kTextWeak), label);
    }
    return selected;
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
    mui::begin_card("colors");
    mui::heading(tr("Theme"));
    std::string theme = settings_.theme;
    theme_picker(theme, accent_for(settings_.accent));
    ImGui::Spacing();
    mui::strong(tr("Accent color"));
    const AccentOption* accent = accent_picker(&accent_for(settings_.accent), light_theme_);
    mui::end_card();
    ImGui::Spacing();
    mui::begin_card("type");
    mui::heading(tr("Typography"));
    const ManagerFont* family = settings_.font;
    const float em = ImGui::GetFontSize();
    const float reset_width = mui::button_width(tr("Reset"));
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
        mui::strong(tr("Font"));
        ImGui::TableNextColumn();
        mui::strong(tr("Font weight"));
        ImGui::TableNextColumn();
        mui::strong(tr("Font size"));
        ImGui::TableNextColumn();
    } else {
        mui::strong(tr("Font"));
    }
    ImGui::SetNextItemWidth(-1.0f);
    if (ImGui::BeginCombo("##font-family", family->name.c_str(), ImGuiComboFlags_HeightLarge)) {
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
    else mui::strong(tr("Font weight"));
    ImGui::SetNextItemWidth(-1.0f);
    if (ImGui::BeginCombo("##font-weight", current)) {
        for (const auto& option : weights) {
            if (ImGui::Selectable(tr(option.label), weight == option.value)) weight = option.value;
            if (weight == option.value) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
    if (table) ImGui::TableNextColumn();
    else mui::strong(tr("Font size"));
    int size = settings_.font_size;
    const bool alongside = available >= size_group;
    ImGui::SetNextItemWidth(alongside ? -reset_width - ImGui::GetStyle().ItemSpacing.x : -1.0f);
    const std::string preview = std::to_string(size) + " px";
    if (ImGui::BeginCombo("##font-size", preview.c_str())) {
        for (int n = ManagerSettings::min_font_size; n <= ManagerSettings::max_font_size; ++n) {
            const std::string label = std::to_string(n) + " px";
            if (ImGui::Selectable(label.c_str(), n == size)) size = n;
            if (n == size) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
    if (alongside) ImGui::SameLine();
    ImGui::BeginDisabled(size == ManagerSettings::default_font_size);
    if (ImGui::Button(tr("Reset"))) size = ManagerSettings::default_font_size;
    ImGui::EndDisabled();
    if (table) ImGui::EndTable();
    ImGui::PopStyleVar();
    ImGui::Spacing();
    ImGui::Separator();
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
    ui::wrapped(tr("Unofficial community project, not affiliated with Paradox Interactive. MIT License."));
    mui::begin_meta();
    weak("Aa Bb Cc   0123456789   1.37.5");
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
