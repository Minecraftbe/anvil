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
    const auto block = [&](float x, float y, float width, float height, int color) {
        draw->AddRectFilled({at.x + w * x, at.y + h * y}, {at.x + w * (x + width), at.y + h * (y + height)},
                            ImGui::GetColorU32(mui::rgb(color)), h * 0.1f);
    };
    block(0, 0, 1, 1, light ? 0xeeeaf4 : 0x17151c);
    block(0.05f, 0.12f, 0.25f, 0.16f, accent.primary);
    for (int i = 0; i < 3; ++i) block(0.07f, 0.40f + i * 0.18f, 0.19f, 0.05f, light ? 0xbab4c4 : 0x645f70);
    block(0.35f, 0.12f, 0.60f, 0.76f, light ? 0xffffff : 0x302d38);
    block(0.41f, 0.25f, 0.28f, 0.075f, light ? 0x393443 : 0xe7e1eb);
    block(0.41f, 0.43f, 0.47f, 0.055f, light ? 0xc4becb : 0x767180);
    block(0.41f, 0.61f, 0.22f, 0.15f, accent.primary);
}

void theme_picker(std::string& theme, const AccentOption& accent) {
    struct Mode { const char* id; const char* label; };
    constexpr Mode modes[] = {{"light", N_("Light")}, {"dark", N_("Dark")}, {"system", N_("System")}};
    const float em = ImGui::GetFontSize();
    const float width = ImGui::GetContentRegionAvail().x;
    const float gap = ImGui::GetStyle().ItemSpacing.x;
    const float tile = std::floor((width - 2 * gap) / 3);
    float need = 5.0f * em;
    for (const auto& mode : modes) need = std::max(need, ImGui::CalcTextSize(tr(mode.label)).x + 2.2f * em);
    const bool stack = tile < need;
    const float w = stack ? width : tile;
    const float h = stack ? 0.0f : std::min(w * 0.46f, 5.25f * em);
    for (const auto& mode : modes) {
        if (!stack && &mode != modes) ImGui::SameLine();
        if (ImGui::InvisibleButton(mode.id, {w, h + 2.25f * em}, ImGuiButtonFlags_EnableNav)) theme = mode.id;
        const bool active = theme == mode.id;
        const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
        auto* draw = ImGui::GetWindowDrawList();
        const float radius = em * 0.76f;
        draw->AddRectFilled(a, b, ImGui::GetColorU32(active ? mui::kTint : ImGui::IsItemHovered() ? mui::kFrame : mui::kRaised), radius);
        if (active) draw->AddRect(a, b, ImGui::GetColorU32(mui::kEmber), radius, mui::px(2));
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
        if (active) draw_tick({b.x - em, y}, em * 0.38f, ImGui::GetColorU32(mui::kEmber));
    }
}

const AccentOption* accent_picker(const AccentOption* selected, bool light) {
    const float em = ImGui::GetFontSize();
    const float gap = ImGui::GetStyle().ItemSpacing.x;
    const float available = ImGui::GetContentRegionAvail().x;
    const float step = std::max(1.0f, std::min(2.6f * em, std::floor((available - 5 * gap) / 6)));
    for (const auto& option : accents) {
        if (&option != accents) ImGui::SameLine();
        if (ImGui::InvisibleButton(option.id, {step, step}, ImGuiButtonFlags_EnableNav)) selected = &option;
        const auto& colors = light ? option.light : option.colors;
        const auto at = ImGui::GetItemRectMin();
        const ImVec2 center(at.x + step * 0.5f, at.y + step * 0.5f);
        const auto fill = ImGui::GetColorU32(mui::rgb(colors.primary));
        auto* draw = ImGui::GetWindowDrawList();
        draw->AddCircleFilled(center, step * 0.36f, fill);
        if (&option == selected) {
            draw->AddCircle(center, step * 0.46f, fill, 0, mui::px(2));
            draw_tick(center, step * 0.17f, ImGui::GetColorU32(mui::rgb(colors.ink)));
        } else if (ImGui::IsItemHovered()) {
            draw->AddCircle(center, step * 0.46f, fill);
        }
        if (ImGui::IsItemHovered() || ImGui::IsItemFocused()) ImGui::SetTooltip("%s", tr(option.label));
    }
    if (available > 6 * (step + gap) + ImGui::CalcTextSize(tr(selected->label)).x) {
        ImGui::SameLine();
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + std::round((step - em) * 0.5f));
    }
    weak(tr(selected->label));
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
    ImGui::Spacing();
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
    const bool wide = available > 31 * em + weight_width + reset_width;
    if (wide) ImGui::BeginGroup();
    mui::strong(tr("Font"));
    const float font_width = std::min(ImGui::GetContentRegionAvail().x, 21.0f * ImGui::GetFontSize());
    ImGui::SetNextItemWidth(font_width);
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
    if (wide) {
        ImGui::EndGroup();
        ImGui::SameLine(0, em);
        ImGui::BeginGroup();
    }
    mui::strong(tr("Font weight"));
    ImGui::SetNextItemWidth(std::min(available, weight_width));
    if (ImGui::BeginCombo("##font-weight", current)) {
        for (const auto& option : weights) {
            if (ImGui::Selectable(tr(option.label), weight == option.value)) weight = option.value;
            if (weight == option.value) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
    if (wide) {
        ImGui::EndGroup();
        ImGui::SameLine(0, em);
        ImGui::BeginGroup();
    }
    mui::strong(tr("Font size"));
    int size = settings_.font_size;
    ImGui::SetNextItemWidth(6.0f * ImGui::GetFontSize());
    const std::string preview = std::to_string(size) + " px";
    if (ImGui::BeginCombo("##font-size", preview.c_str())) {
        for (int n = ManagerSettings::min_font_size; n <= ManagerSettings::max_font_size; ++n) {
            const std::string label = std::to_string(n) + " px";
            if (ImGui::Selectable(label.c_str(), n == size)) size = n;
            if (n == size) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(size == ManagerSettings::default_font_size);
    if (ImGui::Button(tr("Reset"))) size = ManagerSettings::default_font_size;
    ImGui::EndDisabled();
    if (wide) ImGui::EndGroup();
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    ImGui::PushStyleColor(ImGuiCol_Text, mui::kEmber);
    mui::heading("Anvil Manager");
    ImGui::PopStyleColor();
    ui::wrapped(tr("Unofficial community project, not affiliated with Paradox Interactive. MIT License."));
    mui::begin_meta();
    weak("Aa Bb Cc   0123456789   1.37.5");
    mui::end_meta();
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
