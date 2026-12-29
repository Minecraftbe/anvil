// Semantics shared by the overlay and the Manager. The renderer chooses
// colours, button shapes and glyphs for these roles.
#pragma once

#include <string>

namespace anvil::ui {

// Where a plugin comes from has six shapes, one per meaning (ui-guidelines §3;
// ui-design-system.md, "Status"), plus two line icons for the origin card and
// the footer line: the anvil (part of Anvil) and a PC. The caller gives the
// colour, since a shape keeps its meaning in every tone.
enum class Icon {
    Listed,     // shield with a tick: on the Anvil team's list
    Withdrawn,  // shield with "!"
    Harmful,    // circle with a slash: known to be harmful
    Link,       // two links of a chain: the author's link, which nobody checked
    Clock,      // waits for you; an update not on the list yet
    NoSource,   // the triangle: no source code, needs a look
    Anvil,      // comes with Anvil
    Pc,         // the footer line: plugins run with full access to your PC
    Folder,     // the plugin's own folder (the opt-in's confirmation)
    Bell,       // notices: the line of those the stack holds back
    Close       // a cross: a notice's close button
};

// The four states a banner or a state row says (docs/ui-guidelines.md §3).
enum class Tone { Good, Warn, Bad, Info };

// A fact chip under the origin card of the approval prompt and the install
// dialog: a tag, never a button; its tooltip may explain it where the page says
// its rule visibly (ui-guidelines §4).
struct FactChip {
    std::string text;
    bool warn = false;
    std::string tip;  // "" for none
};

// What a dialog's buttons answered this frame.
enum class DialogAnswer { None, Cancel, Act };

// How the action's button looks: the ember primary for the safe main action;
// a danger button where the team advises against it, with Cancel as the primary.
enum class ActStyle { Primary, Danger };

}  // namespace anvil::ui
