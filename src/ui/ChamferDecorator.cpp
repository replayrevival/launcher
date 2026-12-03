#include "ui/ChamferDecorator.h"

#include "ui/Highlight.h"

#include <RmlUi/Core.h>
#include <RmlUi/Core/Decorator.h>
#include <RmlUi/Core/Geometry.h>
#include <RmlUi/Core/Mesh.h>
#include <RmlUi/Core/RenderManager.h>

#include <array>
#include <cmath>
#include <string>
#include <unordered_map>

namespace {

using Rml::Vector2f;

void addPoly(Rml::Mesh& mesh, const std::array<Vector2f, 8>& pts, Rml::ColourbPremultiplied col) {
    const int base = int(mesh.vertices.size());
    Vector2f c{0, 0};
    for (auto& p : pts) c += p * (1.f / 8.f);
    mesh.vertices.push_back({c, col, {0, 0}});
    for (auto& p : pts) mesh.vertices.push_back({p, col, {0, 0}});
    for (int i = 0; i < 8; ++i) {
        mesh.indices.push_back(base);
        mesh.indices.push_back(base + 1 + i);
        mesh.indices.push_back(base + 1 + (i + 1) % 8);
    }
}

// Quad strip between two octagons (outer and inner), one colour.
void addRing(Rml::Mesh& mesh, const std::array<Vector2f, 8>& outer, const std::array<Vector2f, 8>& inner,
             Rml::ColourbPremultiplied col) {
    const int base = int(mesh.vertices.size());
    for (auto& p : outer) mesh.vertices.push_back({p, col, {0, 0}});
    for (auto& p : inner) mesh.vertices.push_back({p, col, {0, 0}});
    for (int i = 0; i < 8; ++i) {
        const int j = (i + 1) % 8;
        const int o0 = base + i, o1 = base + j, i0 = base + 8 + i, i1 = base + 8 + j;
        for (int v : {o0, o1, i1, o0, i1, i0}) mesh.indices.push_back(v);
    }
}

// Octagon with 45 degree cut corners, inset by `inset` from the w*h rectangle.
std::array<Vector2f, 8> octagon(float w, float h, float cut, float inset) {
    // An inward offset of t moves a 45 degree edge so the cut measured from the inner rectangle
    // shrinks by t*(2 - sqrt(2)).
    const float c = std::fmax(0.f, cut - inset * (2.f - std::sqrt(2.f)));
    const float l = inset, t = inset, r = w - inset, b = h - inset;
    return {{{l + c, t}, {r - c, t}, {r, t + c}, {r, b - c}, {r - c, b}, {l + c, b}, {l, b - c}, {l, t + c}}};
}

Rml::Colourb mix(Rml::Colourb a, Rml::Colourb b, float k) {
    auto m = [&](Rml::byte x, Rml::byte y) { return static_cast<Rml::byte>(float(x) + (float(y) - float(x)) * k + 0.5f); };
    return Rml::Colourb(m(a.red, b.red), m(a.green, b.green), m(a.blue, b.blue), m(a.alpha, b.alpha));
}

struct ChamferData {
    Rml::Geometry geo;
    float level = -1.f;     // the shared highlight level (ui/Highlight.h) the geometry was built for
    Vector2f size;
    float dp = 1.f;
};

// decorator: chamfer(<cut> <outline width> <fill> <outline colour> [<highlight fill> <highlight outline colour>]);
// the drawn colours go from the resting pair to the highlight pair with the shared level of ui/Highlight.h (hover, focus), so the outline,
// the fill and everything else that changes with the state move together. No glow outside the control.
class ChamferDecorator final : public Rml::Decorator {
public:
    ChamferDecorator(float cut, float line, Rml::Colourb fill, Rml::Colourb outline, Rml::Colourb hlFill, Rml::Colourb hlOutline)
        : cut_(cut), line_(line), fill_(fill), outline_(outline), hlFill_(hlFill), hlOutline_(hlOutline) {}

    Rml::Mesh buildMesh(const Vector2f& size, float dp, float opacity, float level) const {
        const float cut = cut_ * dp, line = line_ * dp;
        const Rml::Colourb fill = mix(fill_, hlFill_, level), outline = mix(outline_, hlOutline_, level);
        Rml::Mesh mesh;
        if (line > 0.f) {
            const auto outer = octagon(size.x, size.y, cut, 0.f);
            const auto inner = octagon(size.x, size.y, cut, line);
            addRing(mesh, outer, inner, outline.ToPremultiplied(opacity));
        }
        if (fill.alpha > 0) addPoly(mesh, octagon(size.x, size.y, cut, line), fill.ToPremultiplied(opacity));
        return mesh;
    }

    Rml::DecoratorDataHandle GenerateElementData(Rml::Element* e, Rml::BoxArea) const override {
        auto* d = new ChamferData;
        d->dp = e->GetContext() ? e->GetContext()->GetDensityIndependentPixelRatio() : 1.f;
        d->size = e->GetBox().GetSize(Rml::BoxArea::Border).Round();
        d->level = highlightLevel(e);
        d->geo = e->GetRenderManager()->MakeGeometry(buildMesh(d->size, d->dp, e->GetComputedValues().opacity(), d->level));
        return reinterpret_cast<Rml::DecoratorDataHandle>(d);
    }
    void ReleaseElementData(Rml::DecoratorDataHandle h) const override { delete reinterpret_cast<ChamferData*>(h); }
    void RenderElement(Rml::Element* e, Rml::DecoratorDataHandle h) const override {
        auto* d = reinterpret_cast<ChamferData*>(h);
        const float level = highlightLevel(e);
        if (std::fabs(level - d->level) > 0.002f) {   // only while a fade runs (and once when it settles)
            d->level = level;
            d->geo = e->GetRenderManager()->MakeGeometry(buildMesh(d->size, d->dp, e->GetComputedValues().opacity(), level));
        }
        d->geo.Render(e->GetAbsoluteOffset(Rml::BoxArea::Border));
    }

private:
    float cut_, line_;
    Rml::Colourb fill_, outline_, hlFill_, hlOutline_;
};

// decorator: hlrect(<colour>): a plain rectangle of that colour behind a whole row or card, faded in with the shared level.
class HlRectDecorator final : public Rml::Decorator {
public:
    HlRectDecorator(Rml::Colourb col, Rml::Colourb stripe, float stripeW) : col_(col), stripe_(stripe), stripeW_(stripeW) {}
    Rml::DecoratorDataHandle GenerateElementData(Rml::Element* e, Rml::BoxArea) const override {
        auto* d = new ChamferData;
        d->size = e->GetBox().GetSize(Rml::BoxArea::Border).Round();
        d->level = -1.f;
        return reinterpret_cast<Rml::DecoratorDataHandle>(d);
    }
    void ReleaseElementData(Rml::DecoratorDataHandle h) const override { delete reinterpret_cast<ChamferData*>(h); }
    void RenderElement(Rml::Element* e, Rml::DecoratorDataHandle h) const override {
        auto* d = reinterpret_cast<ChamferData*>(h);
        const float level = highlightLevel(e);
        if (level <= 0.f) return;
        if (std::fabs(level - d->level) > 0.002f) {
            d->level = level;
            Rml::Colourb c = col_;
            c.alpha = static_cast<Rml::byte>(float(col_.alpha) * level + 0.5f);
            const Vector2f s = d->size;
            Rml::Mesh mesh;
            const float opacity = e->GetComputedValues().opacity();
            const auto pc = c.ToPremultiplied(opacity);
            mesh.vertices = {{{0, 0}, pc, {0, 0}}, {{s.x, 0}, pc, {0, 0}}, {{s.x, s.y}, pc, {0, 0}}, {{0, s.y}, pc, {0, 0}}};
            mesh.indices = {0, 1, 2, 0, 2, 3};
            if (stripeW_ > 0.f && stripe_.alpha > 0) {   // a bright bar on the left edge: readable from across a room, no arrow needed
                Rml::Colourb sc = stripe_;
                sc.alpha = static_cast<Rml::byte>(float(stripe_.alpha) * level + 0.5f);
                const auto sp = sc.ToPremultiplied(opacity);
                const float w = stripeW_ * (e->GetContext() ? e->GetContext()->GetDensityIndependentPixelRatio() : 1.f);
                const int base = int(mesh.vertices.size());
                mesh.vertices.push_back({{0, 0}, sp, {0, 0}});
                mesh.vertices.push_back({{w, 0}, sp, {0, 0}});
                mesh.vertices.push_back({{w, s.y}, sp, {0, 0}});
                mesh.vertices.push_back({{0, s.y}, sp, {0, 0}});
                for (int i : {0, 1, 2, 0, 2, 3}) mesh.indices.push_back(base + i);
            }
            d->geo = e->GetRenderManager()->MakeGeometry(std::move(mesh));
        }
        d->geo.Render(e->GetAbsoluteOffset(Rml::BoxArea::Border));
    }

private:
    Rml::Colourb col_, stripe_;
    float stripeW_;
};

class ArrowDecorator final : public Rml::Decorator {
public:
    ArrowDecorator(Rml::Colourb col, bool left) : col_(col), left_(left) {}
    Rml::DecoratorDataHandle GenerateElementData(Rml::Element* e, Rml::BoxArea) const override {
        const Vector2f s = e->GetBox().GetSize(Rml::BoxArea::Border).Round();
        const auto c = col_.ToPremultiplied(e->GetComputedValues().opacity());
        Rml::Mesh mesh;
        if (left_) mesh.vertices = {{{s.x, 0}, c, {0, 0}}, {{0, s.y * 0.5f}, c, {0, 0}}, {{s.x, s.y}, c, {0, 0}}};
        else mesh.vertices = {{{0, 0}, c, {0, 0}}, {{s.x, s.y * 0.5f}, c, {0, 0}}, {{0, s.y}, c, {0, 0}}};
        mesh.indices = {0, 1, 2};
        return reinterpret_cast<Rml::DecoratorDataHandle>(
            new Rml::Geometry(e->GetRenderManager()->MakeGeometry(std::move(mesh))));
    }
    void ReleaseElementData(Rml::DecoratorDataHandle h) const override { delete reinterpret_cast<Rml::Geometry*>(h); }
    void RenderElement(Rml::Element* e, Rml::DecoratorDataHandle h) const override {
        reinterpret_cast<Rml::Geometry*>(h)->Render(e->GetAbsoluteOffset(Rml::BoxArea::Border));
    }

private:
    Rml::Colourb col_;
    bool left_;
};

class ChamferInstancer final : public Rml::DecoratorInstancer {
public:
    ChamferInstancer() {
        ids_.cut = RegisterProperty("cut", "8").AddParser("number").GetId();
        ids_.line = RegisterProperty("outline", "2").AddParser("number").GetId();
        ids_.fill = RegisterProperty("fill", "transparent").AddParser("color").GetId();
        ids_.outline = RegisterProperty("outline-color", "#3FD4FF").AddParser("color").GetId();
        ids_.hlFill = RegisterProperty("hl-fill", "#01020304").AddParser("color").GetId();   // sentinel: not given = same as at rest
        ids_.hlOutline = RegisterProperty("hl-outline-color", "#01020304").AddParser("color").GetId();
        RegisterShorthand("decorator", "cut, outline, fill, outline-color, hl-fill, hl-outline-color", Rml::ShorthandType::FallThrough);
    }
    Rml::SharedPtr<Rml::Decorator> InstanceDecorator(const Rml::String&, const Rml::PropertyDictionary& p,
                                                     const Rml::DecoratorInstancerInterface&) override {
        const auto fill = p.GetProperty(ids_.fill)->Get<Rml::Colourb>();
        const auto outline = p.GetProperty(ids_.outline)->Get<Rml::Colourb>();
        // no highlight pair given: the control keeps its look in every state
        const Rml::Colourb none(1, 2, 3, 4);
        Rml::Colourb hlFill = p.GetProperty(ids_.hlFill)->Get<Rml::Colourb>(), hlOutline = p.GetProperty(ids_.hlOutline)->Get<Rml::Colourb>();
        if (hlFill == none) hlFill = fill;
        if (hlOutline == none) hlOutline = outline;
        return Rml::MakeShared<ChamferDecorator>(p.GetProperty(ids_.cut)->Get<float>(), p.GetProperty(ids_.line)->Get<float>(), fill, outline,
                                                  hlFill, hlOutline);
    }

private:
    struct { Rml::PropertyId cut, line, fill, outline, hlFill, hlOutline; } ids_;
};

class HlRectInstancer final : public Rml::DecoratorInstancer {
public:
    HlRectInstancer() {
        id_ = RegisterProperty("color", "#1B4C86").AddParser("color").GetId();
        stripe_ = RegisterProperty("stripe-color", "transparent").AddParser("color").GetId();
        width_ = RegisterProperty("stripe-width", "0").AddParser("number").GetId();
        RegisterShorthand("decorator", "color, stripe-color, stripe-width", Rml::ShorthandType::FallThrough);
    }
    Rml::SharedPtr<Rml::Decorator> InstanceDecorator(const Rml::String&, const Rml::PropertyDictionary& p,
                                                     const Rml::DecoratorInstancerInterface&) override {
        return Rml::MakeShared<HlRectDecorator>(p.GetProperty(id_)->Get<Rml::Colourb>(), p.GetProperty(stripe_)->Get<Rml::Colourb>(),
                                                 p.GetProperty(width_)->Get<float>());
    }

private:
    Rml::PropertyId id_, stripe_, width_;
};

class ArrowInstancer final : public Rml::DecoratorInstancer {
public:
    ArrowInstancer() {
        id_ = RegisterProperty("color", "#FFD43B").AddParser("color").GetId();
        RegisterShorthand("decorator", "color", Rml::ShorthandType::FallThrough);
    }
    Rml::SharedPtr<Rml::Decorator> InstanceDecorator(const Rml::String& name, const Rml::PropertyDictionary& p,
                                                     const Rml::DecoratorInstancerInterface&) override {
        return Rml::MakeShared<ArrowDecorator>(p.GetProperty(id_)->Get<Rml::Colourb>(), name == "arrow-left");
    }

private:
    Rml::PropertyId id_;
};

}  // namespace

// Instancers register properties with RmlUi's parsers, so they must be built after Rml::Initialise().
void registerDecorators() {
    static ChamferInstancer chamfer;
    static HlRectInstancer hlrect;
    static ArrowInstancer arrow;
    Rml::Factory::RegisterDecoratorInstancer("chamfer", &chamfer);
    Rml::Factory::RegisterDecoratorInstancer("hlrect", &hlrect);
    Rml::Factory::RegisterDecoratorInstancer("arrow", &arrow);
    Rml::Factory::RegisterDecoratorInstancer("arrow-left", &arrow);
}

