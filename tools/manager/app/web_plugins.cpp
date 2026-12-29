// Web presentation of the shared Plugins tab. Team-list policy, origin
// facts, edit chains and confirmations come from the same UI model as
// the overlay. The document only gets the label of each action.
#include "ui.hpp"

#include "ui/plugins_host.hpp"
#include "ui/plugins_view.hpp"

#include <algorithm>
#include <utility>

namespace anvil::ui {
namespace web = ::anvil::manager::ui;
using namespace ::anvil::manager::ui;
using namespace presentation;
using i18n::tr;
using i18n::trf;
using i18n::trn;

namespace {

const char* symbol(Icon icon) {
    switch (icon) {
        case Icon::Listed: return "shield";
        case Icon::Withdrawn: return "withdrawn";
        case Icon::Harmful: return "blocked";
        case Icon::Link: return "link";
        case Icon::Clock: return "pending";
        case Icon::NoSource: return "warn";
        case Icon::Anvil: return "anvil";
        case Icon::Pc: return "monitor";
        case Icon::Folder: return "folder";
        case Icon::Bell: return "bell";
        case Icon::Close: return "close";
    }
    return "";
}

const char* symbol(Glyph glyph) {
    switch (glyph) {
        case Glyph::On: return "good";
        case Glyph::Off: return "off";
        case Glyph::Attention: return "warn";
        case Glyph::CannotLoad: return "bad";
        case Glyph::Withdrawn: return "withdrawn";
        case Glyph::WithdrawnSecurity: return "security";
        case Glyph::Harmful: return "blocked";
        case Glyph::Kept: return "kept";
    }
    return "";
}

std::string links(const std::vector<Run>& runs) {
    std::string clicked;
    group("sentence");
    for (const auto& run : runs) {
        if (run.url.empty()) wrapped(run.text);
        else if (button(run.text, "link", {}, true, run.url)) clicked = run.url;
    }
    end();
    return clicked;
}

}  // namespace

std::string draw_origin_card(const char*, const OriginFacts& origin, OriginPlace place, bool* ack) {
    const auto card = origin_card(origin, place);
    group(std::string("origin ") + (card.tone ? tone(*card.tone) : "neutral"), card.title, {}, symbol(card.icon));
    auto clicked = links(card.line);
    if (!card.reason.empty()) web::document.add("quote", card.reason);
    if (!card.checkbox.empty() && ack) checkbox(card.checkbox, ack);
    end();
    return clicked;
}

std::string draw_prompt_top(const PluginPrompt& p, bool* ack) {
    if (!p.above.empty()) weak_wrapped(p.above);
    const std::string version = p.old_version.empty() ? p.version : p.old_version + " \xE2\x86\x92 " + p.version;
    web::document.add("identity", p.name, version, {}, "plugin");
    if (!p.byline.empty()) weak_wrapped(p.byline);
    if (!p.note.empty()) weak_wrapped(p.note);
    return draw_origin_card("origin", p.origin, p.place, ack);
}

void footer_line(const std::string& text) {
    group("hint", {}, {}, "monitor");
    weak_wrapped(text.empty() ? std::string(tr("Plugins run inside the game with full access to your PC.")) : text);
    end();
}

void draw_prompt_bottom(const PluginPrompt& p) {
    group("tags");
    for (const auto& item : prompt_chips(p)) tag(item.text, item.warn, item.tip);
    end();
    footer_line(p.footer);
    if (!p.details.empty()) {
        details(tr("Details"));
        group("facts");
        for (const auto& [key, value] : p.details) fact(key, value);
        end();
        end();
    }
}

DialogAnswer prompt_buttons(const PluginPrompt& p, bool ack, bool enabled) {
    const bool against = advises_against(p.origin) || p.place == OriginPlace::Overrule;
    const bool install = p.place == OriginPlace::Install;
    const char* action = p.place == OriginPlace::Overrule ? tr("Load anyway")
                         : against ? (install ? tr("Install anyway") : tr("Approve anyway"))
                                   : (install ? tr("Install") : tr("Approve"));
    return dialog_row(tr("Cancel"), action, against ? ActStyle::Danger : ActStyle::Primary,
                      enabled && (!known_harmful(p.origin) || ack));
}

void ModsHost::draw_facts(std::size_t i) {
    const PluginSnap& p = model().plugins[i];
    if (const auto mod = mod_entry(i)) {
        weak(prompt_byline(mod->authors, mod->mod));
        if (const auto line = mod_approval_line(*mod, p)) approval_line(line->date, line->next_start, line->by_list);
    } else {
        const LocalFacts local = local_facts(i);
        if (local.shown) weak(local.authors.empty() ? trf("id {0}", {p.id}) : trf("id {0}, by {1}", {p.id, local.authors}));
    }
}

void PluginsTab::draw_needs_look(const Snapshot& model) {
    const std::vector<LookItem> items = needs_look(model);
    if (items.empty()) return;
    begin_banner("needs-look", Tone::Warn);
    actions();
    strong(tr("Needs a look:"));
    for (const LookItem& item : items) {
        const PluginSnap& p = model.plugins[item.index];
        // The version that waits: its row and its detail say whether it is an update.
        const std::string label = p.name + " " + item.version;
        const std::string key = entry_key(model, item.index);
        if (option("chip", label, selected == key, look_words(item.why), symbol(look_icon(item.why)))) selected = key;
    }
    end();
    end_banner(Tone::Warn);
}

void PluginsTab::draw_pending(const Snapshot& model, PluginsHost& host) {
    const size_t pending = pending_count(model);
    if (pending == 0) return;
    begin_banner("pending", Tone::Info);
    wrapped(trn("{0} change waits for the next start.|{0} changes wait for the next start.", static_cast<long long>(pending)).c_str());
    // Approvals and locked settings wait too, but Undo does not take them back: no button for nothing.
    const std::vector<Edit> undo = undo_pending(model);
    if (!undo.empty()) {
        web::document.disable(host.read_only());
        if (text_button(tr("Undo them"))) host.apply(undo, OnRefusal::GoOn);
        web::document.enable();
    }
    end_banner(Tone::Info);
}

void PluginsTab::draw_list_lines(const Snapshot& model, PluginsHost& host, const ListNews& news) {
    if (news.failed) colored_wrapped(Tone::Warn, tr("Couldn't download the team's list, so it approved nothing."));
    // "The team's list approved Bellows 2.4.0 and Mei 1.3.0 just now.": each name selects its plugin.
    std::vector<Run> runs;
    for (const std::string& id : news.approved) {
        for (size_t i = 0; i < model.plugins.size(); ++i) {
            const PluginSnap& p = model.plugins[i];
            if (p.id != id || p.origin != Origin::FromMod) continue;
            if (!runs.empty()) runs.push_back({", ", ""});
            runs.push_back({p.name + " " + p.version, "#" + entry_key(model, i)});
            break;
        }
    }
    if (!runs.empty()) {
        const std::string sentence = tr(news.in_game ? i18n::N_("The team's list approved {0} just now. They load after a restart.")
                                                     : i18n::N_("The team's list approved {0} just now."));
        const size_t at = sentence.find("{0}");
        std::vector<Run> line;
        line.push_back({sentence.substr(0, at), ""});
        line.insert(line.end(), runs.begin(), runs.end());
        if (at != std::string::npos) line.push_back({sentence.substr(at + 3), ""});
        begin_banner("list-approved", Tone::Info);
        if (const std::string link = links(line); !link.empty()) selected = link.substr(1);
        end_banner(Tone::Info);
    }
    // The offer (design §15): the opt-in off, and listed versions wait.
    const std::optional<ListOptIn> opt_in = host.list_opt_in();
    if (!opt_in || opt_in->on) return;
    const std::vector<LookItem> listed = listed_waiting(model);
    if (listed.empty()) return;
    std::string names;
    for (const LookItem& item : listed) names += (names.empty() ? "" : ", ") + model.plugins[item.index].name + " " + item.version;
    begin_banner("list-offer", Tone::Info);
    wrapped(trn("{1} is on the Anvil team's list. Let Anvil approve listed versions for you, now and later?|"
                "{1} are on the Anvil team's list. Let Anvil approve listed versions for you, now and later?",
                static_cast<long long>(listed.size()), {names}));
    web::document.disable(host.read_only() || !opt_in->refusal.empty());
    if (button(tr("Turn it on..."))) ask(list_on_confirm());
    web::document.enable();
    end_banner(Tone::Info);
}

void approval_line(const std::string& date, bool next_start, bool by_list) {
    group("approval", {}, {}, by_list ? "shield" : "good");
    // An approval made in this game has no date in the record yet.
    if (by_list) {
        weak(date.empty() ? std::string(tr("Approved by the team's list")) : trf("Approved by the team's list · {0}", {date}));
    } else {
        weak(date.empty() ? std::string(tr("Approved by you")) : trf("Approved by you · {0}", {date}));
    }
    if (next_start) colored_wrapped(Tone::Info, tr("loads at the next start"));
    end();
}

OfferAnswer draw_approved_offer(const std::string& name, const std::string& version, const std::string& plugin_name, bool in_game) {
    OfferAnswer answer = OfferAnswer::None;
    banner("approved", Tone::Good,
           trf(in_game ? i18n::N_("{0} {1} approved. It loads at the next start.") : i18n::N_("{0} {1} approved. It loads when you play."),
               {name, version}));
    begin_banner("list-offer", Tone::Info);
    wrapped(trf("Next time, skip this? {0} is on the Anvil team's list. Anvil can approve listed versions like this one for you.",
                {plugin_name}));
    if (button(tr("Turn it on..."))) answer = OfferAnswer::TurnOn;

    if (text_button(tr("Not now"))) answer = OfferAnswer::NotNow;
    end_banner(Tone::Info);
    return answer;
}

void draw_schema_line(const std::string& newest) {
    colored_wrapped(Tone::Warn, trf("The team's list needs a newer Anvil. Withdrawals after {0} aren't checked. Update Anvil.", {newest}));
}

ModAction draw_mod_approval(const ModApproval& a) {
    ModAction action = ModAction::None;
    web::document.disable(a.disabled);
    if (a.shown) {
        begin_banner("mod-state", a.tone);
        wrapped(a.state);
        for (const std::string& detail : a.details) weak_wrapped(detail);
        if (a.can_approve && primary_button(tr("Approve..."))) action = ModAction::Approve;
        end_banner(a.tone);
    }
    if (a.can_revoke && text_button(tr("Revoke approval..."))) action = ModAction::Revoke;
    web::document.enable();
    return action;
}

void PluginsTab::draw_panes(const Snapshot& model, PluginsHost& host) {
    const std::optional<ListOptIn> opt_in = host.list_opt_in();
    const bool page = opt_in && selected == kModsPage;
    if (!page && (selected.empty() || index_of_entry(model, selected) == SIZE_MAX)) {
        // The list's first entry: sections go Own, FromMod, WithAnvil, each in the model's order.
        const auto first = std::min_element(model.plugins.begin(), model.plugins.end(),
                                            [](const PluginSnap& a, const PluginSnap& b) { return a.origin < b.origin; });
        selected = first == model.plugins.end() ? std::string()
                                                 : entry_key(model, static_cast<size_t>(first - model.plugins.begin()));
    }
    group("panes plugins");
    group("master");
    draw_list(model, host);
    end();
    group("detail");
    if (page) {
        draw_mods_page(model, host, *opt_in);
    } else if (const size_t i = index_of_entry(model, selected); i != SIZE_MAX) {
        draw_detail(model, i, host);
    }
    end();
    end();
}

void PluginsTab::draw_mods_page(const Snapshot& model, PluginsHost& host, const ListOptIn& o) {
    heading(tr("From mods"));
    const auto plugins = static_cast<long long>(section_counts(model, Origin::FromMod).plugins);
    weak(o.mods == 1 ? trn("{0} plugin in 1 mod|{0} plugins in 1 mod", plugins)
                     : trn("{0} plugin in {1} mods|{0} plugins in {1} mods", plugins, {std::to_string(o.mods)}));
    // What an approval covers, then the switch it speaks of ("the switch below").
    weak_wrapped(tr("You approve a plugin from a mod for its exact files. An update waits for you again, unless it's on the "
                    "team's list and the switch below is on."));
    line();
    const bool locked = host.read_only() || !o.refusal.empty();
    if (option("switch", tr("Approve from the team's list"), o.on, {}, "shield", !locked)) {
        if (!o.on) {
            ask(list_on_confirm());
        } else if (o.approved > 0) {
            ask(list_off_confirm(o.approved));
        } else {
            host.set_list_opt_in(false);  // nothing to keep: off at once (design §15)
        }
    }
    wrapped(tr("Versions the Anvil team has listed load without asking you. The list covers the plugin's own folder, not the rest of its mod."));
    if (o.copy_warning) {
        colored_wrapped(Tone::Warn, o.copy_line);
    } else {
        weak_wrapped(o.copy_line);
    }
    if (!o.refusal.empty()) weak_wrapped(o.refusal);
    details(tr("Details"));
    wrapped(tr("It covers each plugin's own folder, not the rest of the mod it comes in. In the game the Anvil panel "
               "approves; without it (OpenGL, safe mode, the panel turned off) only Anvil Manager approves, when it starts."));
    end();
}

void PluginsTab::draw_list(const Snapshot& model, PluginsHost& host) {
    field(tr("Find"), find, "search");
    group("filters");
    struct ChipInfo {
        Chip chip;
        const char* name;
    };
    const ChipInfo all_chips[] = {{ChipAttention, i18n::N_("Needs attention")},
                                  {ChipChangesGame, i18n::N_("Changes the game")},
                                  {ChipChanged, i18n::N_("Changed settings")},
                                  {ChipPending, i18n::N_("Waits for the next start")},
                                  {ChipOff, i18n::N_("Off")}};
    for (const ChipInfo& c : all_chips) {
        const size_t count = chip_count(model, c.chip);
        const bool on = (chips & c.chip) != 0;
        if (count == 0 && !on) continue;
        const std::string label = trf("{0} ({1})", {tr(c.name), std::to_string(count)});
        if (chip(label, on)) chips ^= c.chip;
    }
    end();
    const bool filtering = !find.empty() || chips != 0;
    size_t shown = 0;
    for (const PluginSnap& p : model.plugins) shown += passes(model, p, find, chips) ? 1 : 0;
    if (filtering) {
        weak(trf("{0} of {1} plugins", {std::to_string(shown), std::to_string(model.plugins.size())}));

        if (text_button(tr("Clear"))) {
            find.clear();
            chips = 0;
        }
    }
    if (filtering && shown == 0) {
        wrapped(chips != 0 ? trf("No plugin matches \"{0}\" with these filters.", {find}) : trf("No plugin matches \"{0}\".", {find}));
        weak_wrapped(tr("The search looks in plugin names and ids, module names, setting labels and descriptions."));
        if (button(tr("Clear the search and filters"))) {
            find.clear();
            chips = 0;
        }
        return;
    }
    struct Section {
        Origin origin;
        const char* name;
        const char* id;
    };
    const Section sections[] = {{Origin::Own, section_name(Origin::Own), "own"},
                                {Origin::FromMod, section_name(Origin::FromMod), "mods"},
                                {Origin::WithAnvil, section_name(Origin::WithAnvil), "anvil"}};
    for (const Section& section : sections) {
        std::vector<size_t> members;
        for (size_t i = 0; i < model.plugins.size(); ++i) {
            if (model.plugins[i].origin == section.origin && passes(model, model.plugins[i], find, chips)) members.push_back(i);
        }
        const SectionCounts counts = section_counts(model, section.origin);
        if (section.origin != Origin::Own && counts.plugins == 0 && !host.show_empty_section(section.origin)) continue;
        if (filtering && members.empty()) continue;
        const std::string count = filtering ? trf("{0} found", {std::to_string(members.size())}) : std::to_string(counts.plugins);
        const bool holds_selection = std::any_of(members.begin(), members.end(), [&](size_t i) { return entry_key(model, i) == selected; });
        auto& fold = web::document.add("details", tr(section.name), count, "plugin-section");
        fold.set("expanded", section.origin != Origin::WithAnvil || holds_selection || filtering);
        fold.set("id", section.id);
        fold.set("reveal", holds_selection || filtering);
        auto& marks = fold.set("marks", Json::array());
        for (const auto& [n, glyph] : {std::pair{counts.harmful, Glyph::Harmful}, std::pair{counts.withdrawn, Glyph::Withdrawn},
                                      std::pair{counts.attention, Glyph::Attention}, std::pair{counts.cannot_load, Glyph::CannotLoad}}) {
            if (n == 0) continue;
            auto& mark = marks.push(Json::object());
            mark.set("icon", symbol(glyph));
            mark.set("count", n);
        }
        if (section.origin == Origin::FromMod) {
            if (const auto opt = host.list_opt_in()) {
                if (option("entry", tr("Approve from the team's list"), selected == kModsPage, switch_word(opt->on),
                           "shield")) selected = kModsPage;
            }
        }
        host.draw_section_note(section.origin, counts);
        if (section.origin == Origin::Own && members.empty()) weak(tr("No plugins are installed."));
        for (const size_t i : members) {
            const PluginSnap& p = model.plugins[i];
            const PluginView v = ::anvil::ui::view(model, p);
            const Match match = anvil::ui::find(p, find);
            const bool third = match.where == Match::Where::Module || match.where == Match::Where::Setting;
            const std::string key = entry_key(model, i);
            auto& entry = web::document.add("entry", p.name, entry_line(v.line), {}, symbol(v.glyph));
            entry.set("key", key);
            entry.set("selected", key == selected);
            entry.set("pending", v.pending);
            entry.set("tip", p.name + " " + p.version + "\n" + p.id);
            if (p.approved_by_list && p.origin == Origin::FromMod) entry.set("listed", tr("Approved by the team's list"));
            if (third) entry.set("match", match.where == Match::Where::Module ? trf("found in module: {0}", {match.what})
                                                                           : trf("found in setting: {0}", {match.what}));
            if (web::document.action()) selected = key;
        }
        end();
    }
}

void PluginsTab::draw_detail(const Snapshot& model, size_t i, PluginsHost& host) {
    const PluginSnap& p = model.plugins[i];
    const PluginView v = ::anvil::ui::view(model, p);
    const bool locked = host.read_only();
    const bool known = host.known(i);
    // Another entry of this id: its settings are the first entry's to change, shown here greyed.
    const bool settings_shown_only = settings_read_only(model, i);
    std::vector<Edit> reset = reset_plugin(p);
    if (settings_shown_only) std::erase_if(reset, [](const Edit& e) { return e.kind == Edit::Kind::Setting; });
    const bool buttons = host.has_header_buttons(i);
    group("detail-title");
    web::document.add("identity", p.name, p.version, {}, symbol(v.glyph)).set("key", selected);
    const std::string refusal = host.switch_refusal(i);
    if (option("switch", p.saved.on ? tr("On") : tr("Off"), p.saved.on, {}, {}, !locked && known && refusal.empty())) {
        if (p.saved.on) {
            host.apply(set_switch(p, "", Which::On, false), OnRefusal::Stop);
        } else {
            const Chain chain = turn_on_chain(model, p.id);
            if (chain.steps.size() > 1 || !chain.missing.empty()) {
                ask_turn_on(model, chain);
            } else {
                host.apply(set_switch(p, "", Which::On, true), OnRefusal::Stop);
            }
        }
    }
    end();
    if (!reset.empty() || buttons) {
        actions();
        web::document.disable(locked);
        if (!reset.empty() && text_button(tr("Reset to defaults..."), "reset")) {
            ask_edits(model, host, trf("Reset {0} to defaults", {p.name}), tr("Reset"), reset);
        }
        if (buttons) host.draw_header_buttons(i);
        web::document.enable();
        end();
    }
    if (!refusal.empty()) weak_wrapped(refusal);
    // What the player needs to know about it, in the order it matters.
    host.draw_facts(i);
    // Where its code comes from and what the team's list says (ui-guidelines §2), then
    // where an approval stands, above its normal controls.
    if (const std::string link = draw_origin_card("origin", p.source, OriginPlace::Detail); !link.empty()) host.open_link(link);
    host.draw_approval(i);
    host.draw_revoked(i);
    draw_warning(model, i, host);
    if (v.load.why == LoadState::Why::CannotLoad) {
        banner("cannot-load", Tone::Bad,
               v.load.reason.empty() ? std::string(tr("It cannot load.")) : trf("It cannot load: {0}", {v.load.reason}));
    }
    if (v.load.why == LoadState::Why::NeedsPlugin || v.load.why == LoadState::Why::NotInstalled) {
        const PluginSnap* missing = find_plugin(model, v.load.missing);
        const std::string name = missing != nullptr ? missing->name : v.load.missing;
        const std::string through = names_of(model, v.load.through);
        const bool off = missing != nullptr && !missing->saved.on;
        const std::string text = missing == nullptr ? (through.empty() ? trf("Needs {0}, which is not installed, so it does not load.", {name})
                                                                        : trf("Needs {0} (through {1}), which is not installed, so it does not load.", {name, through}))
                                 : off ? (through.empty() ? trf("Needs {0}, which is off, so it does not load.", {name})
                                                          : trf("Needs {0} (through {1}), which is off, so it does not load.", {name, through}))
                                       : (through.empty() ? trf("Needs {0}, which does not load, so it does not load either.", {name})
                                                          : trf("Needs {0} (through {1}), which does not load, so it does not load either.", {name, through}));
        begin_banner("needs", Tone::Warn);
        wrapped(text);
        const Chain chain = turn_on_chain(model, p.id);
        if (!chain.steps.empty()) {
            std::vector<std::string> others;
            for (const Chain::Step& step : chain.steps) {
                if (step.id != p.id) others.push_back(step.id);
            }
            if (!others.empty()) {
                web::document.disable(locked);
                if (button(trf("Turn on {0}...", {names_of(model, others)}).c_str())) ask_turn_on(model, chain);
                web::document.enable();
            }
        }
        end_banner(Tone::Warn);
    }
    if (!v.needed_by.empty() && p.saved.on) {
        weak_wrapped(trf("Needed by {0}. Turning it off stops it too; it keeps its own switch.", {names_of(model, v.needed_by)}));
    }
    if (!p.description.empty()) wrapped(p.description);
    host.draw_notes(i);
    const bool plugin_off = !p.saved.on || !known;
    if (p.modules.empty() && p.changes_game && known) {
        heading(tr("Where it runs"));
        draw_where(model, i, "", p.saved, p.offers, true, locked || plugin_off, host);
    }
    if (p.changes_game) {
        weak_wrapped(tr("Plugins and modules that change the game are kept out of ironman and multiplayer games unless you allow "
                        "them; in multiplayer the players compare the overlay's code of the ones that act."));
    }
    if (plugin_off && !p.modules.empty()) {
        weak_wrapped(tr("The plugin is off, so none of its modules load. Each module keeps its switch and its settings."));
    }
    if (settings_shown_only && !p.settings.empty()) {
        const size_t first = index_of(model, p.id);
        weak_wrapped(trf("Its settings are changed in the first entry of {0}, under \"{1}\".",
                         {p.name, tr(section_name(model.plugins[first].origin))}));
    }
    // ADR 0015: the settings profile heads the plugin's options.
    if (const SettingSnap* selector = profile_selector(p)) {
        heading(tr("Settings profile"));
        draw_setting(model, i, static_cast<size_t>(selector - p.settings.data()), locked || settings_shown_only, host);
        weak_wrapped(profile_line(p));
    }
    if (!p.modules.empty()) {
        heading(trf("Modules ({0})", {std::to_string(p.modules.size())}).c_str());
        for (const ModuleGroup& group : module_groups(p)) {
            if (!group.name.empty()) {
                details(group.name + "  " + trf("{0} of {1} on", {std::to_string(group.on), std::to_string(group.modules.size())}),
                        p.modules.size() <= kFoldGroupsAbove || !find.empty());
            }
            for (const auto m : group.modules) draw_module(model, i, m, locked || plugin_off, settings_shown_only, host);
            if (!group.name.empty()) end();
        }
    }
    const SettingsLayout own = settings_layout(p, "");
    if (!own.shown.empty() || !own.advanced.empty()) {
        heading(tr("Settings"));
        draw_settings_of(model, i, "", locked || settings_shown_only, host);
    }
}

void PluginsTab::draw_where(const Snapshot& model, size_t i, std::string_view module, const Switches& saved, const Offers& offers,
                            bool without_off, bool disabled, PluginsHost& host) {
    const PluginSnap& p = model.plugins[i];
    const Where choices[] = {Where::Off, Where::Normal, Where::PlusIronman, Where::PlusMultiplayer, Where::Everywhere};
    const char* labels[] = {tr("Off"), tr("Normal games"), tr("+ Ironman"), tr("+ Multiplayer"), tr("Everywhere")};
    bool enabled[5];
    const char* tips[5] = {};
    const std::string no_ironman = tr("Its author keeps it out of ironman.");
    const std::string no_multiplayer = tr("Its author keeps it out of multiplayer.");
    for (int k = 0; k < 5; ++k) {
        enabled[k] = where_offered(offers, choices[k]);
        if (!enabled[k]) tips[k] = !offers.ironman && (k == 2 || k == 4) ? no_ironman.c_str() : no_multiplayer.c_str();
    }
    const int skip = without_off ? 1 : 0;
    // Without Off (a plugin without modules: its toggle turns it off), the choice stays shown, greyed, while it is off.
    Switches shown = saved;
    if (without_off) shown.on = true;
    group("segments where");
    for (int k = skip; k < 5; ++k) {
        const bool selected_here = where(shown) == choices[k];
        if (option("segment", labels[k], selected_here, tips[k] ? tips[k] : "", {}, !disabled && enabled[k]) && !selected_here) {
            host.apply(set_where(p, module, choices[k]), OnRefusal::Stop);
        }
    }
    end();
    weak_wrapped(where_sentence(saved.on || without_off ? shown : saved, offers));
}

void PluginsTab::draw_module(const Snapshot& model, size_t i, size_t m, bool disabled, bool settings_shown_only, PluginsHost& host) {
    const PluginSnap& p = model.plugins[i];
    const ModuleSnap& mod = p.modules[m];
    const bool on = mod.saved.on;
    const std::string key = p.id + "." + mod.id;
    const SettingsLayout layout = settings_layout(p, mod.id);
    const size_t n = layout.shown.size() + layout.advanced.size();
    const std::size_t changed = changed_module_settings(p, mod.id);
    std::vector<std::string> facts;
    if (mod.changes_game && !on) facts.push_back(tr("changes the game"));
    if (const KeptOptIns kept = kept_opt_ins(mod); kept.any()) {
        facts.push_back(tr(kept.ironman && kept.multiplayer ? i18n::N_("allowed in ironman and multiplayer")
                          : kept.ironman ? i18n::N_("allowed in ironman") : i18n::N_("allowed in multiplayer")));
    }
    if (auto source = module_source_fact(p, mod); !source.empty()) facts.push_back(std::move(source));
    if (n > 0) facts.push_back(trn("{0} setting|{0} settings", static_cast<long long>(n)));
    if (changed > 0) facts.push_back(trf("{0} changed", {std::to_string(changed)}));
    std::string summary;
    for (const auto& item : facts) summary += (summary.empty() ? "" : " · ") + item;
    const Match found = ::anvil::ui::find(p, find);
    const bool matched = !find.empty() && std::find(found.modules.begin(), found.modules.end(), mod.id) != found.modules.end();
    auto& fold = web::document.add("module", mod.name, summary);
    fold.set("id", key);
    fold.set("expanded", changed > 0 || matched);
    fold.set("reveal", matched);
    fold.set("selected", on);
    fold.set("state", on ? tr("On") : tr("Off"));
    if (web::document.action(!disabled)) host.apply(set_switch(p, mod.id, Which::On, !on), OnRefusal::Stop);
    if (!mod.description.empty()) weak_wrapped(mod.description);
    if (mod.changes_game && on) draw_where(model, i, mod.id, mod.saved, mod.offers, true, disabled, host);
    if (n > 0) {
        if (on) {
            draw_settings_of(model, i, mod.id, disabled || settings_shown_only, host);
        } else {
            details(trf("Settings ({0}), kept while it is off", {std::to_string(n)}));
            draw_settings_of(model, i, mod.id, true, host);
            end();
        }
        // Locked settings stay out of the reset (reset_module_settings).
        if (const std::vector<Edit> resets = reset_module_settings(p, mod.id); resets.size() > 1) {
            web::document.disable(disabled || settings_shown_only);
            if (text_button(trf("Reset settings ({0})...", {std::to_string(resets.size())}).c_str())) {
                ask_edits(model, host, trf("Reset the settings of {0}", {mod.name}), tr("Reset"), resets);
            }
            web::document.enable();
        }
    }
    end();
}

void PluginsTab::draw_settings_of(const Snapshot& model, size_t i, std::string_view module, bool disabled, PluginsHost& host) {
    const PluginSnap& p = model.plugins[i];
    const SettingsLayout layout = settings_layout(p, module);
    const auto draw_list = [&](const std::vector<size_t>& indices) {
        std::string group;
        for (const size_t s : indices) {
            const std::string& g = p.settings[s].group;
            if (g != group) {
                group = g;
                // A subheading, quieter than the section's separator above it.
                if (!group.empty()) weak(group);
            }
            draw_setting(model, i, s, disabled, host);
        }
    };
    draw_list(layout.shown);
    if (!layout.advanced.empty()) {
        details(trf("Advanced ({0})", {std::to_string(layout.advanced.size())}), !find.empty());
        draw_list(layout.advanced);
        end();
    }
}

void PluginsTab::draw_setting(const Snapshot& model, size_t i, size_t s, bool disabled, PluginsHost& host) {
    const PluginSnap& p = model.plugins[i];
    const SettingSnap& snap = p.settings[s];
    const bool locked = host.in_game() && snap.locked;
    std::string note, now, changed;
    if (host.in_game()) {
        // Settings apply at once in the game unless they say otherwise (ui-guidelines §3).
        if (locked || snap.restart) note = locked ? tr("locked in a multiplayer game") : tr("next start");
        const bool pending = setting_pending(snap);
        if (pending || !snap.overridden.empty()) now = trf("now: {0}", {host.shown_value(i, s, pending ? snap.in_effect : snap.overridden)});
    }
    // ADR 0023: the player's own value has a Reset, back to what is underneath. A
    // profile's value is not the player's change, so it has none.
    const std::string source =
        setting_source_note(p, snap, host.shown_value(i, s, snap.default_value), host.shown_value(i, s, snap.underneath));
    if (setting_changed(snap)) changed = source;
    else if (!source.empty()) note += (note.empty() ? "" : " · ") + source;
    const auto match = ::anvil::ui::find(p, find);
    const bool found = !find.empty() && std::find(match.settings.begin(), match.settings.end(), snap.name) != match.settings.end();
    group(found ? "setting match" : "setting");
    host.draw_setting_control(i, s, disabled || locked);
    const std::string help = trf("Default: {0}", {host.shown_value(i, s, snap.default_value)}) + " · " + snap.name;
    web::document.add("help", snap.description, help);
    if (!note.empty()) weak(note);
    if (!now.empty()) colored_wrapped(Tone::Info, now);
    if (!changed.empty()) {
        actions();
        colored_wrapped(Tone::Info, changed);
        web::document.disable(disabled || locked);
        if (text_button(tr("Reset"))) host.apply(reset_setting(p, snap.name), OnRefusal::GoOn);
        web::document.enable();
        end();
    }
    end();
}

void PluginsTab::draw_warning(const Snapshot& model, size_t i, PluginsHost& host) {
    const PluginSnap& p = model.plugins[i];
    const OriginFacts* warned = warned_origin(p);
    if (warned == nullptr) return;
    const bool from_mod = p.origin == Origin::FromMod;
    // Revoke (a plugin from a mod) or Disable (a local one), then Keep using it for a
    // withdrawn version that is not kept: never for a blocked hash (#644 point 11).
    // A plugin from a mod keeps only an approved copy; a first approval that waits has the prompt's "anyway".
    const bool keep = warned->withdrawn && !warned->withdrawn->kept && !known_harmful(*warned) && !warned->hash.empty() &&
                      (!from_mod || p.approved);
    // A hold keeps it out (ADR 0016 A2), or the player chose to load it anyway (A4).
    const bool held = p.next.why == LoadState::Why::Held;
    const bool overruled = p.hold && !p.hold->holds();
    const bool can_revoke = from_mod && host.can_revoke(i);
    web::document.disable(host.read_only());
    actions();
    if (can_revoke) {
        if (danger_button(tr("Revoke..."))) host.ask_revoke(i);
    }
    if (!from_mod && p.saved.on) {
        const std::string refusal = host.switch_refusal(i);
        web::document.disable(!refusal.empty() || !host.known(i));
        if (button(host.disable_label().c_str())) host.apply(set_switch(p, "", Which::On, false), OnRefusal::Stop);
        web::document.enable();
    }
    if (!from_mod) {
        host.draw_local_actions(i);
    }
    if (keep) {
        if (warned->withdrawn->kind == WithdrawalKind::Security) {
            if (danger_button(tr("Keep using it..."))) {
                ask(keep_confirm(p, i, warned->hash));
            }
        } else if (danger_button(tr("Keep using it"))) {
            host.keep_withdrawn(i, warned->hash);
        }
    }
    if (p.hold && host.overrules_holds()) {
        host.draw_hold_action(i);
    }
    end();
    web::document.enable();
    if (held) {
        weak_wrapped(tr("Anvil doesn't load it."));
        // The overlay runs next to the plugins, so the overrule is the Manager's alone (A4).
        if (!host.overrules_holds()) weak_wrapped(tr("To load it anyway, use Anvil Manager."));
    } else if (overruled) {
        weak_wrapped(trf("You chose to load it anyway on {0}.", {p.hold->overruled.substr(0, 10)}));
    } else if (can_revoke) {
        weak_wrapped(tr("Anvil never revokes a plugin by itself."));
    }
}

void PluginsTab::draw_confirm(PluginsHost& host) {
    if (open_confirm_) {
        web::document.open("confirm");
        open_confirm_ = false;
    }
    if (!confirm_) return;
    const bool opened = confirm_->prompt ? begin_dialog_captioned("confirm", confirm_->title) : begin_dialog("confirm", confirm_->title);
    if (!opened) return;
    const bool can_act = !host.read_only() && (!confirm_->edits.empty() || confirm_->action || confirm_->host_action);
    DialogAnswer answer = DialogAnswer::None;
    if (confirm_->prompt) {
        const PluginPrompt& prompt = *confirm_->prompt;
        if (const std::string link = draw_prompt_top(prompt, &confirm_ack_); !link.empty()) host.open_link(link);
        for (const std::string& line : confirm_->lines) banner("prompt-note", Tone::Bad, line);
        draw_prompt_bottom(prompt);
        answer = prompt_buttons(prompt, confirm_ack_, can_act);
    } else {
        for (const auto& [icon, text] : confirm_->rows) web::document.add("status", text, {}, "info", symbol(icon));
        if (confirm_->lines.size() == 1) {
            wrapped(confirm_->lines.front());
        } else {
            for (const std::string& l : confirm_->lines) bullet(l);
        }
        for (const std::string& note : confirm_->notes) weak_wrapped(note);
        if (!confirm_->notes_help.empty()) weak(confirm_->notes_help);
        answer = dialog_row(tr("Cancel"), confirm_->button.c_str(), confirm_->style, can_act);
    }
    if (answer == DialogAnswer::Act) {
        // The action may ask again: take this question first.
        Confirm c = std::move(*confirm_);
        confirm_.reset();
        web::document.dismiss();
        if (c.host_action) {
            c.host_action(host);
        } else if (c.action) {
            c.action();
        } else {
            host.apply(c.edits, c.on_refusal);
        }
    } else if (answer == DialogAnswer::Cancel) {
        confirm_.reset();
        web::document.dismiss();
    }
    web::document.leave_dialog();
}

}  // namespace anvil::ui
