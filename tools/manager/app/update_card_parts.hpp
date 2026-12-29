#pragma once

// What the update card's two files draw alike (update_card.cpp: the Anvil this
// Manager carries; pin_card.cpp: the pinned release of ADR 0026).
#include "i18n/translate.hpp"
#include "install.hpp"
#include "ui.hpp"
#include "ui/whats_new.hpp"

#include <cmath>
#include <string>
#include <vector>

namespace anvil::manager::card {

// The package's whats-new.json (the overlay's, which holds Anvil's own notes) in
// the player's language; read once per language.
inline const std::vector<::anvil::ui::ReleaseNotes>& package_releases(const Package& package) {
    static std::string language;
    static std::vector<::anvil::ui::ReleaseNotes> releases;
    static bool read = false;
    const std::string now = i18n::language_code(i18n::language());
    if (read && now == language) return releases;
    read = true;
    language = now;
    releases.clear();
    for (const ZipEntry& entry : package.zip.entries()) {
        if (!entry.path.ends_with("plugins/anvil-overlay/whats-new.json")) continue;
        std::string error;
        if (const auto text = package.zip.read(entry, error)) releases = ::anvil::ui::parse_whats_new(*text, language, error);
        break;
    }
    return releases;
}

inline void title_with_tag(const std::string& title, const std::string& tag_text, bool warn) {
    ui::group("title-tag");
    ui::heading(title, warn ? "warn" : "download");
    ui::tag(tag_text, warn);
    ui::end();
}

inline void step_row(const std::string& text, bool done, bool now) {
    ui::document.add("status", text, {}, done ? "good" : now ? "info" : "muted", done ? "good" : now ? "running" : "pending");
}

}  // namespace anvil::manager::card
