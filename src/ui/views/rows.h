#pragma once
// Settings rows as RmlUi markup, built from a LauncherModel. Shared by the launcher screens (App) and the planned
// in-game overlay (docs/OVERLAY.md). No window, no SDL, no input handling: the actions are `data-action` attributes
// ("cycle", "step") that the host turns into LauncherModel::stepSetting().
#include <map>
#include <string>

#include <RmlUi/Core/ElementDocument.h>

#include "core/launcher_model.h"

namespace views {

std::string esc(const std::string& s);  // RML-escape plain text

// A controller button picture (<glyph dir>/<stem>.png, Kenney Input Prompts, CC0). The host sets the folder once
// (the launcher: <exe dir>/assets/glyphs); generated markup uses the absolute path so it works from any document.
void setGlyphDir(const std::string& utf8Dir);
std::string glyphHtml(const std::string& stem);

// One option row. `hint` has one line per '\n'; a line starting with '!' is shown as a warning. `chevrons` adds the
// separate left/right click targets (the row value is a list, not a toggle).
// `apply` ("now" | "match" | "restart" | "") adds the small "applies now" / "next match" / "after restart" badge (overlay).
// `kind`: 0 option row (value text + arrows), 1 switch (on/off), 2 slider (value text + bar + arrows; `pos` 0..1 is the bar fill).
std::string rowHtml(const std::string& id, const std::string& label, const std::string& hint, const std::string& val, bool on, bool chevrons,
                    const std::string& apply = "", int kind = 0, float pos = 0.f);

// Marks the settings row that holds the focus with class "focused" (a calmer highlight behind the whole row). Call once per frame.
void updateRowFocus(Rml::ElementDocument* doc);

// The switch graphic for markup that builds its own button (mods on/off, swap confirm and back).
std::string switchHtml(bool on);

// All rows of a settings page ("video", "enhance", "controls"), including the monitor and resolution rows.
// `applied` (row id -> "now" | "match" | "restart") overrides the schema's badge with what the game really answered.
std::string settingsRows(const LauncherModel& model, const std::string& page, bool badges = false,
                         const std::map<std::string, std::string>* applied = nullptr);

}  // namespace views
