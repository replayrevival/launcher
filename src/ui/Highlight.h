#pragma once
// One driver for every hover / focus change (Miko, 2026-12-03): a single level (0..1) per control, animated with ONE clock, ONE duration
// (kHighlightSeconds) and ONE easing, from one place. Everything that changes with the state reads that level, so nothing lags:
//   - the chamfer outline and fill of buttons and text fields (ChamferDecorator, colours rest -> highlight),
//   - the soft background behind a whole settings row or mod card (hlrect decorator),
//   - the text colours that change with the state (set here as inline colours).
// Controls need no data-key: the level is kept per element and only exists while the element does.
// Targets: a control is "lit" while the mouse is over it, while it has the controller/keyboard focus, or (rows and mod cards)
// while it has the class "focused" (set by views::updateRowFocus when something inside has the focus).
#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementDocument.h>

constexpr double kHighlightSeconds = 0.12;

// Call once per frame, after views::updateRowFocus(doc) and before the context Update/Render.
void updateHighlights(Rml::ElementDocument* doc);
// Call after the document content was replaced (new elements start at their state, without a fade, and never inherit a level).
void resetHighlights();
// The shared level of an element: 0 = at rest, 1 = fully highlighted.
float highlightLevel(Rml::Element* e);
