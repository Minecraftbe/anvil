// Translations, source warnings, confirmation contents and edit lists must
// be the same whether the host is the overlay or the standalone Manager.
#include "ui/plugins_view.hpp"
#include "ui/plugin_facts.hpp"
#include "ui/setting_field.hpp"
#include "i18n/translate.hpp"

#include <algorithm>
#include <utility>

namespace anvil::ui {

using i18n::N_;
using i18n::tr;
using i18n::trf;
using i18n::trn;

namespace presentation {

std::string name_of(const Snapshot& model, const std::string& id) {
    const PluginSnap* p = find_plugin(model, id);
    return p != nullptr ? p->name : id;
}

std::string names_of(const Snapshot& model, const std::vector<std::string>& ids) {
    std::string out;
    for (const std::string& id : ids) out += (out.empty() ? "" : ", ") + name_of(model, id);
    return out;
}

size_t index_of(const Snapshot& model, std::string_view id) {
    for (size_t i = 0; i < model.plugins.size(); ++i) {
        if (model.plugins[i].id == id) return i;
    }
    return SIZE_MAX;
}

size_t setting_index(const PluginSnap& p, std::string_view name) {
    for (size_t s = 0; s < p.settings.size(); ++s) {
        if (p.settings[s].name == name) return s;
    }
    return SIZE_MAX;
}

// A module in this game, when it is not simply running (the overlay's second state).
std::string in_game_text(InGame state) {
    switch (state) {
        case InGame::Off: return tr("off in this game");
        case InGame::OffWithPlugin: return tr("off with its plugin in this game");
        case InGame::KeptOutOfIronman: return tr("kept out of this game: not allowed in ironman");
        case InGame::KeptOutOfMultiplayer: return tr("kept out of this game: not allowed in multiplayer");
        case InGame::Runs: break;
    }
    return {};
}

// A section of the list, untranslated (marked for the catalogs).
const char* section_name(Origin origin) {
    switch (origin) {
        case Origin::FromMod: return i18n::N_("From mods");
        case Origin::WithAnvil: return i18n::N_("Comes with Anvil");
        case Origin::Own: break;
    }
    return i18n::N_("Your plugins");
}

// A pill of the strip says why in its tooltip, as the list entry does.
const char* look_words(LookItem::Why why) {
    switch (why) {
        case LookItem::Why::Harmful: return tr("known to be harmful");
        case LookItem::Why::WithdrawnSecurity: return tr("withdrawn · security problem");
        case LookItem::Why::Withdrawn: return tr("withdrawn");
        case LookItem::Why::Waits: break;
    }
    return tr("waits for you");
}

}  // namespace presentation

using namespace presentation;

std::string entry_line(const EntryLine& line) {
    using K = EntryLine::Kind;
    switch (line.kind) {
        case K::Off: return tr("off");
        case K::NeedsPlugin: return trf("off: needs {0}", {line.name});
        case K::NotInstalled: return trf("off: needs {0}, which is not installed", {line.name});
        case K::CannotLoad: return tr("cannot load");
        case K::Failed: return tr("failed");
        case K::WaitsForApproval: return tr("waits for approval");
        case K::UpdateWaits: return trf("update {0} waits for approval", {line.name});
        case K::KeptOutOfIronman: return tr("kept out of ironman");
        case K::KeptOutOfMultiplayer: return tr("kept out of multiplayer");
        case K::Withdrawn:
            switch (line.withdrawal) {
                case WithdrawalKind::Security: return tr("withdrawn · security problem");
                case WithdrawalKind::Crash: return tr("withdrawn · crashes the game");
                case WithdrawalKind::Gameplay: return tr("withdrawn · breaks the game");
                case WithdrawalKind::Other: break;
            }
            return tr("withdrawn");
        case K::WithdrawnKept: return tr("withdrawn · kept by you");
        case K::Harmful: return tr("known to be harmful");
        case K::Held: return tr("known to be harmful · not loaded");
        case K::Summary: break;
    }
    std::string text;
    const auto add = [&](const std::string& part) { text += (text.empty() ? "" : " · ") + part; };
    if (line.modules > 0) {
        add(trf("{0} of {1} modules on", {std::to_string(line.modules_on), std::to_string(line.modules)}));
    } else if (line.settings > 0) {
        add(trn("{0} setting|{0} settings", static_cast<long long>(line.settings)));
    }
    if (line.changed > 0) add(trf("{0} changed", {std::to_string(line.changed)}));
    if (text.empty() && line.changes_game) add(tr("changes the game"));
    if (text.empty()) add(tr("on"));  // the glyph's state in words
    return text;
}

std::string where_sentence(const Switches& s, const Offers& offers) {
    if (!s.on) return tr("Off: it does not load.");
    std::string text = s.allow_ironman && s.allow_multiplayer ? tr("Runs in normal games, ironman and multiplayer.")
                       : s.allow_ironman                    ? tr("Runs in normal games and ironman.")
                       : s.allow_multiplayer                ? tr("Runs in normal games and multiplayer.")
                                                            : tr("Runs in normal games.");
    if (!s.allow_ironman) {
        text += " " + std::string(offers.ironman ? tr("Kept out of ironman unless you allow it.") : tr("Its author keeps it out of ironman."));
    }
    if (!s.allow_multiplayer) {
        text += " " + std::string(offers.multiplayer ? tr("Kept out of multiplayer unless you allow it.")
                                                     : tr("Its author keeps it out of multiplayer."));
    }
    return text;
}

std::string switch_word(bool on) { return on ? tr("on") : tr("off"); }
std::string allow_word(bool on) { return on ? tr("allowed") : tr("not allowed"); }

std::string profile_option_label(const PluginSnap& plugin, const std::string& name, const std::string& label) {
    if (name == "auto") return trf("Automatic ({0})", {plugin.profile.automatic_label});
    if (name == "custom") return tr("Custom");
    return label;
}

// "It won't load from the next start, and neither will Anvil Map, which needs it."
std::string revoke_question(const Snapshot& model, const std::vector<std::string>& needed_by) {
    if (needed_by.empty()) return tr("It won't load from the next start.");
    std::string names;
    for (const std::string& id : needed_by) {
        const PluginSnap* p = find_plugin(model, id);
        names += (names.empty() ? "" : ", ") + (p != nullptr ? p->name : id);
    }
    return trn("It won't load from the next start, and neither will {1}, which needs it.|"
               "It won't load from the next start, and neither will {1}, which need it.",
               static_cast<long long>(needed_by.size()), {names});
}

std::string waits_text(const std::string& update, const std::string& running) {
    return update.empty() ? std::string(tr("Waits for your approval. It doesn't load yet."))
                          : trf("Update {0} waits for you. {1} runs until then.", {update, running});
}

std::string PluginsHost::disable_label() const { return tr("Disable"); }
std::optional<ListOptIn> PluginsHost::list_opt_in() const { return std::nullopt; }

Confirm list_on_confirm() {
    Confirm c;
    c.title = tr("Approve from the team's list?");
    c.rows = {{Icon::Listed, tr("Plugin versions on the Anvil team's list load without asking you. The team reads "
                                "each version's code before adding it, except its own plugins' versions from "
                                "when the list began.")},
              {Icon::Folder, tr("It covers the plugin's own folder, not the rest of its mod.")},
              {Icon::Clock, tr("New versions still wait for you until they're listed.")},
              {Icon::Pc, tr("It's not a safety guarantee: plugins run with full access to your PC.")}};
    c.notes = {tr("Anvil downloads the list from GitHub each time the game or Manager starts. GitHub sees your address and "
                  "when you start, not which plugins or mods you have. If you revoke a plugin yourself, the list won't bring it back.")};
    c.button = tr("Turn on");
    c.host_action = [](PluginsHost& host) { host.set_list_opt_in(true); };
    return c;
}

Confirm list_off_confirm(size_t approved) {
    Confirm c;
    c.title = tr("Stop approving from the list?");
    c.lines = {trn("The {0} plugin it approved stays approved. You can revoke it in Plugins.|"
                   "The {0} plugins it approved stay approved. You can revoke them one by one in Plugins.",
                   static_cast<long long>(approved))};
    c.button = tr("Turn off");
    c.host_action = [](PluginsHost& host) { host.set_list_opt_in(false); };
    return c;
}

Confirm keep_confirm(const PluginSnap& plugin, size_t index, const std::string& hash) {
    Confirm c;
    c.title = trf("Keep using {0} {1}?", {plugin.name, plugin.version});
    c.lines = {tr("The team found a security problem in it. Anvil will stop reminding you at start; it stays marked in Plugins.")};
    c.button = tr("Keep it");
    c.style = ActStyle::Danger;
    c.host_action = [index, hash](PluginsHost& host) { host.keep_withdrawn(index, hash); };
    return c;
}

void PluginsTab::ask(Confirm confirm) {
    confirm_ = std::move(confirm);
    confirm_ack_ = false;
    open_confirm_ = true;
}

void PluginsTab::ask_edits(const Snapshot& model, const PluginsHost& host, std::string title, std::string button, std::vector<Edit> edits) {
    Confirm c;
    c.title = std::move(title);
    c.button = std::move(button);
    for (const Edit& e : edits) {
        const size_t i = index_of(model, e.plugin);
        if (i == SIZE_MAX) continue;
        const PluginSnap& p = model.plugins[i];
        if (e.kind == Edit::Kind::Setting) {
            if (const size_t s = setting_index(p, e.setting); s != SIZE_MAX) {
                c.lines.push_back(trf("{0}: {2} (now {1})", {p.settings[s].label, host.shown_value(i, s, p.settings[s].saved),
                                                         host.shown_value(i, s, e.value)}));
            }
            continue;
        }
        const ModuleSnap* mod = e.module.empty() ? nullptr : find_module(p, e.module);
        const std::string what = mod != nullptr ? mod->name : p.name;
        if (e.which == Which::On) {
            c.lines.push_back(trf("{0}: {2} (now {1})", {what, switch_word(!e.on), switch_word(e.on)}));
        } else {
            c.lines.push_back(trf(e.which == Which::Ironman ? i18n::N_("{0} in ironman: {2} (now {1})") : i18n::N_("{0} in multiplayer: {2} (now {1})"),
                                  {what, allow_word(!e.on), allow_word(e.on)}));
        }
    }
    c.edits = std::move(edits);
    c.on_refusal = OnRefusal::GoOn;  // a reset: one refusal leaves the rest to go on
    ask(std::move(c));
}

void PluginsTab::ask_turn_on(const Snapshot& model, const Chain& chain) {
    Confirm c;
    std::vector<Edit> edits = edits_of(model, chain);
    c.title = trn("Turn on {0} plugin|Turn on {0} plugins", static_cast<long long>(edits.size()));
    c.button = c.title;
    for (const Chain::Step& step : chain.steps) {
        c.lines.push_back(step.needed_by.empty() ? name_of(model, step.id)
                                                 : trf("{0}, needed by {1}", {name_of(model, step.id), name_of(model, step.needed_by)}));
    }
    for (const std::string& id : chain.missing) c.lines.push_back(trf("{0} is not installed: install it first.", {id}));
    c.edits = std::move(edits);
    c.on_refusal = OnRefusal::Stop;  // dependencies first: none is turned on past one that was refused
    ask(std::move(c));
}

namespace {

const char* withdrawn_title(WithdrawalKind kind) {
    switch (kind) {
        case WithdrawalKind::Security: return tr("Withdrawn from the team's list · security problem");
        case WithdrawalKind::Crash: return tr("Withdrawn from the team's list · crashes the game");
        case WithdrawalKind::Gameplay: return tr("Withdrawn from the team's list · breaks the game");
        case WithdrawalKind::Other: break;
    }
    return tr("Withdrawn from the team's list");
}

const char* kept_title(WithdrawalKind kind) {
    switch (kind) {
        case WithdrawalKind::Security: return tr("Withdrawn · security problem · you kept it");
        case WithdrawalKind::Crash: return tr("Withdrawn · crashes the game · you kept it");
        case WithdrawalKind::Gameplay: return tr("Withdrawn · breaks the game · you kept it");
        case WithdrawalKind::Other: break;
    }
    return tr("Withdrawn · you kept it");
}

}  // namespace

std::string shown_url(std::string_view url) {
    if (url.starts_with("https://")) url.remove_prefix(8);
    while (url.ends_with('/')) url.remove_suffix(1);
    return std::string(url);
}

std::vector<Run> runs_of(const std::string& sentence, const std::vector<Run>& links) {
    std::vector<Run> out;
    std::string text;
    for (size_t i = 0; i < sentence.size(); ++i) {
        if (sentence[i] == '{' && i + 2 < sentence.size() && sentence[i + 1] >= '0' && sentence[i + 1] <= '9' && sentence[i + 2] == '}') {
            const size_t n = static_cast<size_t>(sentence[i + 1] - '0');
            if (n < links.size()) {
                // A link without text (no commit) leaves nothing, and the text around it stays one run.
                if (!links[n].text.empty()) {
                    if (!text.empty()) out.push_back(Run{std::move(text), {}});
                    text.clear();
                    out.push_back(links[n]);
                }
                i += 2;
                continue;
            }
        }
        text += sentence[i];
    }
    if (!text.empty()) out.push_back(Run{std::move(text), {}});
    return out;
}

OriginCard origin_card(const OriginFacts& o, OriginPlace place) {
    OriginCard c;
    c.which = origin_case(o);
    const bool prompt = place == OriginPlace::Prompt, install = place == OriginPlace::Install;
    const bool overrule = place == OriginPlace::Overrule;
    const auto code_links = [&] {
        std::vector<Run> links{Run{repository_name(o.repository), o.repository}};
        if (!o.commit.empty()) {
            std::string at = o.repository;
            while (at.ends_with('/')) at.pop_back();
            links.push_back(Run{"@" + short_commit(o.commit), at + "/tree/" + o.commit});
        } else {
            links.push_back(Run{});
        }
        return links;
    };
    switch (c.which) {
        case OriginCase::Listed:
            c.icon = Icon::Listed;
            c.tone = Tone::Good;
            c.title = tr("On the Anvil team's list");
            c.line = runs_of(o.basis == ListBasis::Baseline ? tr("One of the team's own plugins. Code: {0} {1}")
                                                            : tr("The team read the code of this exact version. Code: {0} {1}"),
                             code_links());
            break;
        case OriginCase::Declared:
            c.icon = Icon::Link;
            c.title = tr("Not on the team's list");
            c.line = runs_of(tr("The author links to {0}, but nobody has checked it."), {Run{shown_url(o.repository), o.repository}});
            break;
        case OriginCase::NoSource:
            c.icon = Icon::NoSource;
            c.tone = Tone::Warn;
            c.title = tr("No source code");
            c.line = {Run{prompt    ? tr("Nobody can check what this plugin does. Only approve it if you trust where you got it.")
                          : install ? tr("Nobody can check what this plugin does. Only install it if you trust where you got it.")
                                    : tr("Nobody can check what this plugin does."),
                          {}}};
            break;
        case OriginCase::Withdrawn:
            c.icon = o.withdrawn->harmful ? Icon::Harmful : Icon::Withdrawn;
            c.tone = o.withdrawn->kind == WithdrawalKind::Security ? Tone::Bad : Tone::Warn;
            // Withdrawn for malice (ADR 0016 A1): harmful, as a block is.
            c.title = o.withdrawn->harmful ? tr("Known to be harmful") : withdrawn_title(o.withdrawn->kind);
            c.line = {Run{trf(prompt    ? N_("The Anvil team pulled this version on {0}. We don't recommend approving it.")
                              : install ? N_("The Anvil team pulled this version on {0}. We don't recommend installing it.")
                                        : N_("The Anvil team pulled this version on {0}."),
                              {o.withdrawn->date}),
                          {}}};
            c.reason = o.withdrawn->reason;
            if (o.withdrawn->harmful && prompt) c.checkbox = tr("I know it's harmful and want to approve it anyway");
            if (o.withdrawn->harmful && install) c.checkbox = tr("I know it's harmful and want to install it anyway");
            if (o.withdrawn->harmful && overrule) c.checkbox = tr("I know it's harmful and want to load it anyway");
            break;
        case OriginCase::WithdrawnKept:
            c.icon = Icon::Withdrawn;
            c.title = kept_title(o.withdrawn->kind);
            c.line = {Run{tr("No more reminders at start."), {}}};
            c.reason = o.withdrawn->reason;
            break;
        case OriginCase::Blocked:
            c.icon = Icon::Harmful;
            c.tone = Tone::Bad;
            c.title = tr("Known to be harmful");
            c.line = {Run{trf("Never on the Anvil team's list. Flagged on {0}.", {o.blocked->date}), {}}};
            c.reason = o.blocked->reason;
            if (prompt) c.checkbox = tr("I know it's harmful and want to approve it anyway");
            if (install) c.checkbox = tr("I know it's harmful and want to install it anyway");
            if (overrule) c.checkbox = tr("I know it's harmful and want to load it anyway");
            break;
        case OriginCase::UpdateNotListed:
            c.icon = Icon::Clock;
            c.tone = Tone::Info;
            c.title = tr("Not on the team's list yet");
            c.line = {Run{trf("{0} keeps running until the team lists {1}, or until you approve it yourself.",
                              {o.keeps_running, o.update_not_listed}),
                          {}}};
            break;
        case OriginCase::Standard:
            c.icon = Icon::Anvil;
            c.title = tr("Part of Anvil");
            c.line = {Run{tr("Comes with Anvil itself."), {}}};
            break;
    }
    return c;
}

std::string prompt_byline(const std::string& authors, const std::string& mod) {
    if (authors.empty()) return mod.empty() ? std::string(tr("from a zip")) : trf("from the mod {0}", {mod});
    return mod.empty() ? trf("by {0} · from a zip", {authors}) : trf("by {0} · from the mod {1}", {authors, mod});
}

std::string mod_detail(const std::string& mod, const std::string& workshop_id) {
    return workshop_id.empty() ? trf("{0} (local mod)", {mod}) : trf("{0} (Workshop {1})", {mod, workshop_id});
}

std::vector<FactChip> prompt_chips(const PluginPrompt& p) {
    std::vector<FactChip> chips;
    // Whose statement it is: the team's for a listed version or a plugin of
    // Anvil's, else the plugin's own claim, which nobody checked.
    const bool backed = team_backs_claims(p.origin);
    if (p.changes_game) {
        chips.push_back(FactChip{backed ? tr("Changes the game") : tr("Its own claim: changes the game"), true,
                                 tr("Kept out of ironman and multiplayer unless you allow it there.")});
    } else if (backed) {
        chips.push_back(FactChip{tr("Doesn't change the game"), false, {}});
    } else {
        chips.push_back(FactChip{tr("Its own claim: doesn't change the game"), false,
                                 tr("Nobody has checked this. Anvil doesn't keep it out of ironman and multiplayer.")});
    }
    if (p.modules > 0) chips.push_back(FactChip{trn("{0} module|{0} modules", static_cast<long long>(p.modules)), false, {}});
    if (p.hooks > 0) {
        chips.push_back(FactChip{trn("{0} game hook|{0} game hooks", static_cast<long long>(p.hooks)), false,
                                 tr("Places in the game's code it hooks (symbols.toml)")});
    }
    return chips;
}

Icon look_icon(LookItem::Why why) {
    switch (why) {
        case LookItem::Why::Harmful: return Icon::Harmful;
        case LookItem::Why::WithdrawnSecurity:
        case LookItem::Why::Withdrawn: return Icon::Withdrawn;
        case LookItem::Why::Waits: break;
    }
    return Icon::Clock;
}

std::string shown_flag(bool on) { return on ? tr("on") : tr("off"); }

std::string shown_option(const std::string& label, const std::string& name) { return label.empty() ? name : label; }

std::string shown_key(const std::string& name) { return name.empty() ? std::string(tr("no key")) : name; }

}  // namespace anvil::ui
