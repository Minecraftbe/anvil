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
#include "material.hpp"

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace anvil::manager {

namespace fs = std::filesystem;
namespace mui = anvil::ui;
using namespace ui;
using i18n::tr;
using i18n::trf;
using ::anvil::ui::kTextWeak;
using update::Updates;

namespace {

// The leading symbol describes the action. Only the trailing radio shows selection.
void draw_update_icon(ImDrawList* draw, ImVec2 center, Updates choice) {
    const float unit = mui::px(1);
    const auto p = [&](float x, float y) { return ImVec2(center.x + x * unit, center.y + y * unit); };
    const auto ink = ImGui::GetColorU32(choice == Updates::Off ? mui::kTextWeak : mui::kEmber);
    if (choice == Updates::Auto) {
        // A soft eight-lobed shape, a rounded square and a circle make
        // the three actions distinguishable without relying on colour.
        for (int i = 0; i < 64; ++i) {
            const float angle = static_cast<float>(i) * (6.2831853f / 64);
            const float r = 20.5f + 1.65f * std::cos(8 * angle);
            draw->PathLineTo(p(r * std::cos(angle), r * std::sin(angle)));
        }
        draw->PathFillConcave(ImGui::GetColorU32(mui::kSecondaryContainer));
    } else if (choice == Updates::Notify) {
        draw->AddRectFilled(p(-20, -20), p(20, 20), ImGui::GetColorU32(mui::kTint), unit * 13);
    } else {
        draw->AddCircleFilled(center, 20 * unit, ImGui::GetColorU32(mui::with_alpha(mui::kTextWeak, 0.10f)));
    }
    const float stroke = 2.0f * unit;
    if (choice == Updates::Auto) {
        draw->AddLine(p(0, -10), p(0, 3), ink, stroke);
        const ImVec2 arrow[] = {p(-5, -2), p(0, 3), p(5, -2)};
        const ImVec2 tray[] = {p(-9, 4), p(-9, 9), p(9, 9), p(9, 4)};
        draw->AddPolyline(arrow, 3, ink, stroke);
        draw->AddPolyline(tray, 4, ink, stroke);
    } else if (choice == Updates::Notify) {
        draw->PathLineTo(p(-9, 6));
        draw->PathLineTo(p(-7, 3));
        draw->PathArcTo(p(0, -1), 7 * unit, 3.14159265f, 6.2831853f);
        draw->PathLineTo(p(7, 3));
        draw->PathLineTo(p(9, 6));
        draw->PathStroke(ink, stroke, ImDrawFlags_Closed);
        draw->AddCircleFilled(p(0, 9), 1.8f * unit, ink);
        draw->AddLine(p(0, -10), p(0, -8), ink, stroke);
    } else {
        draw->AddCircle(center, 10 * unit, ink, 0, stroke);
        draw->AddLine(p(-7, -7), p(7, 7), ink, stroke);
    }
}

// Share the same insets when measuring the row and placing its content.
constexpr float kQuestionPadding = 18.0f;
constexpr float kIconRow = 54.0f;
constexpr float kTextGap = 6.0f;

float choice_title_size() { return std::round(mui::px(21)); }
float choice_body_size() { return std::round(mui::px(16)); }

// Lay out the translated text first so the entire wrapped row is the hit target.
bool option_row(const char* id, const char* label, const std::string& sentence, bool on, bool disabled,
                ImDrawFlags corners, Updates choice = Updates::Ask, ImVec2 tile = {}) {
    const bool wide = tile.x > 0.0f;
    const bool grouped = choice != Updates::Ask;
    const float pad = std::round(mui::px(grouped ? kQuestionPadding : 12.0f));
    const float dot = std::round(mui::px(20));
    const float inset = wide ? pad : pad + std::round(mui::px(grouped ? 54.0f : 32.0f));
    const float trailing = grouped && !wide ? pad + dot + mui::px(16) : pad;
    const float width = wide ? tile.x : ImGui::GetContentRegionAvail().x;
    const ImVec2 at = ImGui::GetCursorScreenPos();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    ImDrawListSplitter layers;
    layers.Split(draw, 2);
    layers.SetCurrentChannel(draw, 1);
    ImGui::BeginDisabled(disabled);
    ImGui::SetCursorScreenPos({at.x + inset, at.y + pad + (wide ? mui::px(kIconRow) : 0.0f)});
    ImGui::BeginGroup();
    const float right = ImGui::GetCursorPosX() + std::max(1.0f, width - inset - trailing);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(mui::px(8), mui::px(grouped ? kTextGap : 4.0f)));
    ImGui::PushFont(on || grouped ? mui::g_title_font : nullptr, grouped ? choice_title_size() : ImGui::GetFontSize());
    mui::text_wrapped_at(label, right);
    ImGui::PopFont();
    ImGui::PushFont(nullptr, grouped ? choice_body_size() : mui::meta_size());
    ImGui::PushStyleColor(ImGuiCol_Text, on ? mui::kTonal : kTextWeak);
    mui::text_wrapped_at(sentence, right);
    ImGui::PopStyleColor();
    ImGui::PopFont();
    ImGui::PopStyleVar();
    ImGui::EndGroup();
    const float height = wide ? tile.y : ImGui::GetItemRectSize().y + pad * 2;
    ImGui::SetCursorScreenPos(at);
    const bool clicked = material::target(id, {width, height});
    const auto state = material::interaction();
    layers.SetCurrentChannel(draw, 0);
    const ImVec2 end(at.x + width, at.y + height);
    const float center_y = at.y + (wide ? pad + mui::px(20) : height * 0.5f);
    const auto base = on ? mui::kSecondaryContainer : grouped ? mui::kPanel : mui::kWindow;
    const auto fill = mui::blend(base, mui::kEmber, state.hover * 0.08f + state.press * 0.08f);
    const float radius = mui::px(grouped ? 24.0f : 16.0f);
    material::surface(*draw, at, end, ImGui::GetColorU32(fill), radius, corners, mui::px(5 + 9 * state.press), state.focus);
    if (grouped) {
        const ImVec2 icon(at.x + pad + mui::px(20), center_y);
        draw_update_icon(draw, icon, choice);
    }
    const float radio_x = grouped ? end.x - pad - dot * 0.5f : at.x + pad + dot * 0.5f;
    const ImVec2 center(radio_x, center_y);
    if (state.hover > 0 || state.press > 0) {
        const float alpha = 0.10f * state.hover + 0.08f * state.press;
        draw->AddCircleFilled(center, mui::px(19), ImGui::GetColorU32(mui::with_alpha(mui::kEmber, alpha)));
    }
    draw->AddCircle(center, dot * 0.46f, ImGui::GetColorU32(on || state.hover > 0 ? mui::kEmber : kTextWeak), 0, mui::px(2));
    if (on) draw->AddCircleFilled(center, mui::px(5), ImGui::GetColorU32(mui::kEmber));
    layers.Merge(draw);
    ImGui::EndDisabled();
    if (disabled && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetMouseCursor(ImGuiMouseCursor_NotAllowed);
    return clicked && !disabled;
}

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
    ImGui::Spacing();
    ImGui::PushFont(mui::g_title_font, std::round(mui::px(26)));
    mui::text_wrapped(tr("How should Anvil update?"));
    ImGui::PopFont();
    ImGui::Spacing();
    const bool can_auto = auto_available();
    // Automatic only while it can work (ADR 0026 point 13); the overlay asks the same.
    struct Choice {
        const char* id;
        Updates value;
        const char* title;
        std::string sentence;
    };
    Choice choices[] = {
        {"ask-auto", Updates::Auto, tr("Update automatically"), sentence_of(Updates::Auto)},
        {"ask-notify", Updates::Notify, tr("Only tell me"), sentence_of(Updates::Notify)},
        {"ask-off", Updates::Off, tr("Never check"), sentence_of(Updates::Off)},
    };
    const int first = can_auto ? 0 : 1;
    const float gap = std::round(mui::px(4));
    const float count = static_cast<float>(IM_ARRAYSIZE(choices) - first);
    const float width = std::floor((ImGui::GetContentRegionAvail().x - gap * (count - 1)) / count);
    // One equal-height row when there is room, otherwise a connected vertical list.
    const bool wide = width >= mui::px(248);
    ImVec2 tile{};
    if (wide) {
        const float padding = 2 * std::round(mui::px(kQuestionPadding));
        const float text_width = width - padding;
        for (int i = first; i < IM_ARRAYSIZE(choices); ++i) {
            ImGui::PushFont(mui::g_title_font, choice_title_size());
            const float title = wrapped_height(choices[i].title, text_width);
            ImGui::PopFont();
            ImGui::PushFont(nullptr, choice_body_size());
            break_sentences(choices[i].sentence, text_width);
            const float body = wrapped_height(choices[i].sentence, text_width);
            ImGui::PopFont();
            tile.y = std::max(tile.y, title + body);
        }
        tile.x = width;
        tile.y = std::ceil(tile.y + padding + mui::px(kIconRow + kTextGap));
    }
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(gap, gap));
    for (int i = first; i < IM_ARRAYSIZE(choices); ++i) {
        if (wide && i != first) ImGui::SameLine();
        const auto& item = choices[i];
        const auto corners = i == first ? (wide ? ImDrawFlags_RoundLeft : ImDrawFlags_RoundTop)
                           : i == IM_ARRAYSIZE(choices) - 1 ? (wide ? ImDrawFlags_RoundRight : ImDrawFlags_RoundBottom)
                                                           : ImDrawFlags_RoundNone;
        if (option_row(item.id, item.title, item.sentence, false, false, corners, item.value, tile)) choose_updates(item.value);
    }
    ImGui::PopStyleVar();
    ImGui::Spacing();
    const auto note = ImGui::GetCursorScreenPos();
    const float indent = std::round(mui::px(32));
    material::info(*ImGui::GetWindowDrawList(), {note.x + mui::px(11), note.y + mui::px(9)}, mui::px(8), ImGui::GetColorU32(kTextWeak));
    ImGui::Indent(indent);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, mui::px(4)));
    ImGui::PushFont(nullptr, choice_body_size());
    // ADR 0016: the check also reads the catalog and the team's list here.
    weak_wrapped(tr("With either check, the Manager and the game also read plugin updates, and the Manager reads withdrawn versions when it starts."));
    weak_wrapped(std::string(tr("One choice counts for the game and Anvil Manager.")) + " " + tr("You can change it later in the settings."));
    ImGui::PopFont();
    ImGui::PopStyleVar();
    ImGui::Unindent(indent);
    ImGui::Spacing();
    ImGui::Spacing();
}

void ManagerApp::draw_updates_list() {
    const Updates now = updates_now();
    const bool can_auto = auto_available();
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(mui::px(8), mui::px(4)));
    if (option_row("updates-auto", tr("Automatic"),
                   can_auto ? sentence_of(Updates::Auto)
                            : std::string(tr("Automatic needs releases signed by the Anvil team. It comes with a later update.")),
                   now == Updates::Auto, !can_auto, ImDrawFlags_RoundTop)) {
        choose_updates(Updates::Auto);
    }
    if (option_row("updates-notify", tr("Tell me"), sentence_of(Updates::Notify), now == Updates::Notify, false, ImDrawFlags_RoundNone)) {
        choose_updates(Updates::Notify);
    }
    if (option_row("updates-off", tr("Off"), sentence_of(Updates::Off), now == Updates::Off, false, ImDrawFlags_RoundBottom)) choose_updates(Updates::Off);
    ImGui::PopStyleVar();
    if (now == Updates::Ask) state_row(mui::Glyph::Attention, sentence_of(Updates::Ask), ::anvil::ui::kInfo);
}

void ManagerApp::draw_updates_block() {
    const bool two = ImGui::GetContentRegionAvail().x > ImGui::GetFontSize() * 30.0f;
    const auto left = [&] {
        mui::heading(tr("Updates"));
        ::anvil::ui::begin_meta();
        ImGui::PushStyleColor(ImGuiCol_Text, kTextWeak);
        if (pin_pending_.valid()) {
            ImGui::TextUnformatted(tr("Checking..."));
        } else if (pin_checked_at_) {
            ::anvil::ui::text_wrapped(trf("Last check: {0}", {when_text(*pin_checked_at_, shown_now())}));
        } else {
            ::anvil::ui::text_wrapped(tr("Not checked since the Manager started."));
        }
        ImGui::PopStyleColor();
        ::anvil::ui::end_meta();
        ImGui::BeginDisabled(pin_pending_.valid() || screenshot_.has_value());
        if (mui::tonal_button(tr("Check now"))) check_pin();
        ImGui::EndDisabled();
        // What the last check found when it offers nothing on the card.
        if (pin_ && !pin_pending_.valid()) {
            if (!pin_->ok()) {
                const bool list = pin_->error == update::Error::PinInvalid || pin_->error == update::Error::PinUnsigned;
                state_row(mui::Glyph::Attention,
                          list ? std::string(tr("The Anvil team's release list can't be read"))
                               : std::string(tr("Check your connection, then try again.")),
                          kWarn);
            } else if (const update::Pin* pin = pin_offer();
                       pin != nullptr && snapshot_ && snapshot_->installation && !update::pin_is_newer(*pin, snapshot_->installation->dll_version)) {
                state_row(mui::Glyph::On, trf("You have the latest release ({0}).", {pin->version}));
            }
        }
    };
    const auto right = [&] {
        draw_updates_list();
        ::anvil::ui::begin_meta();
        weak_wrapped(tr("One choice counts for the game and Anvil Manager."));
        ::anvil::ui::end_meta();
    };
    if (two && ImGui::BeginTable("updates-block", 2, ImGuiTableFlags_NoSavedSettings)) {
        ImGui::TableSetupColumn("what", ImGuiTableColumnFlags_WidthFixed, std::round(mui::px(190)));
        ImGui::TableSetupColumn("list", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        left();
        ImGui::TableNextColumn();
        right();
        ImGui::EndTable();
    } else {
        left();
        ImGui::Spacing();
        right();
    }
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
