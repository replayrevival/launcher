<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# Design tokens (launcher and in-game overlay)

One set of values for spacing, type, colour, shape and motion. They live in **`ui/rcss/tokens.rcss`** as RCSS variables (`var(--name)`); `theme.rcss` and `overlay.rcss` contain no colour or size literals except one-off geometry (switch and arrow sizes). The overlay loads the same three files, so the launcher and the in-game menu cannot drift apart.

The look is ours: navy blueprint grid, yellow primary, cyan focus, chamfered corners, a pixel title font, the feel of the original Xbox dashboard. [shadcn/ui](https://ui.shadcn.com) (MIT) was a *design reference only* for component patterns (button variants, switch, tabs, card, dialog, toast, help text). None of its code or styles is used; RmlUi cannot host React components anyway.

All lengths are `dp` (1 dp = window height / 820 px), so the UI scales with the window. Tokens used inside the `chamfer()` decorator are plain numbers because decorators take numbers.

## Spacing (4 px base scale)
| Token | Value | Used for |
|---|---|---|
| `--s-1` | 4 dp | tight gaps, hairline offsets |
| `--s-2` | 8 dp | gap inside a control group, scrollbar width |
| `--s-3` | 12 dp | gap between related blocks, row gaps |
| `--s-4` | 16 dp | card spacing, button padding |
| `--s-5` | 24 dp | card padding, section spacing |
| `--s-6` | 32 dp | dialog padding |
| `--s-7` / `--s-8` | 40 / 48 dp | page margin, large gaps |
| `--page-x` | 40 dp | left and right page margin |
| `--content-w` | 960 dp | width of the settings column and cards |
| `--nav-indent` | 26 dp | gutter for the yellow selection arrow: labels and cards sit at the margin, controls are indented by this |
| `--h-control` | 44 dp | buttons, value buttons |
| `--h-control-sm` | 32 dp | small and ghost buttons |
| `--row-pad-y` | 12 dp | settings row top and bottom padding (row minimum height 56 dp) |

## Shape
| Token | Value | Used for |
|---|---|---|
| `--cut-sm` / `--cut-md` / `--cut-lg` | 4 / 8 / 12 | chamfer (cut corner) size: switch, buttons, dialogs and primary |
| `--line-1` / `--line-2` | 1 / 2 | outline width in `chamfer()` (small / buttons) |
| `--bw` | 1 dp | hairline borders and dividers (rcss `border`) |
| `--focus-glow` | 9 | glow size of the focus ring |

Radius is a chamfer, not a rounding. There are no drop shadows except the focus glow and the dialog backdrop.

## Type
| Token | Value | Used for |
|---|---|---|
| `--fs-2xs` / `--fs-xs` / `--fs-sm` | 11 / 12 / 13 dp | badges / section labels, mono, legal / hints and help text |
| `--fs-md` | 15 dp | body |
| `--fs-lg` / `--fs-xl` | 18 / 22 dp | status, primary button / big buttons |
| `--fs-2xl` / `--fs-3xl` | 30 / 40 dp | screen title / setup titles |
| `--fw-regular` / `--fw-medium` / `--fw-bold` | 400 / 600 / 700 | body / row labels and values / buttons |
| `--ls-label` / `--ls-button` | 2 / 1.2 dp | letter spacing of small-caps labels / of buttons |

Fonts (literals, because RmlUi cannot use `var()` for `font-family`): everything (body, labels, buttons, dialogs, small headings) **Inter** (Regular, Medium, SemiBold, Bold; Inter 4.1 static files); **Exo 2** (Bold 700 for headings and section titles, Black 900 for the biggest titles: `.title`, `.big-title`, the game title on the hub); the pixel font is gone everywhere (it was not legible small: C read as O, 2 as 8). The Replay Revival wordmark stays as picture art (`wordmark-dark-bg.png`), not a font. All SIL OFL, credited in CREDITS.md. Rule from Miko (2026-12-03).

## Colour
| Token | Value | Role |
|---|---|---|
| `--bg` | `#0A1A33` | window |
| `--surface` | `#0D2142` | cards, buttons at rest, dialogs |
| `--surface-hover` | `#12396A` | hover, focus and selected fill |
| `--surface-pressed` | `#0E2C55` | pressed |
| `--surface-disabled` | `#0B1B38` | disabled fill |
| `--border` | `#2F5C93` | control outline at rest |
| `--border-subtle` | `#1E3A63` | dividers, card outlines |
| `--text` / `--text-strong` | `#D6ECFF` / `#FFFFFF` | body / emphasis |
| `--text-secondary` / `--text-muted` | `#A9C6E6` / `#7C9CC4` | buttons at rest, hints / labels, captions |
| `--text-disabled` | `#4F6D94` | disabled |
| `--accent` / `--accent-soft` | `#3FD4FF` / `#7FE3FF` | focus ring, active, links |
| `--brand` / `--brand-soft` | `#FFD43B` / `#FFE98F` | primary action, warnings, selection arrow |
| `--success` | `#7BE08F` | "applies now", ok toasts |
| `--danger` / `--danger-fill` | `#FF7A7A` / `#3A1626` | destructive actions |
| `--backdrop` | `#040C1BCC` | behind dialogs |

Contrast on `--bg`: body text above 9:1, muted text above 5.5:1, the yellow and cyan accents above 11:1.

## Interaction states
- **Rest**: `--surface` fill, `--border` outline (secondary button).
- **Hover and focus are one state**: `--surface-hover` fill, 2 dp `--accent` outline, `--focus-glow` glow, white text, and for controls a yellow arrow in the gutter. This is deliberate: a controller or keyboard player sees exactly the same ring as a mouse player. Every control uses it, including ghost, danger and primary (primary: white outline and a yellow glow).
- **Pressed**: `--surface-pressed` fill.
- **Selected** (active tab, chosen preset): `--surface-hover` fill and accent outline *without* glow; the active tab also has a 3 dp yellow bar underneath.
- **Disabled**: `--text-disabled` text, `--surface-disabled` fill, `--border-subtle` outline, no hover.
- The row that holds the focus gets a calm background (`.setrow.focused`) and its hint text brightens.

## Components
| Component | Class | Notes |
|---|---|---|
| Button, secondary | `button.nav` | the default |
| Button, primary | `button.play`, `button.primary` | yellow, pixel font; one per screen (PLAY, OK, USE THIS FOLDER, dialog actions) |
| Button, ghost | `button.nav.ghost` | low emphasis: CANCEL, UP, COPY DETAILS, places in the file browser |
| Button, destructive | `button.nav.danger` | red text and outline at rest: REMOVE, QUIT GAME, YES LEAVE; the focus ring stays accent |
| Tabs | `button.nav.tab(.selected)` | selected = fill + yellow underline |
| Option row | `.setrow` + `button.val` | label and hint on the left, value button with arrows on the right |
| Switch | `.switch(.on)` in `button.val.switchrow` | 48x24, the knob slides in `--t-base`; ON/OFF text next to it so it is not colour only |
| Slider | `.slider` in `button.val.sliderrow` | value text, a bar showing the position, the same arrows; set with `"slider": "up"` or `"down"` in settings.json |
| Card | `.card`, `.card-title`, `.modcard` | Overview sections and installed mods |
| Dialog | `.modal-panel` (+ `.danger`) | yellow outline (red for destructive questions); actions first, the safe way out (CANCEL) last and focused |
| Toast | `#toast-host` > `.toast(.ok/.warn/.error)` | corner message for "Saved", "Preset applied", "Installed ...", "Prepared ..."; 2.6 s, then a fade |
| Help text | `.small.muted` under the row label | the row's hint; `.applybadge` adds when it takes effect (overlay) |
| Badge | `.badge(.warn/.bad)` | status chips |

## Motion
Short, ease-out only: `--t-fast` 0.12 s (colour, row highlight), `--t-base` 0.18 s (switch knob, toast fade). Nothing loops or bounces.

## Rules for new screens
1. Use a token, not a literal. If a value is missing, add a token here first.
2. No inline styles in generated markup (only data-driven values such as a slider fill width); use the utility classes (`.mt-*`, `.pad-nav`, `.w-full`, `.block`).
3. Controls sit `--nav-indent` right of the page margin; labels, section labels and cards sit on the margin.
4. One primary button per screen, destructive actions are red, everything optional is ghost.
5. Anything that can be focused must show the focus ring above; never remove it.
6. Overlay and launcher share `rowHtml()` and `settingsRows()`: change a row once, both change.

## Hover and focus (Miko, 2026-12-03)
No glow. Hover (mouse) and focus (controller) look the same: the whole option (button, settings row, mod card, tile) gets a soft lighter fill (`--surface-focus` for buttons, `--row-focus` for rows and cards) and a thin accent outline, fading in over about 120 ms (`--t-fast`). Text stays white or `--text-label` on the highlight. The selected state (active tab, chosen preset) keeps `--surface-hover`, one step darker than focus, and the yellow arrow still marks the controller focus. `--focus-glow` stays in the tokens at 0.
