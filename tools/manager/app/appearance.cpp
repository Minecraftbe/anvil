#include "manager_app.hpp"

#include "ui.hpp"
#include "window_chrome.hpp"

#include <algorithm>
#include <array>

namespace anvil::manager {
namespace {
using i18n::N_;
using i18n::tr;
using namespace ui;

struct Option {
    const char* id;
    const char* label;
};

constexpr Option themes[] = {{"light", N_("Light")}, {"dark", N_("Dark")}, {"system", N_("System")}};
constexpr Option accents[] = {{"lavender", N_("Lavender")}, {"blue", N_("Sky blue")}, {"mint", N_("Mint")},
                              {"peach", N_("Peach")}, {"rose", N_("Rose")}, {"teal", N_("Teal")}};

}  // namespace

void ManagerApp::preview_appearance(const std::string& theme, const std::string& accent, const std::string& font,
                                    int size, int weight) {
    if (!screenshot_) return;
    for (const auto& mode : themes) if (theme == mode.id) settings_.theme = theme;
    for (const auto& item : accents) if (accent == item.id) settings_.accent = accent;
    if (!font.empty()) {
        for (const auto& family : installed_fonts()) {
            if (font == family.name || font == family.local_name) settings_.font = &family;
        }
    }
    if (weight == 400 || weight == 600 || weight == 700) settings_.font_weight = weight;
    settings_.font_size = std::clamp(size, ManagerSettings::min_font_size, ManagerSettings::max_font_size);
    accent_dirty_ = true;
}

void ManagerApp::apply_accent() {
    if (!accent_dirty_) return;
    light_theme_ = settings_.theme == "light" || (settings_.theme == "system" && ui::system_light_theme());
    if (!screenshot_) ui::style_caption(window_, light_theme_);
    accent_dirty_ = false;
}

void ManagerApp::draw_appearance() {
    std::string theme = settings_.theme;
    std::string accent = settings_.accent;
    begin_surface("themes", tr("Theme"), "palette");
    group("modes");
    for (const auto& mode : themes) {
        if (option("mode", tr(mode.label), mode.id == theme, {}, mode.id)) theme = mode.id;
    }
    end();
    line();
    heading(tr("Accent color"));
    group("swatches");
    for (const auto& item : accents) {
        if (option("swatch", tr(item.label), item.id == accent, {}, item.id)) accent = item.id;
    }
    end();
    end();

    begin_surface("typography", tr("Typography"), "type");
    const ManagerFont* family = settings_.font;
    const auto& fonts = installed_fonts();
    std::vector<std::string> labels{default_ui_font.name};
    int index = 0;
    for (const auto& font : fonts) {
        if (family == &font) index = static_cast<int>(labels.size());
        labels.push_back(font.local_name.empty() ? font.name : font.name + " · " + font.local_name);
    }
    group("font-fields");
    if (ui::select(tr("Font"), labels, index, {}, "font")) {
        family = index == 0 ? &default_ui_font : &fonts[static_cast<size_t>(index - 1)];
    }
    constexpr std::array weights{400, 600, 700};
    int weight_index = settings_.font_weight == 700 ? 2 : settings_.font_weight == 600 ? 1 : 0;
    ui::select(tr("Font weight"), {tr("Regular"), tr("Semibold"), tr("Bold")}, weight_index, {}, "weight");
    const int weight = weights[static_cast<size_t>(weight_index)];
    std::vector<std::string> sizes;
    for (int n = ManagerSettings::min_font_size; n <= ManagerSettings::max_font_size; ++n) {
        sizes.push_back(std::to_string(n) + " px");
    }
    int size_index = settings_.font_size - ManagerSettings::min_font_size;
    ui::select(tr("Font size"), sizes, size_index);
    int size = size_index + ManagerSettings::min_font_size;
    if (text_button(tr("Reset"), "reset")) size = ManagerSettings::default_font_size;
    end();
    group("sample", "Anvil Manager", "Aa Bb Cc Dd Ee Ff Gg   0123456789");
    wrapped(std::string(tr("Overview")) + "   ·   " + tr("Plugins") + "   ·   " + tr("Catalog") + "   ·   " + tr("Appearance"));
    end();
    end();

    if (!screenshot_ && (weight != settings_.font_weight || size != settings_.font_size || family != settings_.font ||
                         settings_.accent != accent || settings_.theme != theme)) {
        accent_dirty_ = settings_.accent != accent || settings_.theme != theme;
        settings_.theme = theme;
        settings_.accent = accent;
        settings_.font = family;
        settings_.font_size = size;
        settings_.font_weight = weight;
        std::string error;
        save_manager_settings(settings_, error);
    }
}

}  // namespace anvil::manager
