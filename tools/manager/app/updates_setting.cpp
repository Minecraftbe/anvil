// How Anvil updates, in the Manager (ADR 0026 point 15, spec §9, U3): the
// `updates` setting it shares with the overlay, the question while neither
// tool has an answer, the list of Overview's Installation card (the update
// prototype's list B: a row per choice with its sentence), and the check of
// the Anvil pin (catalog/anvil.json from main), which the update card offers.
#include "core/catalog_signature.hpp"
#include "core/log.hpp"
#include "core/settings.hpp"
#include "core/versions.hpp"
#include "i18n/translate.hpp"
#include "manager_app.hpp"
#include "platform.hpp"
#include "ui.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace anvil::manager {

namespace fs = std::filesystem;
using namespace ui;
using i18n::tr;
using i18n::trf;
using update::Updates;

namespace {

std::string sentence_of(Updates value) {
    switch (value) {
    case Updates::Off: return tr("Anvil never checks. Nothing goes online for updates.");
    case Updates::Notify: return tr("Anvil checks once per start and tells you. It downloads only when you click.");
    case Updates::Auto: return tr("Anvil downloads and installs updates by itself and tells you. They start at the next game start.");
    case Updates::Ask: break;
    }
    return tr("Not chosen yet. Anvil asks at the next start.");
}

// "Today, 18:02", or the date for another day.
std::string when_text(const LocalTime& at, const LocalTime& now) {
    char clock[8];
    std::snprintf(clock, sizeof clock, "%02d:%02d", at.hour, at.minute);
    if (at.year == now.year && at.month == now.month && at.day == now.day) return trf("Today, {0}", {clock});
    char day[16];
    std::snprintf(day, sizeof day, "%04d-%02d-%02d", at.year, at.month, at.day);
    return std::string(day) + " " + clock;
}

}  // namespace

ManagerApp::OverlayChoice ManagerApp::read_overlay_choice() const {
    OverlayChoice out;
    if (game_.empty()) return out;
    const SettingsFileResult schema =
        load_settings(versions::installed_standard_plugins(game_ / "anvil") / "anvil-overlay" / "settings.toml");
    if (!schema.file) return out;
    const PlayerSettings player = load_player_settings(*schema.file, game_ / "anvil" / "data" / "anvil-overlay" / "settings.toml");
    for (const Setting& setting : schema.file->settings) {
        if (setting.type != SettingType::Enum || (setting.name != "updates" && setting.name != "release_check")) continue;
        const SettingValue value = player.values[setting.id].value_or(setting.default_value);
        if (value.integer < 0 || static_cast<size_t>(value.integer) >= setting.options.size()) continue;
        const std::string& name = setting.options[static_cast<size_t>(value.integer)].name;
        (setting.name == "updates" ? out.updates : out.release_check) = name;
    }
    return out;
}

Updates ManagerApp::updates_now() const {
    if (screenshot_) {
        if (screenshot_->ask_releases) return Updates::Ask;
        return update::parse_updates(screenshot_->updates).value_or(Updates::Notify);
    }
    const std::optional<std::string_view> own =
        settings_.updates.empty() ? std::nullopt : std::optional<std::string_view>(settings_.updates);
    const std::optional<bool> answer = settings_.asked_releases ? std::optional<bool>(settings_.check_releases) : std::nullopt;
    const auto view = [](const std::optional<std::string>& text) {
        return text ? std::optional<std::string_view>(*text) : std::nullopt;
    };
    return update::manager_updates(own, answer, view(overlay_choice_.updates), view(overlay_choice_.release_check));
}

bool ManagerApp::checks_updates() const {
    const Updates value = updates_now();
    return value == Updates::Notify || value == Updates::Auto;
}

bool ManagerApp::auto_available() const {
    if (screenshot_) return false;
    return !trusted::built_in_keys().empty();
}

void ManagerApp::choose_updates(Updates value) {
    if (screenshot_) return;  // the screenshot mode writes nothing
    settings_.updates = std::string(update::updates_name(value));
    // The older keys say the same, for the Managers and overlays before 1.29 (spec §9).
    if (value != Updates::Ask) {
        settings_.asked_releases = true;
        settings_.check_releases = value == Updates::Notify || value == Updates::Auto;
    }
    std::string error;
    save_manager_settings(settings_, error);
    log_to_folder(ANVIL_LOG_INFO, "Manager: updates = " + settings_.updates);
    if (checks_updates()) check_for_updates();
}

void ManagerApp::draw_updates_question() {
    begin_surface("update-question", tr("How should Anvil update?"), "refresh");
    group("choices");
    if (auto_available() && option("radio", tr("Update automatically"), false, sentence_of(Updates::Auto), "download")) {
        choose_updates(Updates::Auto);
    }
    if (option("radio", tr("Only tell me"), false, sentence_of(Updates::Notify), "bell")) choose_updates(Updates::Notify);
    if (option("radio", tr("Never check"), false, sentence_of(Updates::Off), "silent")) choose_updates(Updates::Off);
    end();
    group("hint", {}, {}, "info");
    // ADR 0016: the check also reads the catalog and the team's list here.
    weak_wrapped(tr("With either check, the Manager and the game also read plugin updates, and the Manager reads withdrawn versions when it starts."));
    weak_wrapped(std::string(tr("One choice counts for the game and Anvil Manager.")) + " " + tr("You can change it later in the settings."));
    end();
    end();
}

void ManagerApp::draw_updates_list() {
    const Updates now = updates_now();
    const bool can_auto = auto_available();
    group("radio-list");
    if (option("radio", tr("Automatic"), now == Updates::Auto,
               can_auto ? sentence_of(Updates::Auto)
                        : std::string(tr("Automatic needs releases signed by the Anvil team. It comes with a later update.")),
               "download", can_auto)) choose_updates(Updates::Auto);
    if (option("radio", tr("Tell me"), now == Updates::Notify, sentence_of(Updates::Notify), "bell")) choose_updates(Updates::Notify);
    if (option("radio", tr("Off"), now == Updates::Off, sentence_of(Updates::Off), "silent")) choose_updates(Updates::Off);
    end();
    if (now == Updates::Ask) state_row(Tone::Info, sentence_of(Updates::Ask));
}

void ManagerApp::draw_updates_block() {
    group("update-check", tr("Updates"), {}, "refresh");
    if (pin_pending_.valid()) {
        weak(tr("Checking..."));
    } else if (pin_checked_at_) {
        weak(trf("Last check: {0}", {when_text(*pin_checked_at_, shown_now())}));
    } else {
        weak(tr("Not checked since the Manager started."));
    }
    if (button(tr("Check now"), "tonal", "refresh", !pin_pending_.valid() && !screenshot_)) check_pin();
    if (pin_ && !pin_pending_.valid()) {
        if (!pin_->ok()) {
            const bool list = pin_->error == update::Error::PinInvalid || pin_->error == update::Error::PinUnsigned;
            state_row(Tone::Warn, list ? tr("The Anvil team's release list can't be read")
                                       : tr("Check your connection, then try again."));
        } else if (const update::Pin* pin = pin_offer(); pin && snapshot_ && snapshot_->installation &&
                   !update::pin_is_newer(*pin, snapshot_->installation->dll_version)) {
            state_row(Tone::Good, trf("You have the latest release ({0}).", {pin->version}));
        }
    }
    end();
    group("update-options");
    draw_updates_list();
    weak(tr("One choice counts for the game and Anvil Manager."));
    end();
}

void ManagerApp::check_pin() {
    if (screenshot_ || pin_pending_.valid()) return;
    const std::wstring source = update_test_source();
    if (!source.empty()) {
        log_to_folder(ANVIL_LOG_WARNING, "Manager: ANVIL_UPDATE_TEST_SOURCE is set: the pin and its files come from " +
                                             u8(fs::path(source)) + ", not from the network");
    }
    pin_pending_ = std::async(std::launch::async, [fetch = update_fetch(), seen = seen_floor(trusted::CatalogFile::Anvil)] {
        return check_manager_update(fetch, seen, ANVIL_VERSION);
    });
}

const update::Pin* ManagerApp::pin_offer() const {
    if (!pin_ || !pin_->ok() || !pin_->pin) return nullptr;
    return &*pin_->pin;
}

}  // namespace anvil::manager
