<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# Design pass (Miko's order, 2026-11-17)

Goal: a more polished launcher and in-game menu, controller first, keeping our own brand. shadcn/ui (MIT) was only a *reference* for component patterns. Tokens: `docs/DESIGN_TOKENS.md`. Before and after screenshots: `docs/screenshots/design_pass/` (private, see its README).

## What changed
- **Tokens.** `ui/rcss/tokens.rcss` holds every spacing, size, type, colour and motion value as an RCSS variable; `theme.rcss` and `overlay.rcss` use `var(--...)` only. Both the launcher and the overlay load the same three files. Replaced all inline styles in generated markup with utility classes.
- **Buttons.** Primary (yellow: PLAY, OK, USE THIS FOLDER, dialog actions), secondary (default), ghost (CANCEL, UP, places, COPY DETAILS), destructive (REMOVE, QUIT GAME, YES LEAVE: red at rest). One focus ring for every kind: bright fill, 2 dp cyan outline, glow, yellow arrow in the gutter (controller first; hover and focus are the same state on purpose).
- **Switches** instead of ON/OFF text buttons: Check for updates, V-Sync and the other toggles, Guide button, Swap confirm and back, the per-mod on/off. The knob slides; ON/OFF text stays beside it so state is not colour only.
- **Sliders** (bar plus value text, same arrows) for ordered numeric rows: Volume and Render scale (`"slider": "up"/"down"` in settings.json). Volume choices now go 0 to 100 so Right means louder.
- **Tabs** with a clear active state: filled, cyan outline and a yellow underline; a focused tab adds the glow.
- **Cards** for the Overview sections (Preset, Your game, Launcher) and for each installed mod.
- **Dialogs:** a question now shows its actions first and a focused CANCEL last (it used to end with a confusing OK); destructive questions get a red outline and red action. Message boxes keep OK as the primary button.
- **Toasts:** a corner message for "Saved", "Preset applied", "Installed ...", "Removed ...", "Prepared ..." (2.6 s, then a fade). The old inline notes on the Mods tab stay.
- **Help text:** every row keeps its hint under the label; the focused row gets a calm background and its hint brightens.
- **Consistency:** the same row height (min 56 dp), padding, gutter, button heights and spacing scale on every screen; section labels and cards on the page margin, controls one gutter (26 dp) in.
- **Overlay** shares all of it (it builds rows with the same function), including the focused-row highlight and the apply badges.
- **Bug found on the way:** `launcher --overlay` crashed at exit (the overlay's context outlived the UI library). Fixed (it is a developer flag; the in-game overlay shuts down in the right order).

## Not done / for review
- The toast has no icon, and there are no tooltips on hover: the hint text under each row plays that role (a controller has no hover).
- The pixel font renders some capital letters of the big setup title oddly ("CHOOSE" looks like "OHOOSE"): it is the font, unchanged; a different title font would be a brand decision.
- Controllers tab and the setup screens are tidied by tokens but not carded.
- UI size is still an arrow row, not a slider (its range is not a fixed list).
- Light theme: not planned, the blueprint look is the brand.

## How to check
`scripts\design_shots.ps1 -Pkg <package folder> -Out <folder>` writes the whole before/after set (13 screens). The package must be on E: or F:.
