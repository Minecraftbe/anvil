// Where a plugin comes from (origin_view.hpp): the origin card and the pieces
// of the approval prompt and the zip install dialog, for both apps.
#include "ui/origin_view.hpp"
#include "ui/forge_widgets.hpp"

#include "i18n/translate.hpp"
#include "ui/line_breaks.hpp"
#include "ui/text_wrap.hpp"

#include <imgui.h>

#include <algorithm>
#include <cmath>

namespace anvil::ui {

namespace {

using i18n::N_;
using i18n::tr;
using i18n::trf;
using i18n::trn;

void weak_wrapped(const std::string& text) {
    ImGui::PushStyleColor(ImGuiCol_Text, kTextWeak);
    text_wrapped(text);
    ImGui::PopStyleColor();
}

// The pieces a line may break between: text up to and with a space, or a CJK
// character on its own (with the marks that may not start a line after it).
std::vector<std::string> break_units(const std::string& text) {
    std::vector<std::string> units;
    std::string current;
    uint32_t previous = 0;
    for (size_t i = 0; i < text.size();) {
        size_t length = 1;
        const uint32_t c = utf8_at(text, i, length);
        const bool cjk_break = (breaks_anywhere(c) || breaks_anywhere(previous)) && !no_line_start(c) && !no_line_end(previous);
        if (cjk_break && !current.empty()) {
            units.push_back(std::move(current));
            current.clear();
        }
        current.append(text, i, length);
        if (c == ' ') {
            units.push_back(std::move(current));
            current.clear();
        }
        previous = c;
        i += length;
    }
    if (!current.empty()) units.push_back(std::move(current));
    return units;
}

float trimmed_width(const std::string& unit) {
    size_t end = unit.size();
    while (end > 0 && unit[end - 1] == ' ') --end;
    return ImGui::CalcTextSize(unit.data(), unit.data() + end).x;
}

}  // namespace

std::string draw_runs(const std::vector<Run>& runs, const ImVec4& text_color) {
    std::string clicked;
    const float right = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
    bool first = true;
    const auto place = [&](float width) {
        if (first) {
            first = false;
            return;
        }
        const float end = ImGui::GetItemRectMax().x;
        if (end + width <= right) ImGui::SameLine(0.0f, 0.0f);
    };
    int link = 0;
    for (const Run& run : runs) {
        if (!run.url.empty()) {
            place(ImGui::CalcTextSize(run.text.c_str()).x);
            ImGui::PushID(link++);
            if (ImGui::TextLink(run.text.c_str())) clicked = run.url;
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", run.url.c_str());
            ImGui::PopID();
            continue;
        }
        ImGui::PushStyleColor(ImGuiCol_Text, text_color);
        for (const std::string& unit : break_units(run.text)) {
            place(trimmed_width(unit));
            ImGui::TextUnformatted(unit.data(), unit.data() + unit.size());
        }
        ImGui::PopStyleColor();
    }
    return clicked;
}

std::string draw_origin_card(const char* id, const OriginFacts& origin, OriginPlace place, bool* ack) {
    const OriginCard c = origin_card(origin, place);
    begin_card(id);
    const float line = ImGui::GetTextLineHeight();
    draw_icon(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos(), line, c.icon, ImGui::GetColorU32(c.tone ? tone_color(*c.tone) : kTextWeak));
    const float indent = line + ImGui::GetStyle().ItemInnerSpacing.x * 2;
    ImGui::Indent(indent);
    strong_wrapped(c.title.c_str());
    const std::string clicked = draw_runs(c.line, kTextWeak);
    if (!c.reason.empty()) {
        // The team's reason as a short quote: a `line` bar at its left.
        const float bar = std::max(2.0f, std::round(px(3)));
        const float gap = std::round(ImGui::GetFontSize() * 0.5f);
        ImGui::Dummy(ImVec2(0, ImGui::GetStyle().ItemSpacing.y * 0.5f));
        const ImVec2 top = ImGui::GetCursorScreenPos();
        ImGui::Indent(bar + gap);
        text_wrapped(c.reason);
        ImGui::Unindent(bar + gap);
        ImGui::GetWindowDrawList()->AddRectFilled(top, ImVec2(top.x + bar, ImGui::GetItemRectMax().y), ImGui::GetColorU32(kLine));
    }
    if (!c.checkbox.empty() && ack != nullptr) {
        ImGui::Spacing();
        checkbox(c.checkbox.c_str(), ack);
    }
    ImGui::Unindent(indent);
    end_card();
    return clicked;
}

std::string draw_prompt_top(const PluginPrompt& p, bool* ack) {
    if (!p.above.empty()) weak_wrapped(p.above);
    const std::string version = p.old_version.empty() ? p.version : p.old_version + " \xE2\x86\x92 " + p.version;
    ImGui::PushFont(g_title_font, heading_size());
    text_wrapped(p.name + " " + version);
    ImGui::PopFont();
    if (!p.byline.empty()) weak_wrapped(p.byline);
    if (!p.note.empty()) weak_wrapped(p.note);
    ImGui::Spacing();
    return draw_origin_card("origin", p.origin, p.place, ack);
}

void footer_line(const std::string& text) {
    const float line = ImGui::GetTextLineHeight();
    draw_icon(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos(), line, Icon::Pc, ImGui::GetColorU32(kTextWeak));
    const float indent = line + ImGui::GetStyle().ItemInnerSpacing.x * 2;
    ImGui::Indent(indent);
    weak_wrapped(text.empty() ? std::string(tr("Plugins run inside the game with full access to your PC.")) : text);
    ImGui::Unindent(indent);
}

void draw_prompt_bottom(const PluginPrompt& p) {
    ImGui::Spacing();
    fact_chips(prompt_chips(p));
    ImGui::Spacing();
    footer_line(p.footer);
    if (!p.details.empty() && begin_fold((std::string(tr("Details")) + "###details").c_str())) {
        if (begin_facts("details-facts")) {
            for (const auto& [name, value] : p.details) fact(name.c_str(), value);
            end_facts();
        }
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

ImVec4 look_color(LookItem::Why why) {
    return why == LookItem::Why::Harmful || why == LookItem::Why::WithdrawnSecurity ? kBad : kWarn;
}

}  // namespace anvil::ui
