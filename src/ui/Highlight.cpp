#include "ui/Highlight.h"

#include <RmlUi/Core.h>

#include <algorithm>
#include <cstdio>
#include <unordered_map>
#include <vector>

namespace {

using Rml::Colourb;

struct Tint {          // one text element whose colour follows the level
    Rml::Element* el = nullptr;
    Colourb rest, lit;
};

struct State {
    float level = 0.f, from = 0.f, target = 0.f;
    double start = 0.0;
    bool seen = true;
    bool textless = false;          // play / primary / disabled: the text keeps its colour
    std::vector<Tint> tints;        // text colours that change with the level (rows: the muted hint; buttons: the label)
    float applied = -1.f;           // level the inline colours were last set for
};

std::unordered_map<Rml::Element*, State>& states() {
    static std::unordered_map<Rml::Element*, State> m;
    return m;
}

float ease(float k) {   // the one easing: quadratic out
    k = std::min(1.f, std::max(0.f, k));
    return k * (2.f - k);
}

Colourb mix(Colourb a, Colourb b, float k) {
    auto m = [&](Rml::byte x, Rml::byte y) { return static_cast<Rml::byte>(float(x) + (float(y) - float(x)) * k + 0.5f); };
    return Colourb(m(a.red, b.red), m(a.green, b.green), m(a.blue, b.blue), m(a.alpha, b.alpha));
}

void setColour(Rml::Element* e, Colourb c) {
    char b[48];
    std::snprintf(b, sizeof b, "rgba(%d,%d,%d,%d)", c.red, c.green, c.blue, c.alpha);
    e->SetProperty("color", b);
}

const Colourb kWhite(255, 255, 255, 255);
const Colourb kSecondary(0xA9, 0xC6, 0xE6, 255);   // --text-secondary

bool lit(Rml::Element* e) {
    return e->IsPseudoClassSet("hover") || e->IsPseudoClassSet("focus") || e->IsClassSet("focused");
}

// Collects the text elements whose colour should follow the level and remembers their resting colour.
void collectTints(Rml::Element* e, State& s) {
    s.tints.clear();
    if (e->IsClassSet("setrow")) {
        Rml::ElementList hints;
        e->QuerySelectorAll(hints, ".muted");
        for (auto* h : hints) s.tints.push_back({h, h->GetComputedValues().color(), kSecondary});
    } else if (e->GetTagName() == "button" && !s.textless) {
        s.tints.push_back({e, e->GetComputedValues().color(), kWhite});
    }
}

}  // namespace

void resetHighlights() { states().clear(); }

float highlightLevel(Rml::Element* e) {
    auto& m = states();
    auto it = m.find(e);
    return it == m.end() ? 0.f : it->second.level;
}

void updateHighlights(Rml::ElementDocument* doc) {
    if (!doc || !Rml::GetSystemInterface()) return;
    const double now = Rml::GetSystemInterface()->GetElapsedTime();
    auto& m = states();
    for (auto& kv : m) kv.second.seen = false;

    Rml::ElementList list;
    doc->QuerySelectorAll(list, ".nav, .setrow, .modcard, .stepbtn, input.field");
    for (Rml::Element* e : list) {
        auto it = m.find(e);
        const bool disabled = e->HasAttribute("disabled");
        const float target = (!disabled && lit(e)) ? 1.f : 0.f;
        if (it == m.end()) {   // first sight: start at the state, no fade
            State s;
            s.level = s.from = s.target = target;
            s.start = now - kHighlightSeconds;
            s.textless = disabled || e->IsClassSet("play") || e->IsClassSet("primary");
            it = m.emplace(e, std::move(s)).first;
            if (target > 0.f) collectTints(e, it->second);   // already lit: its text colours are lit from the start
        }
        State& s = it->second;
        s.seen = true;
        if (s.target != target) {   // the one place where a change of state starts its fade
            if (s.tints.empty() || s.level == 0.f) collectTints(e, s);   // resting colours are read while no inline colour is set
            s.from = s.level;
            s.target = target;
            s.start = now;
        }
        s.level = s.from + (s.target - s.from) * ease(float((now - s.start) / kHighlightSeconds));
        if (now - s.start >= kHighlightSeconds) s.level = s.target;
        if (s.level != s.applied) {
            for (const Tint& t : s.tints) {
                if (s.level <= 0.f && s.target == 0.f) t.el->RemoveProperty("color");   // back to the stylesheet colour
                else setColour(t.el, mix(t.rest, t.lit, s.level));
            }
            s.applied = s.level;
        }
    }
    for (auto it = m.begin(); it != m.end();) it = it->second.seen ? std::next(it) : m.erase(it);
}
