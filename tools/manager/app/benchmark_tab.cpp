#include "benchmark_tab.hpp"

#include "core/crash_history.hpp"
#include "core/log.hpp"
#include "core/playset.hpp"
#include "i18n/translate.hpp"
#include "ui.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>

namespace anvil::manager {
namespace {

namespace fs = std::filesystem;
using namespace ui;
using i18n::N_;
using i18n::tr;
using i18n::trf;

// About one start: the time to ready, the quit and the pause.
constexpr int kSecondsPerStart = 55;

std::string seconds(double ms) {
    char text[32];
    std::snprintf(text, sizeof(text), "%.1f s", ms / 1000.0);
    return text;
}

// "−7.4 s (−19.0 %)", with a minus sign, not a hyphen.
std::string signed_difference(double ms, double percent) {
    char text[64];
    std::snprintf(text, sizeof(text), "%s%.1f s (%s%.1f %%)", ms < 0 ? "\xE2\x88\x92" : "+", std::abs(ms) / 1000.0,
                  percent < 0 ? "\xE2\x88\x92" : "+", std::abs(percent));
    return text;
}

std::string text_of(const Json& v) {
    if (v.is_null()) return tr("not set");
    if (v.is_string()) return v.as_string();
    if (v.is_bool()) return v.as_bool() ? tr("yes") : tr("no");
    return write_json(v);
}

// `one` and `many` hold {0} for the number.
std::string plural(int64_t n, const char* forms) { return i18n::trn(forms, n); }

const char* phase_words(RunPhase phase) {
    switch (phase) {
    case RunPhase::Starting: return tr("Starting eu4.exe");
    case RunPhase::Loading: return tr("Loading");
    case RunPhase::Waiting: return tr("Ready, waiting for plugins to finish");
    case RunPhase::Quitting: return tr("Quitting");
    case RunPhase::Pause: return tr("Pause before the next start");
    case RunPhase::Done: return tr("Done");
    }
    return "";
}

std::string not_measured_words(const std::string& item, const std::string& without, const std::string& with) {
    if (item == "time_to_ready") return tr("times run to anvil-game.ready, not to Running application");
    if (item == "no_cold_without") return trf("no cold start {0}", {without});
    if (item == "no_cold_with") return trf("no cold start {0}", {with});
    if (item == "below_target") return tr("fewer valid warm starts than the target");
    if (item == "stopped") return tr("the series was stopped");
    return item;
}

// The dot strip (§8): a row per arm on a shared axis, a dot per warm start,
// a mark at the median and a line from min to max.
void dot_strip(const Json& warm, const std::string& without, const std::string& with) {
    double lo = 1e18, hi = 0;
    for (const char* arm : {"without", "with"}) {
        for (const Json& t : warm[arm]["times_ms"].items()) {
            lo = std::min(lo, t.as_number());
            hi = std::max(hi, t.as_number());
        }
    }
    if (hi <= 0) return;
    const double pad = std::max(500.0, (hi - lo) * 0.08);
    lo -= pad;
    hi += pad;
    auto& graph = ui::document.add("chart", without, with);
    graph.set("lo", lo);
    graph.set("hi", hi);
    graph.set("first", seconds(lo + pad));
    graph.set("last", seconds(hi - pad));
    auto& series = graph.set("series", Json::array());
    for (const char* arm : {"without", "with"}) {
        auto& row = series.push(Json::object());
        for (const char* field : {"min_ms", "max_ms", "median_ms", "times_ms"}) row.set(field, warm[arm][field]);
    }
}

// The start at a 1-based position of the report, or a null value: a kept
// report is read from a file, and its positions are not checked on reading.
const Json& start_at(const Json& report, int64_t position) {
    static const Json none;
    const std::vector<Json>& starts = report["starts"].items();
    if (position < 1 || static_cast<uint64_t>(position) > starts.size()) return none;
    return starts[static_cast<size_t>(position - 1)];
}

}  // namespace

BenchmarkTab::BenchmarkTab(HWND window, ManagerSettings& settings) : window_(window), settings_(settings) {}

void BenchmarkTab::reset() {
    if (busy()) return;
    screen_ = Screen::Setup;
    checks_.clear();
    checked_report_ = nullptr;
    kept_.reset();
    report_.reset();
    series_.reset();
}

std::string BenchmarkTab::arm_words(const std::string& arm) const {
    const std::string id = report_ ? (*report_)["series"]["compared"]["id"].as_string() : progress_.series.plugin();
    return trf(arm == "with" ? N_("with {0}") : N_("without {0}"), {id});
}

void BenchmarkTab::draw(const BenchmarkContext& context) {
    if (game_ != context.game) {
        game_ = context.game;
        reset();
    }
    poll(context);
    switch (screen_) {
    case Screen::Setup: draw_setup(context); break;
    case Screen::Running: draw_running(); break;
    case Screen::Result: draw_result(); break;
    case Screen::Preview: draw_preview(); break;
    }
}

void BenchmarkTab::check(const BenchmarkContext& context) {
    checked_report_ = context.report;
    checked_generation_ = context.generation;
    checked_plugin_ = plugin_;
    checks_ = setup_checks(read_setup_facts(context.game, *context.report, context.installed_anvil, plugin_));
}

void BenchmarkTab::draw_setup(const BenchmarkContext& context) {
    group("benchmark-intro", {}, {}, "Benchmark");
    wrapped(tr("The start-up benchmark measures how long EU4 takes to start on this computer without a plugin and "
               "with it. EU4 starts again and again, without the plugin and with it, and each start quits by itself. "
               "Nothing in your saves, mods or anvil.toml changes."));
    end();

    if (context.report == nullptr || !context.report->cannot_check.empty()) {
        ui::document.add("empty", tr("Install Anvil on the Overview page first: the benchmark runs with Anvil and its plugins."),
                         {}, "info", "Benchmark");
        draw_kept(context);
        return;
    }
    const std::vector<ComparablePlugin> plugins = comparable_plugins(*context.report);
    if (plugins.empty()) {
        ui::document.add("empty", tr("No plugin to compare: turn one on, or approve one, on the Plugins page."),
                         {}, "info", "Benchmark");
        draw_kept(context);
        return;
    }
    if (std::none_of(plugins.begin(), plugins.end(), [&](const ComparablePlugin& p) { return p.id == plugin_; })) {
        const auto bellows = std::find_if(plugins.begin(), plugins.end(), [](const ComparablePlugin& p) { return p.id == "bellows"; });
        plugin_ = bellows != plugins.end() ? bellows->id : plugins.front().id;
    }
    // The report's address stays the same from one snapshot to the next: the
    // generation tells a folder read again (EU4 started, Steam closed).
    if (checked_report_ != context.report || checked_generation_ != context.generation || checked_plugin_ != plugin_) {
        check(context);
    }

    begin_surface("setup");
    // The series' two choices as facts: the plugin compared and the warm starts it needs with and without it.
    group("benchmark-fields");
    std::vector<std::string> labels;
    int index = 0;
    for (const auto& p : plugins) {
        if (plugin_ == p.id) index = static_cast<int>(labels.size());
        const std::string name = p.id + " " + p.version;
        labels.push_back(p.source == "workshop" ? trf("{0} (Workshop)", {name}) : name);
    }
    if (ui::select(tr("Compare"), labels, index)) plugin_ = plugins[static_cast<size_t>(index)].id;
    group("target", tr("Valid warm starts"));
    group("segments");
    for (const int count : kTargets) {
        if (option("segment", std::to_string(count), count == target_)) target_ = count;
    }
    end();
    weak(trf("each without and with the plugin; about {0} starts in all, about {1} minutes",
             {std::to_string(2 * target_), std::to_string((2 * target_ * kSecondsPerStart + 59) / 60)}));
    end();
    end();
    line();
    // The checks as states: each problem with its glyph and what fixes it, then
    // the checks that pass in one line, which unfolds (ui-guidelines §2: the usual is quiet).

    heading(tr("Before the series"), "check");
    size_t passing = 0;
    for (const SetupCheck& c : checks_) {
        if (c.ok) {
            ++passing;
            continue;
        }
        state_row(c.blocks ? Tone::Bad : Tone::Warn, c.text);
        weak(c.fix);
    }
    if (passing > 0) {
        const std::string passed = passing == checks_.size()
                                       ? i18n::trn("Ready: {0} check passes.|Ready: all {0} checks pass.", static_cast<long long>(passing))
                                       : i18n::trn("{0} other check passes.|{0} other checks pass.", static_cast<long long>(passing));
        state_row(Tone::Good, passed);
        details(tr("Show them"));
        for (const SetupCheck& c : checks_) {
            if (c.ok) state_row(Tone::Good, c.text);
        }
        end();
    }

    wrapped(tr("Please leave the computer alone while the series runs. Keyboard and mouse use is recorded next to "
               "each start and shown with the result."));
    actions();
    ui::document.disable(!checks_pass(checks_) || checks_.empty());
    if (primary_button(tr("Start the series"), "play")) start(context);
    ui::document.enable();

    if (text_button(tr("Check again"), "refresh")) check(context);
    end();
    end_card();
    draw_kept(context);
}

void BenchmarkTab::draw_kept(const BenchmarkContext& context) {
    if (!kept_) kept_ = kept_reports(benchmarks_dir(context.game));

    begin_surface("kept", trf("Kept reports ({0})", {std::to_string(kept_->size())}), "history");
    if (text_button(tr("Open the folder"), "folder")) open_folder(benchmarks_dir(context.game));
    if (kept_->empty()) {
        weak_wrapped(tr("No reports yet. Each series keeps its report here; the last 10 are kept."));
        end();
        return;
    }
    group("table");
    cells({tr("Finished"), tr("Compared"), tr("Series"), tr("Sent"), ""}, true);
    for (const KeptReport& k : *kept_) {
        cells({k.name, k.readable ? k.compared + " " + k.version : tr("(not readable)"),
               !k.readable ? "" : k.state == "complete" ? tr("complete") : tr("stopped"), k.sent ? tr("sent") : ""});
        if (button(tr("Open"), "text cell", "external", k.readable,
                   k.readable && k.state != "complete" && !k.stop_reason.empty() ? stop_reason_text(k.stop_reason) : "")) {
            std::string error;
            const auto text = read_text_file(k.file, 1 << 20);
            if (auto doc = text ? parse_json(*text, error) : std::nullopt) {
                from_series_ = false;
                labels_.clear();
                show_report(std::move(*doc), k.file);
                report_text_ = *text;  // exactly the bytes kept
            }
        }
    }
    end();
    end();
}

void BenchmarkTab::start(const BenchmarkContext& context) {
    const std::vector<ComparablePlugin> plugins = comparable_plugins(*context.report);
    const auto compared = std::find_if(plugins.begin(), plugins.end(), [&](const ComparablePlugin& p) { return p.id == plugin_; });
    if (compared == plugins.end()) return;
    // The checks again, as they are now: EU4 may have started since they were shown.
    check(context);
    if (checks_.empty() || !checks_pass(checks_)) return;
    // Without random bytes from Windows there is no series id to send the
    // report under: no series, and "The series ended before a start ran."
    const std::string series_id = new_series_id();
    if (series_id.empty()) {
        report_.reset();
        series_.reset();
        series_note_.clear();
        screen_ = Screen::Result;
        return;
    }
    // The first arm alternates between series; only this computer remembers it.
    const Arm first = settings_.benchmark_first_arm == "without" ? Arm::With : Arm::Without;
    settings_.benchmark_first_arm = arm_name(first);
    std::string error;
    save_manager_settings(settings_, error);

    user_dir_ = context.report->user_dir.empty() ? eu4_user_dir(context.game) : fs::path(widen(context.report->user_dir));
    input_ = ReportInput{};
    input_.series_id = series_id;
    input_.compared_version = compared->version;
    input_.game_build = context.exe_build;
    input_.game_sha256 = context.exe_sha256;
    input_.anvil_version = context.installed_anvil;
    input_.plugins = plugin_sources(*context.report);

    RunnerConfig config;
    config.game_dir = context.game;
    config.exe = context.game / "eu4.exe";
    config.plugin = compared->id;
    config.target = target_;
    config.first = first;
    config.steam = !context.gog;
    config.environment = [user = user_dir_, plugin = *compared, steam = !context.gog] {
        return read_environment(user, plugin, steam);
    };
    report_.reset();
    series_.reset();
    series_note_.clear();
    progress_ = RunProgress{};
    progress_.series = Series(compared->id, target_, first);
    runner_ = std::make_unique<SeriesRunner>(std::move(config));
    screen_ = Screen::Running;
}

void BenchmarkTab::poll(const BenchmarkContext& context) {
    using namespace std::chrono;
    if (sending_.valid() && sending_.wait_for(0s) == std::future_status::ready) {
        const SendOutcome outcome = sending_.get();
        send_outcome_ = send_outcome_text(outcome);
        send_failed_ = !send_accepted(outcome);
        if (send_accepted(outcome)) {
            sent_ = true;
            std::string error;
            if (!report_file_.empty() && !mark_sent(report_file_, error)) keep_error_ = error;
            kept_.reset();
        }
    }
    if (runner_) {
        progress_ = runner_->progress();
        if (progress_.phase != RunPhase::Done) return;
        runner_.reset();
        series_ = progress_.series;
        if (!progress_.start_error.empty()) series_note_ = progress_.start_error + ".";
        else if (!progress_.environment_change.empty()) series_note_ = trf("What changed: {0}.", {progress_.environment_change});
        if (series_->rows().empty()) {
            screen_ = Screen::Result;  // nothing ran: no report
            return;
        }
        // Reading the mods' folders and Security Center waits until no game start is measured.
        prepared_ = std::async(std::launch::async, [game = context.game, user = user_dir_] {
            return Prepared{read_system(game, user), read_mods(user)};
        });
    }
    if (prepared_.valid() && prepared_.wait_for(0s) == std::future_status::ready) {
        const Prepared prepared = prepared_.get();
        input_.series = &*series_;
        input_.system = prepared.system;
        input_.mods = prepared.mods;
        input_.include_workshop_ids = true;
        labels_.clear();
        for (const StartRow& row : series_->rows()) {
            for (const RecordPlugin& p : row.plugins) {
                for (const RecordField& f : p.schema) {
                    if (!f.label.empty()) labels_[p.id][f.name] = f.label;
                }
            }
        }
        Json report = benchmark_report(input_);
        fs::path file;
        keep_error_.clear();
        if (!keep_report(benchmarks_dir(context.game), report_stamp(), report_text(report), file, keep_error_)) file.clear();
        kept_.reset();
        from_series_ = true;
        show_report(std::move(report), file);
        workshop_ids_ = input_.mods.workshop_ids;
    }
}

void BenchmarkTab::show_report(Json report, fs::path file) {
    report_text_ = report_text(report);
    const Json& ids = report["mods"]["workshop_ids"];
    include_ids_ = !ids.is_null();
    workshop_ids_.reset();
    if (ids.is_array()) {
        std::vector<std::string> list;
        for (const Json& id : ids.items()) list.push_back(id.as_string());
        workshop_ids_ = std::move(list);
    }
    report_ = std::move(report);
    report_file_ = std::move(file);
    fields_start_.clear();
    copy_outcome_.clear();
    send_outcome_.clear();
    send_failed_ = false;
    std::error_code ec;
    sent_ = !report_file_.empty() && fs::exists(sent_marker(report_file_), ec);
    screen_ = Screen::Result;
}

bool BenchmarkTab::show_send_outcome(const fs::path& game, const SendOutcome& outcome) {
    game_ = game;  // so that the first draw does not go back to the setup screen
    for (const KeptReport& k : kept_reports(benchmarks_dir(game))) {
        if (!k.readable) continue;
        std::string error;
        const auto text = read_text_file(k.file, 1 << 20);
        auto doc = text ? parse_json(*text, error) : std::nullopt;
        if (!doc) continue;
        from_series_ = false;
        labels_.clear();
        show_report(std::move(*doc), k.file);
        report_text_ = *text;
        send_outcome_ = send_outcome_text(outcome);
        send_failed_ = !send_accepted(outcome);
        sent_ = sent_ || send_accepted(outcome);
        screen_ = Screen::Preview;
        scroll_to_send_ = true;
        return true;
    }
    return false;
}

void BenchmarkTab::switch_workshop_ids(bool include) {
    include_ids_ = include;
    set_workshop_ids(*report_, include ? workshop_ids_ : std::nullopt);
    report_text_ = report_text(*report_);
    if (!report_file_.empty()) {
        std::string error;
        if (!rewrite_report(report_file_, report_text_, error)) keep_error_ = error;
        kept_.reset();
    }
    copy_outcome_.clear();
}

std::optional<double> BenchmarkTab::series_progress() const {
    if (runner_ == nullptr) return std::nullopt;
    // From the runner, not from progress_: the page refreshes progress_ only while it is shown,
    // and the title and the taskbar button matter most while it is not.
    const RunProgress now = runner_->progress();
    const int expected = std::max(1, now.series.expected_starts());
    return std::min(1.0, static_cast<double>(now.series.rows().size()) / static_cast<double>(expected));
}

void BenchmarkTab::draw_running() {
    const RunProgress& p = progress_;
    const Series& s = p.series;
    const std::string arm = arm_name(p.arm);

    if (p.phase == RunPhase::Done || prepared_.valid()) {
        wrapped(tr("The series has ended. Making its report..."));
        return;
    }
    const int expected = std::max(1, s.expected_starts());
    wrapped(trf("Start {0} of about {1}, {2}",
                               {std::to_string(std::max(1, p.start)), std::to_string(expected), arm_words(arm)})
                               .c_str());
    ui::progress(static_cast<double>(s.rows().size()) / expected);
    std::string phase = phase_words(p.phase);
    if (p.phase == RunPhase::Loading) phase += " (" + std::to_string(static_cast<int>(p.seconds)) + " s)";
    if (p.phase == RunPhase::Waiting && !p.waiting_for.empty()) phase += ": " + join(p.waiting_for);
    weak(phase);

    wrapped(tr("Valid warm starts, without and with the plugin"));
    for (const Arm a : {Arm::Without, Arm::With}) {
        const std::string label = std::to_string(s.warm(a)) + " / " + std::to_string(s.target());
        ui::progress(static_cast<double>(s.warm(a)) / s.target(), arm_words(arm_name(a)) + "   " + label);
    }
    wrapped(trf("Extra starts used: {0} / {1}", {std::to_string(s.extra_starts_used()), std::to_string(kMaxExtraStarts)}).c_str());

    if (!s.rows().empty()) {

        group("tags");
        for (const StartRow& row : s.rows()) {
            std::string label = "#" + std::to_string(row.position) + " " + (row.arm == Arm::Without ? tr("without") : tr("with"));
            if (row.time_ms) label += " " + seconds(static_cast<double>(*row.time_ms));
            const char* style = "";
            if (!row.valid) {
                label += std::string(" ") + tr("discarded");
                style = "bad";
            } else if (row.cold_class != "warm") {
                label += " " + std::string(row.cold_class == "cold" ? tr("cold") : row.cold_class == "unclear" ? tr("unclear") : row.cold_class.c_str());
                style = "warn";
            }
            if (row.input_during_start.value_or(false)) label += std::string(" ") + tr("(input)");
            ui::document.add("tag", label, {}, style);
        }
        end();
    }

    wrapped(tr("Please leave the computer alone until the series ends. Closing the Manager loses the series; the "
               "running start still quits by itself."));

    if (p.stopping) {
        banner("stopping", Tone::Warn, tr("Stopping: this start finishes and quits cleanly, then the series ends."));
    } else if (button(tr("Stop"))) {
        runner_->stop();
    }
}

void BenchmarkTab::draw_result() {

    if (!report_) {
        if (prepared_.valid()) {
            wrapped(tr("Making the report..."));
            return;
        }
        // The series ended before its first start.
        banner("ended", Tone::Warn, std::string(tr("The series ended before a start ran.")) + " " + series_note_);
        if (primary_button(tr("New series"))) reset();
        return;
    }
    const Json& r = *report_;
    const Json& series = r["series"];
    const Json& result = r["result"];
    const std::string without = arm_words("without"), with = arm_words("with");
    if (series["state"].as_string() == "complete") {
        state_row(Tone::Good, tr("Series complete."));
    } else {
        begin_banner("stopped", Tone::Warn);
        wrapped(trf("Series stopped: {0}", {stop_reason_text(series["stop_reason"].as_string())}));
        if (from_series_ && !series_note_.empty()) weak_wrapped(series_note_);
        end_banner(Tone::Warn);
    }
    weak_wrapped(trf("{0}, {1} of {2} extra starts used, target {3} valid warm starts without and with the plugin each.",
             {plural(static_cast<int64_t>(r["starts"].items().size()), N_("{0} start|{0} starts")),
              std::to_string(result["extra_starts_used"].as_integer()), std::to_string(kMaxExtraStarts),
              std::to_string(series["target"].as_integer())}));

    begin_surface("warm", tr("Warm starts"), "Benchmark");
    group("table");
    cells({tr("Arm"), "n", tr("Median"), tr("Min\xE2\x80\x93max"), tr("Every time")}, true);
    for (const char* arm : {"without", "with"}) {
        const Json& a = result["warm"][arm];
        std::vector<std::string> times;
        for (const Json& t : a["times_ms"].items()) times.push_back(seconds(t.as_number()));
        cells({arm_words(arm), std::to_string(a["n"].as_integer()),
               a["median_ms"].is_number() ? seconds(a["median_ms"].as_number()) : "-",
               a["min_ms"].is_number() ? seconds(a["min_ms"].as_number()) + " – " + seconds(a["max_ms"].as_number()) : "-",
               join(times)});
    }
    end();
    dot_strip(result["warm"], without, with);

    const Json& d = result["difference"];
    if (d.is_object()) {
        const std::string line = trf("With {0}: {1}", {series["compared"]["id"].as_string(),
                                                       signed_difference(d["ms"].as_number(), d["percent"].as_number())});
        if (d["ranges_overlap"].as_bool()) {
            wrapped(line.c_str());
            state_row(Tone::Warn, tr("Ranges overlap: the difference is uncertain."));
        } else {
            colored_wrapped(d["ms"].as_number() < 0 ? Tone::Good : Tone::Bad, line);
        }
    } else {
        weak(tr("No difference: it needs a valid warm start in both arms."));
    }

    end();
    begin_surface("cold", tr("Cold starts"));
    const Json& cold = result["cold"];
    if (cold["starts"].items().empty()) {
        weak(tr("No cold start in this series."));
    } else {
        group("table");
        cells({tr("Start"), tr("Arm"), tr("Time"), tr("Kind")}, true);
        for (const Json& c : cold["starts"].items()) {
            cells({"#" + std::to_string(c["position"].as_integer()), arm_words(c["arm"].as_string()),
                   seconds(c["time_ms"].as_number()), cold_kind_text(c["kind"].as_string())});
        }
        end();
    }
    if (cold["difference"].is_object()) {
        wrapped(trf("Cold, with {0}: {1}", {series["compared"]["id"].as_string(),
                                                           signed_difference(cold["difference"]["ms"].as_number(),
                                                                             cold["difference"]["percent"].as_number())})
                                   .c_str());
    } else {
        weak(tr("A cold difference needs a cold start in both arms."));
    }

    end();
    heading(tr("Starts that do not count"));
    if (result["not_counted"].items().empty()) weak(tr("None."));
    for (const Json& n : result["not_counted"].items()) {
        const int64_t position = n["position"].as_integer();
        std::string line = "#" + std::to_string(position) + ": " + not_counted_text(n["reason"].as_string());
        const Json& cost = start_at(r, position)["cold_start"]["open_cost"];
        if (n["reason"].as_string() == "unclear" && cost.is_object() && cost["files"].as_integer() > 0) {
            char per_file[64];
            std::snprintf(per_file, sizeof(per_file), "%.3f", cost["ms"].as_number() / cost["files"].as_number());
            line += ", " + trf("{0} ms per file", {per_file});
        }
        bullet(line);
    }
    if (!result["input_during_start"].items().empty()) {
        std::vector<std::string> positions;
        for (const Json& p : result["input_during_start"].items()) positions.push_back("#" + std::to_string(p.as_integer()));
        wrapped(trf("Keyboard or mouse was used during {0}; those starts still count.", {join(positions)}));
    }
    std::vector<std::string> missing;
    for (const Json& item : result["not_measured"].items()) missing.push_back(not_measured_words(item.as_string(), without, with));
    weak_wrapped(trf("Not measured: {0}.", {join(missing)}));

    if (primary_button(tr("Review the report and send..."))) screen_ = Screen::Preview;

    if (button(from_series_ ? tr("New series") : tr("Back"))) reset();
    if (!report_file_.empty()) {

        weak(trf("Kept as {0}", {u8(report_file_.filename())}));
    }
    if (!keep_error_.empty()) banner("keep", Tone::Bad, trf("The report could not be kept: {0}", {keep_error_}));
}

void BenchmarkTab::draw_preview() {
    const Json& r = *report_;
    const Json& result = r["result"];

    if (text_button(tr("< Result"))) screen_ = Screen::Result;

    wrapped(tr("The report, exactly as it is sent"));

    heading(tr("Result"));
    const Json& w = result["warm"];
    std::string line;
    for (const char* arm : {"without", "with"}) {
        line += (line.empty() ? "" : "; ") + arm_words(arm) + ": " +
                (w[arm]["median_ms"].is_number() ? trf("median {0}", {seconds(w[arm]["median_ms"].as_number())})
                                                 : std::string(tr("no warm start"))) +
                " (n = " + std::to_string(w[arm]["n"].as_integer()) + ")";
    }
    if (result["difference"].is_object()) {
        line += "; " + signed_difference(result["difference"]["ms"].as_number(), result["difference"]["percent"].as_number());
    }
    wrapped(line + ".");
    weak(plural(static_cast<int64_t>(r["starts"].items().size()), N_("{0} start|{0} starts")) + ", " +
         plural(static_cast<int64_t>(result["cold"]["starts"].items().size()), N_("{0} cold start|{0} cold starts")) + ", " +
         plural(static_cast<int64_t>(result["not_counted"].items().size()), N_("{0} start that does not count|{0} starts that do not count")) +
         ".");

    heading(tr("Your computer"));
    const Json& s = r["system"];
    wrapped(trf("{0}, {1} logical cores, {2} GB of memory", {s["cpu"].as_string(), std::to_string(s["logical_cores"].as_integer()),
                                                            std::to_string(s["ram_gb"].as_integer())}));
    wrapped(trf("Drives: game folder {0}, EU4 user folder {1}, Workshop folder {2}",
                {s["drives"]["game"].as_string(), s["drives"]["user"].as_string(), s["drives"]["workshop"].as_string()}));
    std::vector<std::string> av;
    for (const Json& a : s["antivirus"].items()) av.push_back(a.as_string());
    wrapped(trf("Windows build {0}; antivirus: {1}",
                {std::to_string(s["windows_build"].as_integer()), av.empty() ? std::string(tr("none reported")) : join(av)}));

    heading(tr("Mods"));
    const Json& m = r["mods"];
    wrapped(trf("{0} enabled ({1} local, counted only), about {2} files and {3} MB",
                {std::to_string(m["enabled"].as_integer()), std::to_string(m["local"].as_integer()),
                 std::to_string(m["files"].as_integer()), std::to_string(m["size_mb"].as_integer())}));
    bool include = include_ids_;
    ui::document.disable(sent_ || sending_.valid() || !workshop_ids_);
    if (checkbox(tr("Include the Workshop ids of my mods"), &include)) switch_workshop_ids(include);
    ui::document.enable();
    if (m["workshop_ids"].is_array()) {
        std::vector<std::string> ids;
        for (const Json& id : m["workshop_ids"].items()) ids.push_back(id.as_string());
        weak(ids.empty() ? std::string(tr("No Workshop mods.")) : join(ids));
    }

    heading(tr("Versions"));
    const Json& v = r["versions"];
    wrapped(trf("EU4: {0}; Anvil {1}", {v["game"]["build"].is_string()
                                            ? v["game"]["build"].as_string()
                                            : trf("unknown build, eu4.exe SHA-256 {0}", {v["game"]["sha256"].as_string()}),
                                        v["anvil"].as_string()}));
    group("table");
    cells({tr("Plugin"), tr("Version"), tr("Source"), "SHA-256"}, true);
    for (const Json& p : v["plugins"].items()) {
        cells({p["id"].as_string(), p["version"].as_string(),
               p["source"].as_string() == "workshop" ? trf("Workshop {0}", {p["workshop_item"].as_string()}) : tr("local"),
               p["sha256"].as_string()});
    }
    end();

    heading(tr("Plugin state in each start"));
    std::vector<std::string> ids;
    for (const Json& start : r["starts"].items()) {
        for (const auto& [id, state] : start["plugins"].members()) {
            if (std::find(ids.begin(), ids.end(), id) == ids.end()) ids.push_back(id);
        }
    }
    const int columns = 1 + static_cast<int>(r["starts"].items().size());
    if (!ids.empty() && columns <= 64) {
        group("table");
        auto& headers = ui::document.add("columns").set("cells", Json::array());
        headers.push(tr("Plugin"));
        for (const Json& start : r["starts"].items()) headers.push("#" + std::to_string(start["position"].as_integer()));
        for (const std::string& id : ids) {
            auto& row = ui::document.add("row").set("cells", Json::array());
            row.push(id);
            for (const Json& start : r["starts"].items()) {
                const Json& p = start["plugins"][id];
                if (p.is_null()) {
                    row.push("-");
                    continue;
                }
                const std::string state = p["state"].as_string();
                std::string cell = state == "loaded"     ? tr("loaded")
                                   : state == "disabled" ? (p["by"].as_string() == "arm" ? tr("disabled (arm)") : tr("disabled (you)"))
                                   : state == "skipped"  ? trf("skipped: {0}", {p["reason"].as_string()})
                                   : state == "failed"   ? tr("failed")
                                   : state == "pending"  ? tr("pending")
                                                         : state;
                if (p["participant"].as_bool() && !p["done"].as_bool()) cell += ", " + std::string(tr("not finished"));
                row.push(cell);
            }
        }
        end();
    }

    for (const auto& [plugin, schema] : r["plugin_schemas"].members()) {
        heading(trf("Fields reported by {0}", {plugin}).c_str());
        std::vector<int> starts;
        for (const Json& start : r["starts"].items()) {
            if (start["plugins"][plugin]["participant"].as_bool()) starts.push_back(static_cast<int>(start["position"].as_integer()));
        }
        if (starts.empty()) continue;
        int& shown = fields_start_[plugin];
        if (std::find(starts.begin(), starts.end(), shown) == starts.end()) shown = starts.front();
        std::vector<std::string> choices;
        int selected = 0;
        for (const int pos : starts) {
            if (pos == shown) selected = static_cast<int>(choices.size());
            choices.push_back("#" + std::to_string(pos));
        }
        if (ui::select(tr("Start"), choices, selected)) shown = starts[static_cast<size_t>(selected)];
        const Json& entry = start_at(r, shown)["plugins"][plugin];
        if (!entry["done"].as_bool()) {
            state_row(Tone::Warn,
                      trf("In this start {0} had not finished when the game quit: values it set later are missing.", {plugin}));
        }
        if (entry["learning"].is_string()) weak(trf("Learning: {0}", {entry["learning"].as_string()}));
        std::string group = "\x01";
        for (const auto& [name, field] : schema.members()) {
            const size_t dot = name.find('.');
            const std::string prefix = dot == std::string::npos ? "" : name.substr(0, dot);
            if (prefix != group) {
                group = prefix;
                if (!prefix.empty()) wrapped(prefix.c_str());
            }
            const auto plugin_labels = labels_.find(plugin);
            std::string label = name.substr(dot == std::string::npos ? 0 : dot + 1);
            if (plugin_labels != labels_.end() && plugin_labels->second.count(name) != 0) label = plugin_labels->second.at(name);
            std::string value = text_of(entry["fields"][name]);
            if (field["unit"].is_string() && !entry["fields"][name].is_null()) value += " " + field["unit"].as_string();
            fact(label, value);
        }

    }
    weak_wrapped(tr("Field labels appear only here, not in the report. Never in a report: computer and account names, "
                    "paths, drive models and serial numbers, the GPU, free disk space, local mod names, dates and times "
                    "of day, free text, log lines, crash reports, or any install or player identifier."));

    details(tr("Show the JSON"), true);
    ui::code(report_text_);
    weak(tr("These are exactly the bytes kept on this computer, sent and copied."));
    end();
    draw_send();
}

void BenchmarkTab::draw_send() {
    char size[32];
    std::snprintf(size, sizeof(size), "%.1f KB", static_cast<double>(report_text_.size()) / 1024.0);
    actions();
    ui::document.disable(sent_ || sending_.valid());
    const std::string send = sent_ ? std::string(tr("Sent")) : sending_.valid() ? std::string(tr("Sending...")) : trf("Send ({0})", {size});
    if (primary_button((send).c_str())) sending_ = std::async(std::launch::async, post_report, report_text_);
    ui::document.enable();

    if (text_button((trf("Copy ({0})", {size})).c_str())) {
        copy_outcome_ = copy_to_clipboard(window_, report_text_) ? tr("Copied. Paste it into an issue or a message.")
                                                                 : tr("The clipboard could not be opened.");
    }
    end();
    if (!send_outcome_.empty()) {
        if (send_failed_) banner("send", Tone::Bad, send_outcome_);
        else state_row(Tone::Good, send_outcome_);
    }
    if (scroll_to_send_) ui::document.add("scroll");
    if (!copy_outcome_.empty()) weak(copy_outcome_);

    weak_wrapped(trf("Send uploads this report to bench.happydwarf.dev, run on Cloudflare. Cloudflare sees your IP "
                     "address for rate limiting; it is not stored. The server adds only the day it received the report, "
                     "and keeps reports for 24 months. To have this report deleted, send its series id {0} to {1}.",
                     {(*report_)["series_id"].as_string(), kPrivacyAddress}));
    if (text_button(tr("The privacy note"))) open_url(kPrivacyUrl);
}

}  // namespace anvil::manager
