/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MATRATZE) */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "SwtdMidiLearn.h"
#include "SwtdPresets.h"
#include "PatchFolderIO.h"
#include "Toggle3D.h"
#include "BinaryData.h"
#include <cmath>

using namespace mz_layout;
using juce::Colour;
namespace art = mz_art;

namespace {
constexpr float PRINT = 1.3f;   /* the print's size, everywhere (jack labels ~10 px, knob labels ~11 px in the standard window; Prophet-5 rule) */
constexpr float HUB_R = 42.0f;  /* a splitter's radius */
juce::uint32 hashOf(const char *s, float x, float y)
{
    juce::uint32 h = 2166136261u;
    for (; *s; s++) h = (h ^ (juce::uint8)*s) * 16777619u;
    h ^= (juce::uint32)(x * 13.0f) * 2654435761u;
    h ^= (juce::uint32)(y * 7.0f) * 40503u;
    return h;
}
/* how much each control was turned over eight years (the wear it shows) */
float useOf(const char *id)
{
    static const char *const hot[] = { "cutoff", "res1", "res2", "envAmt", "volume", "glide", "mix1", "mix2", "dlyMix", "dlyFeedback", "dlyTime", "lfoRate", "spacing", "wide", "eg2Release", "eg2Attack", "eg1Decay", "pitchAmt" };
    static const char *const cold[] = { "kbTrack", "pitchAssign", "splitLevel", "att3", "lfo2Rate", "osc4Freq", "mixNoise", "cutoffAmt" };
    juce::String s(id);
    for (auto *h : hot) if (s == h) return 0.85f;
    for (auto *c : cold) if (s == c) return 0.08f;
    return 0.35f;
}
juce::StringArray options(const Element &e) { return juce::StringArray::fromTokens(e.options, "|", ""); }
/* the splitter's on/off button: a small lit cap between the middle jack and the ring, up and to the right */
juce::Point<float> hubButtonOffset() { return { HUB_R * 0.48f * 0.5f, -HUB_R * 0.48f * 0.866f }; }
juce::Point<float> hubJackOffset(int k)
{
    if (k == 0) return {};
    float a = (float)(k - 1) * juce::MathConstants<float>::twoPi / 6.0f + juce::MathConstants<float>::halfPi;
    return { HUB_R * 0.66f * std::cos(a), HUB_R * 0.66f * std::sin(a) };
}
void text(juce::Graphics &g, float x, float y, const juce::String &s, const juce::Font &f, Colour c, float maxW = 0.0f)
{
    g.setFont(f);
    g.setColour(c);
    float w = maxW > 0.0f ? maxW : 400.0f, h = f.getHeight() * 1.6f;
    g.drawFittedText(s, juce::Rectangle<float>(x - w * 0.5f, y - h * 0.5f, w, h).toNearestInt(), juce::Justification::centred, 1, 0.78f);
}
/* a text drawn exactly at (x, y), centred, sub-pixel (drawFittedText rounds to whole units) */
void textAt(juce::Graphics &g, float x, float y, const juce::String &s, const juce::Font &f, Colour c, float maxW = 0.0f)
{
    juce::GlyphArrangement ga;
    ga.addLineOfText(f, s, 0.0f, 0.0f);
    auto bb = ga.getBoundingBox(0, -1, false);
    float sx = 1.0f;
    if (maxW > 0.0f && bb.getWidth() > maxW) sx = juce::jmax(0.78f, maxW / bb.getWidth());
    float asc = f.getAscent(), desc = f.getDescent();
    g.setColour(c);
    ga.draw(g, juce::AffineTransform::scale(sx, 1.0f).translated(x - bb.getWidth() * sx * 0.5f - bb.getX() * sx, y + (asc - desc) * 0.5f - 0.0f));
}
float textWidth(const juce::Font &f, const juce::String &s) { return juce::GlyphArrangement::getStringWidth(f, s); }
/* the room a jack's label has: half the way to the next labelled jack on its row, both sides, so names never touch */
float jackRoom(const mz_layout::Element &e)
{
    float room = 70.0f;
    for (auto &o : mz_layout::elements) {
        if (&o == &e || (o.kind != mz_layout::JACK_IN && o.kind != mz_layout::JACK_OUT) || o.label == nullptr || o.label[0] == 0) continue;
        if (std::abs(o.y - e.y) > 10.0f || std::abs(o.x - e.x) < 1.0f) continue;
        room = juce::jmin(room, std::abs(o.x - e.x) - 6.0f);
    }
    return room;
}
/* the room a text centred at x has inside its section (its frame and the dividers), a little air kept */
float edgeRoom(const mz_layout::Element &e, float x)
{
    const auto &sec = mz_layout::sections[e.section];
    float left = sec.x0, right = sec.x1;
    for (int k = 0; k < sec.ndivs; k++) {
        if (sec.divs[k] <= x) left = juce::jmax(left, sec.divs[k]);
        else right = juce::jmin(right, sec.divs[k]);
    }
    return 2.0f * juce::jmin(x - left, right - x) - 10.0f;
}
/* the same for a button's name: the room to the next button on its row */
float buttonRoom(const mz_layout::Element &e, float most)
{
    float room = most;
    for (auto &o : mz_layout::elements) {
        if ((o.kind != mz_layout::BUTTON && o.kind != mz_layout::BUTTON_PERF) || std::abs(o.y - e.y) > 10.0f || std::abs(o.x - e.x) < 1.0f) continue;
        room = juce::jmin(room, std::abs(o.x - e.x) - 6.0f);
    }
    return room;
}
} // namespace

namespace mzp {

UiResources::UiResources()
{
    plate = juce::ImageCache::getFromMemory(BinaryData::plate_jpg, BinaryData::plate_jpgSize);
    logo = juce::ImageCache::getFromMemory(BinaryData::logo_png, BinaryData::logo_pngSize);
    maker = juce::ImageCache::getFromMemory(BinaryData::swtdr34mz_png, BinaryData::swtdr34mz_pngSize);
}
UiResources::~UiResources() { cache.images.clear(); }

/* ------------------------------------------------------------------------------------------------ a part --- */
Part::Part(Panel &p, int e) : panel(p), element(e)
{
    const auto &x = el();
    label = x.label;
    juce::String id(x.id);
    param = p.proc.paramIndex(id);
    if (x.kind == JACK_IN || x.kind == JACK_OUT) jack = mz_jack_find(x.id);
    setTitle(label);
}
const Element &Part::el() const { return elements[element]; }
float Part::value() const { return param >= 0 ? panel.proc.value(param) : 0.0f; }
void Part::setValue(float v) { if (param >= 0) panel.proc.setValue(param, v); }
void Part::begin() { if (param >= 0) swtd::gestureBegin(panel.proc.param(param)); }
void Part::end() { if (param >= 0) swtd::gestureEnd(panel.proc.param(param)); }
bool Part::hostMenu(const juce::MouseEvent &e)
{
    menuClick = e.mods.isPopupMenu();
    if (!menuClick) return false;
    panel.showHostMenu(param);
    return true;
}
juce::String Part::tipLabel() const
{
    static const char *const tags[] = { "ARP", "LFO", "UTIL", "OSC", "MIXER", "FILTER", "UTIL", "ENV", "DELAY", "OUTPUT", "PERF" };
    int s = el().section;
    return (s >= 0 && s < (int)std::size(tags) ? juce::String(tags[s]) + " " : juce::String()) + label;
}
float Part::density(juce::Graphics &g) const { return juce::jlimit(0.25f, 8.0f, g.getInternalContext().getPhysicalPixelScaleFactor()); }

static float norm(int p, float v) { const auto &i = mz_params[p]; return (v - i.lo) / (i.hi - i.lo); }

/* a knob: the static picture has its body; this draws the white dot on the cap and turns it */
class Knob : public Part
{
public:
    Knob(Panel &p, int e, float radius, char k) : Part(p, e), r(radius), kind(k)
    {
        const auto &x = el();
        setBounds(juce::Rectangle<float>(r * 2.3f, r * 2.3f).withCentre({ x.x, x.y }).getSmallestIntegerContainer());
        dotJitter = (float)(hashOf(x.id, x.x, x.y) % 100) / 100.0f;
    }
    void paint(juce::Graphics &g) override
    {
        /* the white dot on the knob's top ring (the top drawn higher than the foot: the knob's height) */
        const float rr = r * 0.92f;
        auto c = getLocalBounds().toFloat().getCentre() + mz_art::knobTop(rr, 100u + (juce::uint32)element);
        float a = juce::degreesToRadians(135.0f + 270.0f * juce::jlimit(0.0f, 1.0f, norm(param, value())));
        float capr = rr * (kind == 'c' ? 0.74f : 0.8f);
        float pr = (capr + rr * 0.93f) * 0.5f;
        juce::Point<float> dot(c.x + std::cos(a) * pr, c.y + std::sin(a) * pr);
        float dr = rr * (0.055f + 0.008f * dotJitter);
        g.setColour(Colour(0x50000000));
        g.fillEllipse(dot.x - dr + 0.2f, dot.y - dr + 0.35f, dr * 2, dr * 2);
        g.setColour(Colour(242, 242, 236));
        g.fillEllipse(dot.x - dr, dot.y - dr, dr * 2, dr * 2);
    }
    bool hitTest(int x, int y) override { return getLocalBounds().toFloat().getCentre().getDistanceFrom({ (float)x, (float)y }) < r * 1.12f; }
    void mouseDown(const juce::MouseEvent &e) override { if (hostMenu(e)) return; startV = value(); begin(); }
    void mouseDrag(const juce::MouseEvent &e) override
    {
        if (menuClick || e.mods.isPopupMenu()) return;
        const auto &i = mz_params[param];
        float sens = e.mods.isShiftDown() ? 900.0f : 230.0f;
        float d = (float)(-e.getDistanceFromDragStartY() + e.getDistanceFromDragStartX() * 0.5f);
        float v = startV + d / sens * (i.hi - i.lo);
        if (i.kind == MZ_INT) v = std::round(v);
        setValue(v);
    }
    void mouseUp(const juce::MouseEvent &) override { if (!menuClick) end(); menuClick = false; }
    void mouseDoubleClick(const juce::MouseEvent &e) override
    {
        if (e.mods.isPopupMenu()) return;
        begin();
        setValue(mz_params[param].def);
        end();
    }
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) override
    {
        const auto &i = mz_params[param];
        float step = i.kind == MZ_INT ? ((float) swtd::wheelSteps(this, w)) : w.deltaY * 0.12f * (i.hi - i.lo);
        begin();
        setValue(value() + step);
        end();
    }
    float r;
    char kind;
    float dotJitter = 0.0f;
};

/* a pointer knob with its positions printed around it */
class Selector : public Part
{
public:
    Selector(Panel &p, int e) : Part(p, e)
    {
        const auto &x = el();
        r = x.size;
        opts = options(x);
        int n = opts.size();
        float span = n == 4 ? 100.0f : 150.0f;
        for (int i = 0; i < n; i++) angs.push_back(juce::degreesToRadians(-90.0f - span / 2 + span * (float)i / (float)juce::jmax(1, n - 1)));
        voices = x.kind == SELECTOR_VOICES;
        auto b = juce::Rectangle<float>(r * 4.4f, r * 4.0f).withCentre({ x.x, x.y - r * 0.4f });
        if (voices) b = juce::Rectangle<float>(x.x - 62.0f, x.y - 50.0f, 124.0f, 80.0f);
        setBounds(b.getSmallestIntegerContainer());
    }
    int index() const { return juce::jlimit(0, opts.size() - 1, (int)std::lround(value() - mz_params[param].lo)); }
    juce::Point<float> centre() const { const auto &x = el(); return { x.x - (float)getX(), x.y - (float)getY() }; }
    void paint(juce::Graphics &g) override
    {
        auto c = centre();
        int i = index();
        float a = angs[(size_t)i];
        /* the pointer: a white line on the black skirt's top, from the small cap out to the rim */
        const float rr = r * 0.92f;
        auto tc = c + mz_art::knobTop(rr, 100u + (juce::uint32)element);
        juce::Point<float> u(std::cos(a), std::sin(a));
        juce::Path p;
        p.startNewSubPath(tc + u * rr * 0.46f);
        p.lineTo(tc + u * rr * 0.9f);
        g.setColour(Colour(0x60000000));
        g.strokePath(p, juce::PathStrokeType(rr * 0.12f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), juce::AffineTransform::translation(0.3f, 0.5f));
        g.setColour(Colour(240, 240, 234));
        g.strokePath(p, juce::PathStrokeType(rr * 0.09f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        if (voices) {
            /* the chosen mode in cyan, and PARA or POLY */
            auto &f = panel.res.fonts;
            auto t = c + juce::Point<float>(std::cos(a), std::sin(a)) * r * 1.9f;
            textAt(g, t.x, t.y, opts[i], f.labelFont(8.4f * PRINT), art::CYAN);
            textAt(g, i >= 3 ? c.x + 50.0f : c.x - 48.0f, c.y - 22.0f, i >= 3 ? "POLY" : "PARA", f.labelFont(7.6f * PRINT), art::CYAN);
        }
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (hostMenu(e)) return;
        startV = value();
        begin();
        /* a click on a position's name: that position */
        auto p = e.position - centre();
        if (p.getDistanceFromOrigin() > r * 1.25f) {
            float a = std::atan2(p.y, p.x);
            int best = 0;
            for (size_t k = 1; k < angs.size(); k++)
                if (std::abs(std::remainder(a - angs[k], juce::MathConstants<float>::twoPi)) < std::abs(std::remainder(a - angs[(size_t)best], juce::MathConstants<float>::twoPi)))
                    best = (int)k;
            setValue(mz_params[param].lo + (float)best);
            dragged = true;
        } else
            dragged = false;
    }
    void mouseDrag(const juce::MouseEvent &e) override
    {
        if (menuClick || e.mods.isPopupMenu()) return;
        int steps = (int)std::lround((-e.getDistanceFromDragStartY() + e.getDistanceFromDragStartX()) / 18.0f);
        if (steps != 0) dragged = true;
        setValue(juce::jlimit(mz_params[param].lo, mz_params[param].hi, startV + (float)steps));
    }
    void mouseUp(const juce::MouseEvent &) override
    {
        if (menuClick) { menuClick = false; return; }
        if (!dragged) setValue(startV + 1.0f > mz_params[param].hi ? mz_params[param].lo : startV + 1.0f);   /* (a click: the next) */
        end();
    }
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) override
    {
        begin();
        setValue(juce::jlimit(mz_params[param].lo, mz_params[param].hi, value() + ((float) swtd::wheelSteps(this, w))));
        end();
    }
    float r;
    bool voices = false, dragged = false;
    juce::StringArray opts;
    std::vector<float> angs;
};

/* a toggle: the lever thrown toward the position's name */
class Toggle : public Part
{
public:
    Toggle(Panel &p, int e) : Part(p, e)
    {
        const auto &x = el();
        opts = options(x);
        cx = x.x;
        cy = x.kind == PARA_BOX ? x.y + 4.0f : x.y;
        int n = opts.size();
        /* the positions' names exactly where the panel prints them (paintElementStatic: ARP/SEQ 30 apart and centred
         * under the lever; the horizontal switches spaced to their words and their section) */
        float sp = 42.0f;
        if (x.kind == TOGGLE_H || (x.kind == TOGGLE && x.flags != 0)) {
            auto fo = panel.res.fonts.labelFont(8.6f * PRINT);
            float widest = 0.0f;
            for (auto &o : opts) widest = juce::jmax(widest, textWidth(fo, o));
            const auto &sec = sections[x.section];
            sp = juce::jmin(juce::jlimit(42.0f, 50.0f, widest + 8.0f), juce::jmin(x.x - sec.x0, sec.x1 - x.x) - 23.0f);
        }
        for (int i = 0; i < n; i++) {
            if (x.kind == TOGGLE && x.flags == 0) labelX.push_back(x.x - 30.0f + (float)i * 30.0f);
            else if (x.kind == TOGGLE_OCT) labelX.push_back(x.x - 36.0f + (float)i * 36.0f);
            else if (x.kind == PARA_BOX) labelX.push_back(x.x - 14.0f + (float)i * 14.0f);
            else labelX.push_back(x.x - sp + (float)i * sp);
        }
        float x0 = juce::jmin(labelX.front(), cx) - 16.0f, x1 = juce::jmax(labelX.back(), cx) + 16.0f;
        setBounds(juce::Rectangle<float>(x0, cy - 30.0f, x1 - x0, 58.0f).getSmallestIntegerContainer());
        variant = hashOf(x.id, x.x, x.y);
    }
    int index() const
    {
        if (el().kind == PARA_BOX) {
            int vm = (int)std::lround(value());
            return vm < 3 ? vm : (int)panel.paraShown;
        }
        return juce::jlimit(0, opts.size() - 1, (int)std::lround(value() - mz_params[param].lo));
    }
    bool needsRepaint() override { float v = value() + panel.paraShown * 10.0f; bool c = v != shown; shown = v; return c; }
    void paint(juce::Graphics &g) override
    {
        int n = opts.size(), i = index();
        /* the traced chrome toggle of SOLARIUM-23A / HEXENKESSEL (Toggle3D.cpp), thrown toward its position's name */
        juce::Point<float> c(cx - (float)getX(), cy - (float)getY());
        const float u = 1.55f;   /* (panel units a toggle unit: as large as on SOLARIUM-23A) */
        float d = density(g);
        float sc = u * d;
        int q = juce::jmax(1, (int)std::lround(sc * 256.0f));
        int var = (int)(variant % 3u);
        auto &img = panel.res.cache.get("tg" + juce::String(q) + "_" + juce::String(i) + "_" + juce::String(n) + "_" + juce::String(var),
                                        [&] { return tg::renderToggle((float)q / 256.0f, i, n, var, mz_art::PANEL, true); });
        juce::Graphics::ScopedSaveState st(g);
        g.setOpacity(1.0f);
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(img, juce::Rectangle<float>(c.x - 20.0f * u, c.y - 22.0f * u, 40.0f * u, 54.0f * u));
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (hostMenu(e)) return;
        float x = e.position.x + (float)getX();
        int best = 0;
        for (size_t k = 1; k < labelX.size(); k++)
            if (std::abs(x - labelX[k]) < std::abs(x - labelX[(size_t)best])) best = (int)k;
        /* a click on the lever itself (above the names): the next position */
        float y = e.position.y + (float)getY();
        if (std::abs(x - cx) < 11.0f && y < cy + 12.0f) best = (index() + 1) % opts.size();
        begin();
        if (el().kind == PARA_BOX) panel.paraShown = (float)best;
        setValue(mz_params[param].lo + (float)best);
        end();
        repaint();
    }
    void mouseUp(const juce::MouseEvent &) override { menuClick = false; }
    juce::StringArray opts;
    std::vector<float> labelX;
    float cx = 0, cy = 0;
    juce::uint32 variant;
};

/* a cyan rubber button: lit when on (the static picture has it unlit) */
class Button : public Part
{
public:
    Button(Panel &p, int e) : Part(p, e)
    {
        const auto &x = el();
        w = x.size;
        setBounds(juce::Rectangle<float>(w * 1.5f, w * 1.5f).withCentre({ x.x, x.y }).getSmallestIntegerContainer());
        action = juce::String(x.id).startsWith("act:") ? juce::String(x.id).substring(4) : juce::String();
        seed = hashOf(x.id, x.x, x.y);
    }
    bool lit() const
    {
        if (param >= 0) return value() > 0.5f;
        if (down) return true;
        if (action == "tap") {
            float bpm = panel.proc.getUi().tempo;
            double beat = juce::Time::getMillisecondCounterHiRes() / 1000.0 * bpm / 60.0;
            return bpm > 0 && (beat - std::floor(beat)) < 0.12;
        }
        return false;
    }
    bool needsRepaint() override { float v = (lit() ? 1.0f : 0.0f) + (down ? 2.0f : 0.0f) + (recMode() ? 4.0f : 0.0f); bool c = v != shown; shown = v; return c; }
    bool recMode() const { return (action == "rest" || action == "tie" || action == "ratchet") && (int)panel.proc.value(P_ARP_MODE) == 2; }
    void paint(juce::Graphics &g) override
    {
        float d = density(g);
        auto c = getLocalBounds().toFloat().getCentre();
        auto &cache = panel.res.cache;
        bool on = lit();
        if (on || recMode()) {
            float gr = w * 0.6f;
            auto &gl = cache.get("glow" + juce::String(std::lround(gr * d)), [&] { return art::glow(gr * d, 0.35f); });
            art::drawCentred(g, gl, c.x, c.y, d, on ? 1.0f : 0.4f);
        }
        if (on) {
            auto &img = cache.get("btn1_" + juce::String(std::lround(w * d)) + "_" + juce::String(seed % 7), [&] { return art::button(w * d, true, seed % 7); });
            art::drawCentred(g, img, c.x, c.y, d);
        }
        if (down) {
            g.setColour(Colour(0x30000000));
            g.fillRoundedRectangle(juce::Rectangle<float>(w, w).withCentre(c).reduced(1.0f), w * 0.16f);
        }
    }
    bool hitTest(int x, int y) override { return juce::Rectangle<float>(w * 1.05f, w * 1.05f).withCentre(getLocalBounds().toFloat().getCentre()).contains((float)x, (float)y); }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (e.mods.isPopupMenu()) { if (param >= 0) panel.showHostMenu(param); return; }
        down = true;
        auto &pr = panel.proc;
        /* the keyboard's octave: Shift with PLAY (down) or TAP (up), as printed above them */
        if (e.mods.isShiftDown() && (juce::String(el().id) == "play" || action == "tap")) {
            int o = (int)pr.value(P_KB_OCTAVE) + (action == "tap" ? 1 : -1);
            pr.setValue(P_KB_OCTAVE, (float)juce::jlimit(-2, 2, o));
        } else if (param >= 0) {
            begin();
            setValue(value() > 0.5f ? 0.0f : 1.0f);
            end();
        } else if (action == "tap") pr.tapRequest = 1;
        else if (action == "rest") pr.restRequest = 1;
        else if (action == "tie") pr.tieRequest = 1;
        else if (action == "ratchet") pr.ratchetRequest = 1;
        repaint();
    }
    void mouseUp(const juce::MouseEvent &) override { down = false; repaint(); }
    float w;
    bool down = false;
    juce::String action;
    juce::uint32 seed;
};

/* an LED: the LFOs' and the arp's beat, the delay's time, the VCOs' sync (a click switches it) */
class Led : public Part
{
public:
    Led(Panel &p, int e) : Part(p, e)
    {
        const auto &x = el();
        what = juce::String(x.id).substring(4);
        if (what.startsWith("sync")) param = p.proc.paramIndex(what);
        setBounds(juce::Rectangle<float>(x.x - (what.startsWith("sync") ? 32.0f : 9.0f), x.y - 9.0f, what.startsWith("sync") ? 41.0f : 18.0f, 18.0f)
                      .getSmallestIntegerContainer());
        if (!what.startsWith("sync")) setInterceptsMouseClicks(false, false);
        label = what.startsWith("sync") ? juce::String("SYNC ") + what.getLastCharacters(1) : juce::String();
    }
    float level() const
    {
        auto u = panel.proc.getUi();
        if (what == "lfo") return juce::jlimit(0.0f, 1.0f, u.lfo * 0.5f + 0.5f);
        if (what == "lfo2") return juce::jlimit(0.0f, 1.0f, u.lfo2 * 0.5f + 0.5f);
        if (what == "arp") return u.arp;
        if (what == "delay") return u.delay;
        return value() > 0.5f ? (panel.proc.value(P_SYNC_ENABLE) > 0.5f ? 1.0f : 0.35f) : 0.0f;
    }
    bool needsRepaint() override { float v = std::round(level() * 24.0f); bool c = v != shown; shown = v; return c; }
    void paint(juce::Graphics &g) override
    {
        float lv = level();
        if (lv < 0.02f) return;
        float d = density(g);
        const auto &x = el();
        juce::Point<float> c(x.x - (float)getX(), x.y - (float)getY());
        auto &cache = panel.res.cache;
        art::drawCentred(g, cache.get("lglow" + juce::String(std::lround(4.0f * d)), [&] { return art::glow(4.0f * d, 0.6f); }), c.x, c.y, d, lv);
        art::drawCentred(g, cache.get("led1_" + juce::String(std::lround(3.6f * d)), [&] { return art::led(3.6f * d, true); }), c.x, c.y, d, lv);
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (param < 0 || hostMenu(e)) return;
        begin();
        setValue(value() > 0.5f ? 0.0f : 1.0f);
        end();
    }
    juce::String what;
};

/* a fader (the envelopes' SUSTAIN): its slot and scale are in the static picture, the cap moves */
class Slider : public Part
{
public:
    Slider(Panel &p, int e) : Part(p, e)
    {
        const auto &x = el();
        setBounds(juce::Rectangle<float>(x.x - 26.0f, x.y - 132.0f, 52.0f, 264.0f).getSmallestIntegerContainer());
        missing = false;
    }
    float capY() const { const auto &x = el(); return x.y + 115.0f - 230.0f * juce::jlimit(0.0f, 1.0f, value()) - (float)getY(); }
    void paint(juce::Graphics &g) override
    {
        /* a fader cap after eight years: not quite square on its stem (a little to one side, turned a hair), its top
         * edge rubbed bright where the fingers push it, the line's paint worn thin in the middle, a nick in a corner */
        juce::Random rnd((juce::int64)hashOf(el().id, el().x, el().y));
        const float off = (rnd.nextFloat() - 0.5f) * 2.4f, rot = (rnd.nextFloat() - 0.5f) * 0.035f, use = useOf(el().id);
        float cx = el().x - (float)getX() + off, fy = capY();
        const float cw = 22.0f, ch = 30.0f;
        juce::Graphics::ScopedSaveState st(g);
        g.addTransform(juce::AffineTransform::rotation(rot, cx, fy));
        g.setColour(Colour(0x6e000000));
        g.fillRoundedRectangle(cx - cw + 4.0f, fy - ch / 2 + 6.0f, cw * 2 + 2.0f, ch + 2.0f, 3.0f);
        g.setColour(Colour(0x40000000));
        g.fillRoundedRectangle(cx - cw + 7.0f, fy - ch / 2 + 10.0f, cw * 2 + 4.0f, ch + 4.0f, 5.0f);
        juce::ColourGradient body(Colour(48, 48, 52), cx, fy - ch / 2, Colour(14, 14, 16), cx, fy + ch / 2, false);
        body.addColour(0.12, Colour(36, 36, 39));
        g.setGradientFill(body);
        g.fillRoundedRectangle(cx - cw, fy - ch / 2, cw * 2, ch, 1.8f);
        /* its top face: a little brighter where rubbed (more on the used ones), grime in the corners */
        juce::ColourGradient topf(Colour(78, 78, 82).brighter(0.35f * use), cx - cw * 0.2f, fy - ch / 2, Colour(52, 52, 56), cx + cw, fy - ch / 2 + 4.0f, false);
        g.setGradientFill(topf);
        g.fillRect(cx - cw + 0.8f, fy - ch / 2, cw * 2 - 1.6f, 4.2f);
        g.setColour(Colour(0x30ffffff).withMultipliedAlpha(0.5f + use));
        g.drawLine(cx - cw + 2.0f, fy - ch / 2 + 0.6f, cx + cw - 2.0f, fy - ch / 2 + 0.6f, 0.7f);
        g.setColour(Colour(60, 60, 64));
        g.drawRoundedRectangle(cx - cw, fy - ch / 2, cw * 2, ch, 1.8f, 0.8f);
        /* the line: its paint worn where the finger lands */
        for (int k = 0; k < 12; k++) {
            float x0 = cx - cw + 3.0f + (cw * 2 - 6.0f) * (float)k / 12.0f, x1 = x0 + (cw * 2 - 6.0f) / 12.0f;
            float mid = 1.0f - std::abs(((x0 + x1) * 0.5f - cx) / cw);
            float a = 1.0f - use * 0.55f * mid * (0.6f + 0.4f * rnd.nextFloat());
            g.setColour(Colour(232, 232, 226).withAlpha(a));
            g.fillRect(x0, fy - 0.75f, x1 - x0 + 0.1f, 1.5f);
        }
        /* a nick in one corner, dust in the grooves along its sides */
        float nx = rnd.nextBool() ? cx + cw - 4.0f : cx - cw + 1.0f;
        g.setColour(Colour(0x40ffffff));
        g.fillRect(nx, fy + ch / 2 - 3.0f, 3.0f, 1.6f);
        g.setColour(Colour(0x22c8c4b8).withMultipliedAlpha(1.0f - use * 0.6f));
        g.drawLine(cx - cw + 0.6f, fy - ch / 2 + 5.0f, cx - cw + 0.6f, fy + ch / 2 - 2.0f, 0.8f);
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (hostMenu(e)) return;
        startV = value();
        begin();
        if (std::abs(e.position.y - capY()) > 18.0f) {   /* a click beside the cap: the cap comes there */
            setValue((el().y + 115.0f - (e.position.y + (float)getY())) / 230.0f);
            startV = value();
        }
    }
    void mouseDrag(const juce::MouseEvent &e) override
    {
        if (menuClick || e.mods.isPopupMenu()) return;
        setValue(startV - (float)e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 920.0f : 230.0f));
    }
    void mouseUp(const juce::MouseEvent &) override { if (!menuClick) end(); menuClick = false; }
    void mouseDoubleClick(const juce::MouseEvent &) override { begin(); setValue(mz_params[param].def); end(); }
    bool missing;
};

/* the pitch wheel (springs back) and the mod wheel */
class Wheel : public Part
{
public:
    Wheel(Panel &p, int e) : Part(p, e)
    {
        const auto &x = el();
        pitch = juce::String(x.id) == "pitchWheel";
        if (pitch) param = -1;
        setBounds(juce::Rectangle<float>(x.x - 20.0f, x.y - x.size, 40.0f, x.size * 2.0f).getSmallestIntegerContainer());
        label = pitch ? "PITCH" : "MOD";
    }
    float pos() const { return pitch ? panel.proc.bendShown.load() : juce::jmax(panel.proc.modWheelShown.load(), 0.0f); }
    bool needsRepaint() override { float v = pos(); bool c = std::abs(v - shown) > 0.002f; if (c) shown = v; return c; }
    void paint(juce::Graphics &g) override
    {
        auto b = getLocalBounds().toFloat();
        float wt = b.getY() + 1.0f, wb = b.getBottom() - 1.0f, wx = b.getCentreX();
        g.reduceClipRegion(b.reduced(2.0f, 3.0f).toNearestInt());
        /* the ribs scroll with the wheel; a cylinder: bright in the middle */
        float v = pitch ? pos() : pos() * 2.0f - 1.0f;
        float shift = v * 26.0f;
        const float ww = 14.0f;
        /* eight years of use (7.12.): the white plastic a little yellowed, every rib slightly different, grime in
         * the grooves (more towards the ends, where the thumb doesn't reach), the middle rubbed smooth and glossy */
        const float base = std::floor((shift + 1000.0f) / 5.0f);
        for (float yy = wt + 6.0f - 10.0f + std::fmod(shift + 1000.0f, 5.0f); yy < wb; yy += 5.0f) {
            float cy = (yy - (wt + wb) / 2) / ((wb - wt) / 2);
            int rib = (int)(base - std::floor((yy - wt) / 5.0f));
            juce::Random rr((juce::int64)(rib * 7919 + (pitch ? 13 : 29)));
            float var = (rr.nextFloat() - 0.5f) * 12.0f;
            float lv = 228.0f - 88.0f * std::pow(std::abs(cy), 1.5f) + var;
            float rub = std::exp(-cy * cy / 0.12f) * 10.0f;
            g.setColour(Colour::fromRGB((juce::uint8)juce::jlimit(0.0f, 255.0f, lv + rub), (juce::uint8)juce::jlimit(0.0f, 255.0f, lv - 2.0f + rub),
                                        (juce::uint8)juce::jlimit(0.0f, 255.0f, lv - 14.0f + rub * 0.6f)));
            g.fillRect(wx - ww, yy, ww * 2, 3.0f);
            float dirt = 0.35f + 0.65f * std::pow(std::abs(cy), 1.2f);
            float dv = (lv - 70.0f) * (1.0f - 0.35f * dirt);
            g.setColour(Colour::fromRGB((juce::uint8)juce::jlimit(0.0f, 255.0f, dv), (juce::uint8)juce::jlimit(0.0f, 255.0f, dv - 3.0f), (juce::uint8)juce::jlimit(0.0f, 255.0f, dv - 9.0f)));
            g.fillRect(wx - ww, yy + 3.0f, ww * 2, 1.0f);
            if (rr.nextFloat() < 0.25f) {   /* a fleck of dirt caught in the groove */
                g.setColour(Colour(0x5a1c1a16));
                g.fillRect(wx - ww + rr.nextFloat() * (ww * 2 - 3.0f), yy + 2.6f, 1.5f + rr.nextFloat() * 2.0f, 1.2f);
            }
        }
        /* a soft sheen down the rubbed middle */
        juce::ColourGradient gloss(Colour(0x00ffffff), wx - ww, 0, Colour(0x00ffffff), wx + ww, 0, false);
        gloss.addColour(0.35, Colour(0x1cffffff));
        g.setGradientFill(gloss);
        g.fillRect(wx - ww, (wt + wb) / 2 - (wb - wt) * 0.18f, ww * 2, (wb - wt) * 0.36f);
        /* the marker groove, where the wheel stands */
        float my = (wt + wb) / 2 - v * (wb - wt) * 0.38f;
        g.setColour(Colour(0xcc101012));
        g.fillRect(wx - ww, my - 1.5f, ww * 2, 3.0f);
        juce::ColourGradient sh(Colour(0x90000000), wx, wt, Colour(0x00000000), wx, wt + 40.0f, false);
        g.setGradientFill(sh);
        g.fillRect(wx - ww, wt, ww * 2, 40.0f);
        juce::ColourGradient sh2(Colour(0x00000000), wx, wb - 40.0f, Colour(0x90000000), wx, wb, false);
        g.setGradientFill(sh2);
        g.fillRect(wx - ww, wb - 40.0f, ww * 2, 40.0f);
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (!pitch && hostMenu(e)) return;
        startV = pitch ? 0.0f : value();
        if (pitch) panel.proc.pitchWheelHeld = true;
        else begin();
    }
    void mouseDrag(const juce::MouseEvent &e) override
    {
        float d = -(float)e.getDistanceFromDragStartY() / 220.0f;
        if (pitch) {
            panel.proc.pitchWheel = juce::jlimit(-1.0f, 1.0f, d * 2.0f);
        } else if (!menuClick) {
            setValue(startV + d);
            panel.proc.modWheelShown = value();
        }
        repaint();
    }
    void mouseUp(const juce::MouseEvent &) override
    {
        if (pitch) {
            panel.proc.pitchWheel = 0.0f;   /* (springs back) */
            panel.proc.pitchWheelHeld = false;
        } else if (!menuClick) end();
        menuClick = false;
        repaint();
    }
    bool pitch;
};

/* the SPLIT KEY display */
class KeyDisplay : public Part
{
public:
    KeyDisplay(Panel &p, int e) : Part(p, e)
    {
        const auto &x = el();
        setBounds(juce::Rectangle<float>(x.x - 32.0f, x.y - 14.0f, 64.0f, 28.0f).getSmallestIntegerContainer());
    }
    void paint(juce::Graphics &g) override
    {
        char t[16];
        mz_param_text(param, value(), t, 16);
        auto f = panel.res.fonts.displayFont(16.0f);
        auto c = getLocalBounds().toFloat().getCentre();
        textAt(g, c.x + 0.5f, c.y + 0.5f, t, f, art::CYAN.withAlpha(0.25f));
        textAt(g, c.x, c.y, t, f, art::CYAN);
    }
    void mouseDown(const juce::MouseEvent &e) override { if (hostMenu(e)) return; startV = value(); begin(); }
    void mouseDrag(const juce::MouseEvent &e) override
    {
        if (menuClick) return;
        setValue(std::round(startV - (float)e.getDistanceFromDragStartY() / 8.0f));
    }
    void mouseUp(const juce::MouseEvent &) override { if (!menuClick) end(); menuClick = false; }
    void mouseDoubleClick(const juce::MouseEvent &) override
    {
        /* the last key played becomes the split */
        int n = panel.proc.lastNote.load();
        if (n >= 0) { begin(); setValue((float)n); end(); }
    }
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) override
    {
        begin();
        setValue(value() + ((float) swtd::wheelSteps(this, w)));
        end();
    }
};

/* the voices' places in the stereo picture: eight LEDs from L to R */
class Spread : public Part
{
public:
    Spread(Panel &p, int e) : Part(p, e)
    {
        const auto &x = el();
        setBounds(juce::Rectangle<float>(x.x - 50.0f, x.y - 10.0f, 100.0f, 20.0f).getSmallestIntegerContainer());
        setInterceptsMouseClicks(false, false);
        label = "SPREAD";
    }
    bool needsRepaint() override
    {
        auto u = panel.proc.getUi();
        float s = 0;
        for (int i = 0; i < MZ_NPOLY; i++) s += std::round(u.voiceLevel[i] * 12.0f) * (float)(i + 1);
        bool c = s != shown;
        shown = s;
        return c;
    }
    void paint(juce::Graphics &g) override
    {
        float d = density(g);
        auto u = panel.proc.getUi();
        auto &cache = panel.res.cache;
        float cy = el().y - (float)getY();
        int n = u.poly > 0 ? u.poly : 1;
        for (int i = 0; i < n; i++) {
            float lv = juce::jlimit(0.0f, 1.0f, u.voiceLevel[i] * 1.5f);
            if (lv < 0.03f) continue;
            /* the LED for a voice's place (8 places; POLY 4 uses every other one, para the middle) */
            float pan = u.poly > 0 ? u.voicePan[i] * juce::jmax(0.15f, panel.proc.value(P_WIDE)) : 0.0f;
            float x = el().x - (float)getX() + juce::jlimit(-42.0f, 42.0f, pan * 42.0f);
            art::drawCentred(g, cache.get("sglow" + juce::String(std::lround(2.5f * d)), [&] { return art::glow(2.5f * d, 0.5f); }), x, cy, d, lv);
            art::drawCentred(g, cache.get("sled" + juce::String(std::lround(3.0f * d)), [&] { return art::led(3.0f * d, true); }), x, cy, d, lv);
        }
    }
};

/* a jack: its nut is in the static picture; here the cables start and end */
class Jack : public Part
{
public:
    Jack(Panel &p, int e) : Part(p, e)
    {
        const auto &x = el();
        setBounds(juce::Rectangle<float>(x.size * 2.6f, x.size * 2.6f).withCentre({ x.x, x.y }).getSmallestIntegerContainer());
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
        label = juce::String(x.label).isNotEmpty() ? juce::String(x.label) : juce::String("MULT");
    }
    bool needsRepaint() override { float v = panel.dragFrom >= 0 ? 1.0f : 0.0f; bool c = v != shown; shown = v; return c; }
    void paint(juce::Graphics &g) override
    {
        /* while a cable is carried: the jacks it can go to, ringed */
        if (panel.dragFrom < 0 || panel.dragFrom == jack) return;
        auto c = getLocalBounds().toFloat().getCentre();
        bool over = panel.nodeAt(panel.dragAt) == jack;
        g.setColour(art::CYAN.withAlpha(over ? 0.95f : 0.25f));
        g.drawEllipse(juce::Rectangle<float>(el().size * 2.3f, el().size * 2.3f).withCentre(c), over ? 1.6f : 0.9f);
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (e.mods.isPopupMenu()) {
            juce::PopupMenu m;
            m.addItem(1, "Remove its cables");
            juce::Component::SafePointer<Jack> sp(this);
            m.showMenuAsync(juce::PopupMenu::Options(), [sp](int r) { if (sp && r == 1) sp->panel.proc.removeCablesAt(sp->jack); });
            return;
        }
        panel.cableDown(jack, e);
    }
    void mouseDrag(const juce::MouseEvent &e) override { panel.cableDrag(e); }
    void mouseUp(const juce::MouseEvent &e) override { panel.cableUp(e); }
};

/* a splitter: a chrome rosette with seven jacks, anywhere on the panel (drag it by its rim; right-click: remove) */
class HubComp : public juce::Component
{
public:
    HubComp(Panel &p, int hubId) : panel(p), id(hubId)
    {
        setSize((int)(HUB_R * 2.4f), (int)(HUB_R * 2.4f));
        setTitle("SPLITTER");
    }
    MzProcessor::Hub *hub()
    {
        for (auto &h : panel.proc.hubs)
            if (h.id == id) return &h;
        return nullptr;
    }
    void place()
    {
        if (auto *h = hub()) setCentrePosition((int)std::lround(h->x), (int)std::lround(h->y));
    }
    juce::Point<float> centre() const { return getLocalBounds().toFloat().getCentre(); }
    int jackAt(juce::Point<float> p) const
    {
        for (int k = 0; k < MZ_HUBJACKS; k++)
            if (p.getDistanceFrom(centre() + hubJackOffset(k)) < 10.0f) return k;
        return -1;
    }
    bool hitTest(int x, int y) override { return centre().getDistanceFrom({ (float)x, (float)y }) < HUB_R * 0.98f; }
    void paint(juce::Graphics &g) override
    {
        float d = juce::jlimit(0.25f, 8.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
        auto c = centre();
        auto &cache = panel.res.cache;
        g.setColour(Colour(0x50000000));
        g.fillEllipse(juce::Rectangle<float>(HUB_R * 2.0f, HUB_R * 2.0f).withCentre(c + juce::Point<float>(5.0f, 8.0f)));
        const float dim = (hub() == nullptr || hub()->on) ? 1.0f : 0.5f;   /* switched off, the rosette goes dim */
        art::drawCentred(g, cache.get("hub" + juce::String(std::lround(HUB_R * d)), [&] { return art::hub(HUB_R * d, d); }), c.x, c.y, d, dim);
        for (int k = 0; k < MZ_HUBJACKS; k++) {
            auto p = c + hubJackOffset(k);
            art::drawCentred(g, cache.get("hjack" + juce::String(std::lround(8.5f * d)) + "_" + juce::String(k), [&] { return art::jack(8.5f * d, 700u + (juce::uint32)k); }), p.x, p.y, d, dim);
        }
        /* its on/off button */
        bool on = hub() == nullptr || hub()->on;
        auto bp = c + hubButtonOffset();
        if (on) art::drawCentred(g, cache.get("glow" + juce::String(std::lround(5.0f * d)), [&] { return art::glow(5.0f * d, 0.45f); }), bp.x, bp.y, d);
        art::drawCentred(g, cache.get(juce::String(on ? "hbon" : "hboff") + juce::String(std::lround(4.2f * d)), [&] { return art::led(4.2f * d, on); }), bp.x, bp.y, d);
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (e.mods.isPopupMenu()) {
            juce::PopupMenu m;
            m.addItem(1, "Remove this splitter");
            juce::Component::SafePointer<HubComp> sp(this);
            int hid = id;
            m.showMenuAsync(juce::PopupMenu::Options(), [sp, hid](int r) {
                if (sp && r == 1) {
                    auto &pn = sp->panel;
                    pn.proc.removeHub(hid);
                    juce::MessageManager::callAsync([sp] { if (sp) sp->panel.syncHubs(); });
                }
            });
            return;
        }
        if (e.position.getDistanceFrom(centre() + hubButtonOffset()) < 7.0f) {   /* the on/off button */
            panel.proc.toggleHub(id);
            ++panel.proc.patchVersion;
            repaint();
            return;
        }
        int k = jackAt(e.position);
        jackDown = k;
        if (k >= 0) {
            panel.cableDown(mz_hub_node(id, k), e);
            return;
        }
        if (auto *h = hub()) start = { h->x, h->y };
    }
    void mouseDrag(const juce::MouseEvent &e) override
    {
        if (jackDown >= 0) { panel.cableDrag(e); return; }
        if (e.mods.isPopupMenu()) return;
        if (auto *h = hub()) {
            h->x = juce::jlimit(mz_layout::PLATE_X0 + HUB_R, mz_layout::PLATE_X1 - HUB_R, start.x + (float)e.getDistanceFromDragStartX());
            h->y = juce::jlimit(mz_layout::PLATE_Y0 + HUB_R, mz_layout::PLATE_Y1 - HUB_R, start.y + (float)e.getDistanceFromDragStartY());
            place();
            ++panel.proc.patchVersion;   /* (the cables follow) */
        }
    }
    void mouseUp(const juce::MouseEvent &e) override
    {
        if (jackDown >= 0) panel.cableUp(e);
        jackDown = -1;
    }
    Panel &panel;
    int id;
    int jackDown = -1;
    juce::Point<float> start;
};

/* the cables, above everything (they take no clicks: the jacks do) */
class CableLayer : public juce::Component
{
public:
    explicit CableLayer(Panel &p) : panel(p) { setInterceptsMouseClicks(false, false); }
    void paint(juce::Graphics &g) override
    {
        bool shown = panel.proc.cablesShown.load();
        for (auto &k : panel.proc.cables) {
            auto a = panel.nodePos(k.a), b = panel.nodePos(k.b);
            float sag = juce::jlimit(12.0f, 120.0f, 10.0f + a.getDistanceFrom(b) * 0.15f);   /* long cables hang, not too far (7.12.) */
            art::cable(g, a, b, art::cableColour(k.colour), sag, shown);
        }
        if (panel.dragFrom >= 0) {
            auto a = panel.nodePos(panel.dragFrom), b = panel.dragAt;
            art::cable(g, a, b, art::cableColour(panel.dragColour), juce::jlimit(10.0f, 70.0f, a.getDistanceFrom(b) * 0.18f), true);
        }
    }
    Panel &panel;
};

/* the header: CABLES, STUDIO VIEW, + SPLITTER, the preset's name (a click: the list), < >, SAVE, FOLDER */
class Header : public juce::Component
{
public:
    explicit Header(Panel &p) : panel(p)
    {
        setBounds(juce::Rectangle<float>(PLATE_X0, HEADER_Y, PLATE_X1 - PLATE_X0 - 40.0f, 28.0f).getSmallestIntegerContainer());
    }
    float px1() const { return PLATE_X1 - PLATE_X0; }
    juce::Rectangle<float> cablesR() const { return { 0, 0, 92, 28 }; }
    juce::Rectangle<float> studioR() const { return { 104, 0, 120, 28 }; }
    juce::Rectangle<float> splitR() const { return { 240, 0, 120, 28 }; }
    juce::Rectangle<float> displayR() const { return { px1() - 560.0f, 0, 330, 28 }; }
    juce::Rectangle<float> btnR(int i) const
    {
        float x = px1() - 560.0f + 340.0f;
        const float ws[4] = { 30, 30, 44, 56 };
        for (int k = 0; k < i; k++) x += ws[k] + 6.0f;
        return { x, 0, ws[i], 28 };
    }
    void paint(juce::Graphics &g) override
    {
        auto &f = panel.res.fonts;
        auto lf = f.labelFont(10.0f * PRINT);
        auto &pr = panel.proc;
        bool cab = pr.cablesShown.load(), st = pr.studioView.load();
        textAt(g, 30.0f, 14.0f, "CABLES", lf, art::TXT);
        auto sw = juce::Rectangle<float>(58, 6, 32, 16);
        g.setColour(cab ? Colour(10, 60, 64) : Colour(30, 31, 33));
        g.fillRoundedRectangle(sw, 8.0f);
        g.setColour(cab ? art::CYAN : Colour(90, 92, 96));
        g.drawRoundedRectangle(sw, 8.0f, 1.0f);
        g.fillEllipse(cab ? 76.0f : 60.0f, 8.0f, 12.0f, 12.0f);
        auto sr = studioR();
        g.setColour(st ? Colour(10, 60, 64) : Colour(0x00000000));
        g.fillRoundedRectangle(sr.reduced(2.0f, 1.0f), 3.0f);
        if (st) { g.setColour(art::CYAN); g.drawRoundedRectangle(sr.reduced(2.0f, 1.0f), 3.0f, 1.0f); }
        textAt(g, sr.getCentreX(), 14.0f, "STUDIO VIEW", lf, st ? art::CYAN : Colour(150, 152, 156));
        /* + SPLITTER (a rosette's picture beside it) */
        auto spr = splitR();
        g.setColour(Colour(34, 34, 37));
        g.fillRoundedRectangle(spr, 3.0f);
        g.setColour(st ? Colour(70, 72, 76) : art::CYAN);
        g.drawRoundedRectangle(spr, 3.0f, 1.0f);
        g.setColour(Colour(200, 200, 200).withAlpha(st ? 0.4f : 1.0f));
        float mcx = spr.getX() + 18.0f, mcy = 14.0f;
        for (int k = 0; k < 6; k++) {
            float a = (float)k * juce::MathConstants<float>::twoPi / 6.0f;
            g.fillEllipse(mcx + 6.3f * std::cos(a) - 2.4f, mcy + 6.3f * std::sin(a) - 2.4f, 4.8f, 4.8f);
        }
        g.fillEllipse(mcx - 2.4f, mcy - 2.4f, 4.8f, 4.8f);
        textAt(g, spr.getX() + 70.0f, 14.0f, "+ SPLITTER", lf, st ? Colour(90, 92, 96) : art::CYAN);
        /* the preset */
        auto dr = displayR();
        g.setColour(Colour(6, 14, 16));
        g.fillRoundedRectangle(dr, 3.0f);
        g.setColour(Colour(70, 72, 76));
        g.drawRoundedRectangle(dr, 3.0f, 1.0f);
        int cur = pr.currentPatch();
        juce::String name = (cur < mz_npresets ? juce::String(cur + 1).paddedLeft('0', 2) : juce::String("U") + juce::String(cur - mz_npresets + 1)) + "  " + pr.getProgramName(cur);
        g.setColour(art::CYAN);
        g.setFont(f.displayFont(14.0f));
        g.drawText(name, dr.withTrimmedLeft(12.0f).withTrimmedRight(28.0f), juce::Justification::centredLeft, true);
        float tx = dr.getX() + 312.0f, ty = 14.0f;
        juce::Path tri;
        tri.addTriangle(tx - 5, ty - 3, tx + 5, ty - 3, tx, ty + 3);
        g.fillPath(tri);
        for (int i = 0; i < 4; i++) {
            auto b = btnR(i);
            g.setColour(Colour(34, 34, 37));
            g.fillRoundedRectangle(b, 3.0f);
            g.setColour(Colour(80, 80, 85));
            g.drawRoundedRectangle(b, 3.0f, 1.0f);
            g.setColour(art::TXT);
            auto c = b.getCentre();
            if (i < 2) {
                juce::Path p;
                if (i == 0) p.addTriangle(c.x - 4, c.y, c.x + 4, c.y - 5, c.x + 4, c.y + 5);
                else p.addTriangle(c.x + 4, c.y, c.x - 4, c.y - 5, c.x - 4, c.y + 5);
                g.fillPath(p);
            } else
                textAt(g, c.x, c.y, i == 2 ? "SAVE" : "FOLDER", lf, art::TXT);
        }
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        auto p = e.position;
        auto &pr = panel.proc;
        if (cablesR().contains(p)) { pr.cablesShown = !pr.cablesShown.load(); panel.repaint(); return; }
        if (studioR().contains(p)) { if (panel.onStudio) panel.onStudio(); return; }
        if (splitR().contains(p)) { if (!pr.studioView.load()) panel.addSplitter(); return; }
        if (displayR().contains(p)) { presetMenu(); return; }
        if (btnR(0).contains(p) || btnR(1).contains(p)) {
            int n = pr.numPatches(), d = btnR(0).contains(p) ? -1 : 1;
            pr.loadPatch((pr.currentPatch() + d + n) % n);
            panel.repaint();
            return;
        }
        if (btnR(2).contains(p)) { save(); return; }
        if (btnR(3).contains(p)) { folder(); return; }
    }
    void presetMenu()
    {
        auto &pr = panel.proc;
        juce::PopupMenu m, user, sig;
        /* SIGNATURE first (a folder of its own), then the rest (INIT) */
        for (int i = 0; i < mz_npresets; i++)
            if (juce::String(mz_preset_folder(i)) == "SIGNATURE")
                sig.addItem(i + 1, juce::String(i + 1).paddedLeft('0', 2) + "  " + mz_presets[i].name, true, pr.currentPatch() == i);
        m.addSubMenu("SIGNATURE", sig, true, nullptr, pr.currentPatch() < mz_npresets && juce::String(mz_preset_folder(pr.currentPatch())) == "SIGNATURE");
        for (int i = 0; i < mz_npresets; i++)
            if (juce::String(mz_preset_folder(i)).isEmpty())
                m.addItem(i + 1, juce::String(i + 1).paddedLeft('0', 2) + "  " + mz_presets[i].name, true, pr.currentPatch() == i);
        std::vector<juce::String> cats;   /* every subfolder of the preset folder its own category */
        for (auto &u : pr.userPresets) cats.push_back(swtd::presets::categoryOf(u.file, MzProcessor::presetFolder()));
        swtd::presets::addGrouped(user, cats, pr.currentPatch() - mz_npresets, [&](juce::PopupMenu &t, int u) {
            t.addItem(mz_npresets + u + 1, pr.getProgramName(mz_npresets + u), true, pr.currentPatch() == mz_npresets + u);
        });
        if (pr.numPatches() > mz_npresets) m.addSubMenu("Your presets", user);
        juce::Component::SafePointer<Header> sp(this);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(displayR().toNearestInt())),
                        [sp](int r) {
                            if (sp && r > 0) {
                                sp->panel.proc.loadPatch(r - 1);
                                sp->panel.repaint();
                            }
                        });
    }
    void save()
    {
        auto *ed = findParentComponentOfClass<juce::AudioProcessorEditor>();
        if (!ed) return;
        auto *w = new juce::AlertWindow("SAVE", "A name for your sound (it goes to Documents / MATRATZE / Presets):", juce::MessageBoxIconType::NoIcon);
        w->addTextEditor("name", panel.proc.getProgramName(panel.proc.currentPatch()), "Name");
        w->addButton("Save", 1, juce::KeyPress(juce::KeyPress::returnKey));
        w->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
        pfio::addButtons(*w);
        ed->addAndMakeVisible(w);
        w->setCentrePosition(ed->getLocalBounds().getCentre());
        juce::Component::SafePointer<Header> sp(this);
        w->enterModalState(true, juce::ModalCallbackFunction::create([sp, w](int r) {
                               if (!sp) return;
                               auto &pr = sp->panel.proc;
                               if (pfio::handle(r, *sp, MzProcessor::presetFolder(), ".mzp", "preset", [sp] { if (sp) { sp->panel.proc.loadUserPresets(); sp->repaint(); } }))
                                   return;
                               if (r == 1) pr.savePreset(w->getTextEditorContents("name"));
                               sp->repaint();
                           }),
                           true);
    }
    void folder()
    {
        juce::PopupMenu m;
        m.addItem(1, "Open the presets folder");
        m.addItem(2, "Import presets (.mzp or .zip)...");
        {   /* VCM: each voice its own small, fixed character, as on an instrument built from voice cards */
            juce::PopupMenu vm;
            const float vcur = panel.proc.apvts.getRawParameterValue("vcm")->load();
            for (int k = 0; k <= 4; k++)
                vm.addItem(900100 + k, k == 0 ? juce::String("OFF") : juce::String(k * 25) + " %", true, std::abs(vcur - (float)(k * 25)) < 12.5f);
            m.addSeparator();
            m.addSubMenu("VCM (each voice its own character)", vm);
        }
        juce::Component::SafePointer<Header> sp(this);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this), [sp](int r) {
            if (!sp) return;
            if (r >= 900100 && r <= 900104) {
                if (auto *vp = sp->panel.proc.apvts.getParameter("vcm")) vp->setValueNotifyingHost(vp->convertTo0to1((float)((r - 900100) * 25)));
                return;
            }
            if (r == 1) pfio::open(MzProcessor::presetFolder());
            if (r == 2)
                pfio::choose(*sp, MzProcessor::presetFolder(), ".mzp", "preset", [sp] { if (sp) { sp->panel.proc.loadUserPresets(); sp->repaint(); } });
        });
    }
    Panel &panel;
};

/* STUDIO VIEW: a fader for every parameter, grouped as on the panel (nothing behind a menu or SHIFT) */
class StudioView : public juce::Component
{
public:
    struct Group { const char *name; std::vector<const char *> ids; };
    class Fader : public juce::Component
    {
    public:
        Fader(StudioView &s, int p) : sv(s), param(p) { setTitle(mz_params[p].name); }
        float value() const { return sv.panel.proc.value(param); }
        void paint(juce::Graphics &g) override
        {
            auto b = getLocalBounds().toFloat();
            auto &f = sv.panel.res.fonts;
            const auto &i = mz_params[param];
            juce::String name(i.name);
            name = name.replace("FILTER EG ", "").replace("AMP EG ", "").replace("DELAY ", "").replace("OSC ", "").replace(" OCTAVE", " OCT")
                       .replace(" WAVEFORM", " WAVE").replace(" FREQUENCY", " FREQ").replace("OSCILLATOR ", "OSC ")
                       .replace("RESONANCE ", "RES ").replace("ENVELOPE AMT", "ENV AMT").replace("ATTENUATOR ", "ATT ").replace("KB TRACKING", "KB TRACK")
                       .replace("PULSE WIDTH AMT", "PW AMT").replace("PITCH MOD ASSIGN", "PITCH ASSIGN").replace("PARAPHONIC UNISON", "PARA UNISON");
            g.setColour(art::TXT);
            g.setFont(f.labelFont(8.6f * PRINT));
            g.drawFittedText(name, juce::Rectangle<int>(3, 0, getWidth() - 6, 26), juce::Justification::centred, 2, 0.85f);   /* a gap to the next fader's name */
            auto slot = juce::Rectangle<float>(b.getCentreX() - 3.0f, 32.0f, 6.0f, b.getHeight() - 66.0f);
            g.setColour(Colour(8, 8, 9));
            g.fillRoundedRectangle(slot, 2.0f);
            int steps = mz_param_steps(param);
            for (int k = 0; k <= 10; k++) {
                float y = slot.getY() + slot.getHeight() * (float)k / 10.0f;
                g.setColour(art::LINE.withAlpha(0.5f));
                g.drawHorizontalLine((int)y, b.getCentreX() - 12.0f, b.getCentreX() - 6.0f);
                g.drawHorizontalLine((int)y, b.getCentreX() + 6.0f, b.getCentreX() + 12.0f);
            }
            float v = norm(param, value());
            float fy = slot.getBottom() - slot.getHeight() * v;
            auto cap = juce::Rectangle<float>(b.getCentreX() - 13.0f, fy - 8.0f, 26.0f, 16.0f);
            g.setColour(Colour(0x60000000));
            g.fillRect(cap.translated(2.0f, 3.0f));
            juce::ColourGradient cg(Colour(54, 54, 58), cap.getX(), cap.getY(), Colour(18, 18, 20), cap.getX(), cap.getBottom(), false);
            g.setGradientFill(cg);
            g.fillRoundedRectangle(cap, 1.5f);
            g.setColour(steps > 0 && steps <= 6 ? art::CYAN : Colour(225, 225, 225));
            g.fillRect(cap.getX() + 3.0f, fy - 0.75f, cap.getWidth() - 6.0f, 1.5f);
            char t[40];
            mz_param_text(param, value(), t, 40);
            g.setColour(art::CYAN);
            g.setFont(f.displayFont(9.5f));
            g.drawFittedText(t, juce::Rectangle<int>(-4, getHeight() - 28, getWidth() + 8, 26), juce::Justification::centred, 2, 0.7f);
        }
        void mouseDown(const juce::MouseEvent &e) override
        {
            if (e.mods.isPopupMenu()) { sv.panel.showHostMenu(param); return; }
            start = value();
            swtd::gestureBegin(sv.panel.proc.param(param));
        }
        void mouseDrag(const juce::MouseEvent &e) override
        {
            if (e.mods.isPopupMenu()) return;
            const auto &i = mz_params[param];
            float h = (float)getHeight() - 66.0f;
            float v = start - (float)e.getDistanceFromDragStartY() / (h * (e.mods.isShiftDown() ? 4.0f : 1.0f)) * (i.hi - i.lo);
            if (mz_param_steps(param) > 0) v = std::round(v);
            sv.panel.proc.setValue(param, v);
        }
        void mouseUp(const juce::MouseEvent &e) override { if (!e.mods.isPopupMenu()) swtd::gestureEnd(sv.panel.proc.param(param)); }
        void mouseDoubleClick(const juce::MouseEvent &) override { sv.panel.proc.setValue(param, mz_params[param].def); }
        void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) override
        {
            const auto &i = mz_params[param];
            float step = mz_param_steps(param) > 0 ? ((float) swtd::wheelSteps(this, w)) : w.deltaY * 0.1f * (i.hi - i.lo);
            sv.panel.proc.setValue(param, value() + step);
        }
        StudioView &sv;
        int param;
        float start = 0, drawn = -1e9f;
    };

    explicit StudioView(Panel &p) : panel(p)
    {
        setBounds(juce::Rectangle<float>(PLATE_X0, PLATE_Y0, PLATE_X1 - PLATE_X0, PLATE_Y1 - PLATE_Y0).getSmallestIntegerContainer());
        rows = {
            { { "OSCILLATORS", { "osc1Oct", "osc1Wave", "osc2Oct", "osc2Wave", "osc2Freq", "osc3Oct", "osc3Wave", "osc3Freq", "osc4Oct", "osc4Wave", "osc4Freq", "syncEnable", "sync2", "sync3", "sync4" } },
              { "MIXER", { "mixNoise", "mix1", "mix2", "mix3", "mix4" } },
              { "FILTERS", { "cutoff", "res1", "res2", "filterMode", "spacing", "envAmt", "kbTrack" } } },
            { { "FILTER EG", { "eg1Attack", "eg1Decay", "eg1Sustain", "eg1Release" } },
              { "AMP EG", { "eg2Attack", "eg2Decay", "eg2Sustain", "eg2Release" } },
              { "MODULATION", { "lfoRate", "lfoWave", "pitchAmt", "cutoffAmt", "pwAmt", "pitchAssign" } },
              { "STEREO DELAY", { "dlyTime", "dlySpacing", "dlyFeedback", "dlyMix", "dlySync", "dlyPingPong", "dlyBright", "dlySyncBend" } },
              { "OUTPUT", { "volume", "vcaMode", "multiTrig" } } },
            { { "ARP / SEQ", { "arpRate", "arpMode", "arpDir", "arpOct", "seqNum", "play", "hold" } },
              { "PERFORMANCE", { "glide", "voiceMode", "wide", "split", "splitKey", "splitOct", "splitLevel", "modWheel" } },
              { "UTILITIES", { "att1", "att2", "att3", "lfo2Rate" } },
              { "SETTINGS", { "paraUnison", "roundRobin", "bendRange", "kbOctave", "velocity", "drift" } } },
        };
        float rowH = (float)getHeight() / 3.0f;
        for (size_t r = 0; r < rows.size(); r++) {
            float x = 16.0f;
            for (auto &gr : rows[r]) {
                float gx = x;
                for (auto *id : gr.ids) {
                    int pi = p.proc.paramIndex(id);
                    if (pi < 0) continue;
                    auto f = std::make_unique<Fader>(*this, pi);
                    f->setBounds((int)x, (int)(rowH * (float)r + 30.0f), 46, (int)(rowH - 44.0f));
                    addAndMakeVisible(*f);
                    faders.push_back(std::move(f));
                    x += 48.0f;
                }
                frames.push_back({ gr.name, juce::Rectangle<float>(gx - 6.0f, rowH * (float)r + 8.0f, x - gx + 10.0f, rowH - 16.0f) });
                x += 20.0f;
            }
        }
    }
    void paint(juce::Graphics &g) override
    {
        auto &res = panel.res;
        auto b = getLocalBounds().toFloat();
        /* the plate itself (its texture), a little darker: a studio's desk */
        auto src = juce::Rectangle<float>(PLATE_X0, PLATE_Y0, b.getWidth(), b.getHeight());
        float sc = (float)res.plate.getWidth() / W;
        g.setOpacity(1.0f);
        g.drawImage(res.plate.getClippedImage((src * sc).toNearestInt()), b);
        g.setColour(Colour(0x40000000));
        g.fillRect(b);
        for (auto &f : frames) {
            g.setColour(art::LINE);
            g.drawRoundedRectangle(f.second, 3.0f, 1.2f);
            textAt(g, f.second.getCentreX(), f.second.getY() + 12.0f, f.first, res.fonts.headingFont(11.5f * PRINT), art::TXT);
        }
        /* the hints: in the free space right of the last row's sections, never over a fader */
        float left = b.getX();
        for (auto &f : frames)
            if (f.second.getBottom() > b.getBottom() - 120.0f) left = juce::jmax(left, f.second.getRight());
        float hx = (left + b.getRight()) * 0.5f, hw = b.getRight() - left - 24.0f;
        auto hf = res.fonts.labelFont(10.0f * PRINT);
        const char *hints[3] = { "STUDIO VIEW: every control as a fader.", "The cables stay as they are; back to the panel to patch.",
                                 "Right-click a fader: MIDI learn. Double-click: its default." };
        for (int k = 0; k < 3; k++) textAt(g, hx, b.getBottom() - 70.0f + 18.0f * (float)k, hints[k], hf, Colour(150, 152, 156), hw);
    }
    void poll()
    {
        for (auto &f : faders) {
            float v = f->value();
            if (v != f->drawn) { f->drawn = v; f->repaint(); }
        }
    }
    Panel &panel;
    std::vector<std::vector<Group>> rows;
    std::vector<std::unique_ptr<Fader>> faders;
    std::vector<std::pair<juce::String, juce::Rectangle<float>>> frames;
};

/* ----------------------------------------------------------------------------------------------- the panel --- */
Panel::Panel(MzProcessor &p, UiResources &r) : proc(p), res(r)
{
    setBounds(0, 0, (int)W, (int)H);
    setOpaque(true);
    for (int i = 0; i < (int)(sizeof(elements) / sizeof(elements[0])); i++) {
        const auto &e = elements[i];
        std::unique_ptr<Part> part;
        switch (e.kind) {
        case KNOB: case KNOB_BIP: part = std::make_unique<Knob>(*this, i, e.size, 'k'); break;
        case KNOB_CUT: part = std::make_unique<Knob>(*this, i, e.size, 'c'); break;
        case SELECTOR: case SELECTOR_VOICES: part = std::make_unique<Selector>(*this, i); break;
        case TOGGLE: case TOGGLE_H: case TOGGLE_OCT: case PARA_BOX: part = std::make_unique<Toggle>(*this, i); break;
        case BUTTON: case BUTTON_PERF: part = std::make_unique<Button>(*this, i); break;
        case LED: part = std::make_unique<Led>(*this, i); break;
        case SLIDER: part = std::make_unique<Slider>(*this, i); break;
        case WHEEL: part = std::make_unique<Wheel>(*this, i); break;
        case KEY_DISPLAY: part = std::make_unique<KeyDisplay>(*this, i); break;
        case SPREAD: part = std::make_unique<Spread>(*this, i); break;
        case JACK_IN: case JACK_OUT: part = std::make_unique<Jack>(*this, i); break;
        default: break;
        }
        if (part) {
            addAndMakeVisible(*part);
            parts.push_back(std::move(part));
        }
    }
    auto hd = std::make_unique<Header>(*this);
    header = hd.get();
    addAndMakeVisible(*hd);
    hubComps.push_back(std::move(hd));
    auto sv = std::make_unique<StudioView>(*this);
    studio = sv.get();
    addChildComponent(*sv);
    hubComps.push_back(std::move(sv));
    cableLayer = std::make_unique<CableLayer>(*this);
    cableLayer->setBounds(getLocalBounds());
    addAndMakeVisible(*cableLayer);
    if (proc.value(P_VOICE_MODE) < 3.0f) paraShown = std::round(proc.value(P_VOICE_MODE));
    syncHubs();
    setStudio(proc.studioView.load());
    startTimerHz(30);
}

Panel::~Panel() { stopTimer(); }

void Panel::setStudio(bool on)
{
    proc.studioView = on;
    studio->setVisible(on);
    for (auto &c : hubComps)
        if (dynamic_cast<HubComp *>(c.get())) c->setVisible(!on);
    cableLayer->setVisible(!on);
    if (on) studio->toFront(false);
    header->toFront(false);
    repaint();
}

void Panel::syncHubs()
{
    /* a component per splitter (made, moved, removed as the patch has them) */
    for (auto it = hubComps.begin(); it != hubComps.end();) {
        auto *h = dynamic_cast<HubComp *>(it->get());
        if (h && h->hub() == nullptr) it = hubComps.erase(it);
        else ++it;
    }
    for (auto &h : proc.hubs) {
        bool have = false;
        for (auto &c : hubComps)
            if (auto *hc = dynamic_cast<HubComp *>(c.get()))
                if (hc->id == h.id) { hc->place(); have = true; }
        if (!have) {
            auto hc = std::make_unique<HubComp>(*this, h.id);
            addAndMakeVisible(*hc);
            hc->place();
            hc->setVisible(!proc.studioView.load());
            hubComps.push_back(std::move(hc));
        }
    }
    if (cableLayer) cableLayer->toFront(false);
    if (header) header->toFront(false);
    if (studio && proc.studioView.load()) studio->toFront(false);
}

void Panel::addSplitter()
{
    /* a new splitter in a free spot: left of the name on the PERFORMANCE module, then right of it (clear of the logo and the frame), then a little off the ones there */
    static const float spots[][2] = { { 980.0f, 689.0f }, { 1496.0f, 689.0f } };
    float x = 0, y = 0;
    bool found = false;
    for (auto &sp : spots) {
        bool taken = false;
        for (auto &h : proc.hubs) taken |= std::abs(h.x - sp[0]) < 30.0f && std::abs(h.y - sp[1]) < 30.0f;
        if (!taken) { x = sp[0]; y = sp[1]; found = true; break; }
    }
    if (!found) {
        int k = (int)proc.hubs.size() - 2;
        x = 967.0f + 24.0f * (float)(k % 8);
        y = 689.0f + 18.0f * (float)(k % 8);
    }
    if (proc.addHub(x, y) >= 0) syncHubs();
}

juce::Point<float> Panel::nodePos(int node) const
{
    if (node >= MZ_NJACK) {
        int h = (node - MZ_NJACK) / MZ_HUBJACKS, k = (node - MZ_NJACK) % MZ_HUBJACKS;
        for (auto &hb : proc.hubs)
            if (hb.id == h) return juce::Point<float>(hb.x, hb.y) + hubJackOffset(k);
        return {};
    }
    for (auto &e : elements)
        if ((e.kind == JACK_IN || e.kind == JACK_OUT) && mz_jack_find(e.id) == node) return { e.x, e.y };
    return {};
}

int Panel::nodeAt(juce::Point<float> p, int except) const
{
    for (auto &hb : proc.hubs)
        for (int k = 0; k < MZ_HUBJACKS; k++) {
            int n = mz_hub_node(hb.id, k);
            if (n != except && p.getDistanceFrom(juce::Point<float>(hb.x, hb.y) + hubJackOffset(k)) < 11.0f) return n;
        }
    for (auto &e : elements)
        if ((e.kind == JACK_IN || e.kind == JACK_OUT) && p.getDistanceFrom({ e.x, e.y }) < 13.0f) {
            int n = mz_jack_find(e.id);
            if (n != except) return n;
        }
    return -1;
}

void Panel::cableDown(int node, const juce::MouseEvent &e)
{
    /* a cable in this jack: picked up by its plug (Shift: a new cable from here, the old one stays) */
    int found = -1;
    for (int i = (int)proc.cables.size() - 1; i >= 0; i--)
        if (proc.cables[(size_t)i].a == node || proc.cables[(size_t)i].b == node) { found = i; break; }
    if (found >= 0 && !e.mods.isShiftDown()) {
        auto k = proc.cables[(size_t)found];
        proc.cables.erase(proc.cables.begin() + found);
        proc.patchChanged();
        dragFrom = k.a == node ? k.b : k.a;
        dragColour = k.colour;
    } else {
        dragFrom = node;
        dragColour = nextColour;
    }
    dragAt = e.getEventRelativeTo(this).position;
    cableLayer->repaint();
}
void Panel::cableDrag(const juce::MouseEvent &e)
{
    if (dragFrom < 0) return;
    dragAt = e.getEventRelativeTo(this).position;
    cableLayer->repaint();
}
void Panel::cableUp(const juce::MouseEvent &e)
{
    if (dragFrom < 0) return;
    auto p = e.getEventRelativeTo(this).position;
    int to = nodeAt(p, dragFrom);
    if (to >= 0) {
        proc.addCable(dragFrom, to, dragColour);
        if (dragColour == nextColour) nextColour = (nextColour + 1) % art::NCABLECOLOURS;
    }
    dragFrom = -1;
    cableLayer->repaint();
    for (auto &pt : parts)
        if (pt->jack >= 0) pt->repaint();
}

void Panel::showHostMenu(int i)
{
    if (i < 0) return;
    swtd::MidiLearn::showMenuFor(*this, proc.param(i));   /* MIDI Learn / Forget MIDI, then the host's menu */
}

void Panel::timerCallback()
{
    if (proc.studioView.load()) {
        static_cast<StudioView *>(studio)->poll();
    } else {
        for (auto &p : parts)
            if (p->needsRepaint()) p->repaint();
    }
    int pv = proc.patchVersion.load();
    if (pv != seenPatch) {
        seenPatch = pv;
        syncHubs();
        cableLayer->repaint();
        header->repaint();
    }
    /* the header: another preset (from the host too), the view's switches */
    int hs = proc.currentPatch() * 4 + (proc.cablesShown.load() ? 1 : 0) + (proc.studioView.load() ? 2 : 0);
    if (hs != headerShown) {
        headerShown = hs;
        header->repaint();
        cableLayer->repaint();
    }
}

std::vector<szoom::Section> Panel::zoomSections()
{
    std::vector<szoom::Section> out;
    auto f = res.fonts.headingFont(11.5f * PRINT);
    for (auto &s : sections) {
        juce::Rectangle<float> area(s.x0, s.y0, s.x1 - s.x0, s.y1 - s.y0);
        auto tab = szoom::tabFor(s.name, f, s.x0, s.y0 + 7.0f, 18.0f, juce::Justification::horizontallyCentred, s.x1 - s.x0);
        if (juce::String(s.name) == "PERFORMANCE") tab = juce::Rectangle<float>(s.x0 + 180.0f, s.y0 + 20.0f, 270.0f, 70.0f);
        out.push_back({ area, tab });
    }
    return out;
}

/* ------------------------------------------------------------------------------------- the static picture --- */
void Panel::paint(juce::Graphics &g)
{
    float dens = juce::jlimit(0.25f, 8.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    float want = juce::jmin(3.0f, sharp.full(dens));
    if (!face.isValid() || (!resizing && !sharp.moving && std::abs(want - faceDensity) > 0.01f)) {
        faceDensity = want;
        face = juce::Image(juce::Image::RGB, juce::jmax(1, (int)std::ceil(W * want)), juce::jmax(1, (int)std::ceil(H * want)), false,
                           juce::SoftwareImageType());
        juce::Graphics fg(face);
        fg.addTransform(juce::AffineTransform::scale(want));
        paintFace(fg, want, { 0, 0, W, H });
    }
    g.setOpacity(1.0f);
    g.drawImageTransformed(face, juce::AffineTransform::scale(1.0f / faceDensity));
    sharp.draw(g, dens, faceDensity, [this](juce::Graphics &zg, float zd) { paintFace(zg, zd, sharp.r); });
}

void Panel::paintFace(juce::Graphics &g, float d, juce::Rectangle<float> clip)
{
    using namespace art;
    /* the case, the plate, its dust */
    float ps = W / (float)res.plate.getWidth();
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    g.setOpacity(1.0f);
    g.drawImageTransformed(res.plate, juce::AffineTransform::scale(ps));
    auto &fonts = res.fonts;
    auto fT = fonts.headingFont(11.5f * PRINT);
    /* the modules' frames, names and dividers */
    for (auto &s : sections) {
        juce::Rectangle<float> r(s.x0, s.y0, s.x1 - s.x0, s.y1 - s.y0);
        if (!r.expanded(4.0f).intersects(clip)) continue;
        g.setColour(LINE);
        g.drawRoundedRectangle(r, 3.0f, 1.5f);
        if (juce::String(s.name) != "PERFORMANCE") textAt(g, (s.x0 + s.x1) / 2, s.y0 + 16.0f, s.name, fT, TXT);
        for (int k = 0; k < s.ndivs; k++) {
            g.setColour(LINE.withAlpha(0.78f));
            g.drawLine(s.divs[k], s.y0 + 50.0f, s.divs[k], s.y1 - 8.0f, 1.0f);
        }
    }
    for (int i = 0; i < (int)(sizeof(elements) / sizeof(elements[0])); i++) {
        const auto &e = elements[i];
        float reach = e.kind == SLIDER ? 160.0f : e.kind == WHEEL ? 190.0f : 70.0f;
        if (!juce::Rectangle<float>(e.x - reach, e.y - reach, reach * 2, reach * 2).intersects(clip)) continue;
        paintElementStatic(g, e, d, i);
    }
    if (juce::Rectangle<float>(sections[std::size(sections) - 1].x0, sections[std::size(sections) - 1].y0, 640, 540).intersects(clip))
        paintPerformanceStatic(g, d);
}

void Panel::paintElementStatic(juce::Graphics &g, const Element &e, float d, int index)
{
    using namespace art;
    auto &fonts = res.fonts;
    auto &cache = res.cache;
    auto fL = fonts.labelFont(10.0f * PRINT), fS = fonts.labelFont(9.3f * PRINT), fo = fonts.labelFont(8.6f * PRINT);
    juce::uint32 seed = 100u + (juce::uint32)index;
    auto ds = juce::String(std::lround(d * 100.0f));
    auto ticks = [&](float x, float y, float r, int n) {
        g.setColour(LINE);
        for (int i = 0; i < n; i++) {
            float a = juce::degreesToRadians(135.0f + 270.0f * (float)i / (float)(n - 1));
            float r0 = r * 1.12f, r1 = r * ((i == 0 || i == n - 1 || i == n / 2) ? 1.3f : 1.22f);
            g.drawLine(x + r0 * std::cos(a), y + r0 * std::sin(a), x + r1 * std::cos(a), y + r1 * std::sin(a), 1.0f);
        }
    };
    switch (e.kind) {
    case JACK_IN: case JACK_OUT: {
        float r = e.size;
        drawCentred(g, cache.get("jack" + ds + "_" + juce::String(seed), [&] { return jack(r * d, seed); }), e.x, e.y, d);
        juce::String lab(e.label);
        if (lab.isNotEmpty()) {
            if (e.kind == JACK_OUT) {
                float room = juce::jmin(jackRoom(e), edgeRoom(e, e.x)), tw0 = textWidth(fS, lab), tw = juce::jmin(tw0, juce::jmax(room - 4.8f, tw0 * 0.78f));
                auto box = juce::Rectangle<float>(tw + 4.8f, fS.getAscent() * 0.72f + 4.8f).withCentre({ e.x, e.y + 18.0f });
                g.setColour(Colour(210, 212, 214));
                g.fillRect(box);
                textAt(g, e.x, e.y + 18.0f, lab, fS, DARK, room - 4.8f);
            } else
                textAt(g, e.x, e.y + 18.0f, lab, fS, TXT, juce::jmin(jackRoom(e), edgeRoom(e, e.x)));
        }
        break;
    }
    case KNOB: case KNOB_BIP: case KNOB_CUT: {
        float r = e.size;
        char k = e.kind == KNOB_CUT ? 'c' : 'k';
        drawCentred(g, cache.get("knob" + ds + "_" + juce::String(seed) + k, [&] { return knob(r * 0.92f * d, k, seed, useOf(e.id)); }), e.x, e.y - knobLift(r * 0.92f) * 0.5f, d);
        ticks(e.x, e.y, r, e.kind == KNOB_CUT ? 31 : 11);
        if (e.kind == KNOB_BIP) {
            float rr = r * 1.55f;
            juce::Path arc;
            arc.addCentredArc(e.x, e.y, rr, rr, 0.0f, juce::degreesToRadians(305.0f), juce::degreesToRadians(415.0f), true);
            g.setColour(LINE);
            g.strokePath(arc, juce::PathStrokeType(1.0f));
            auto f7 = fonts.labelFont(8.6f * PRINT);
            textAt(g, e.x, e.y - rr - 7.0f, "0", f7, TXT);
            textAt(g, e.x - rr * 0.95f, e.y - rr * 0.55f, "-", f7, TXT);
            textAt(g, e.x + rr * 0.95f, e.y - rr * 0.55f, "+", f7, TXT);
        }
        if (e.kind == KNOB_CUT) {
            auto fsm = fonts.labelFont(8.6f * PRINT);
            const std::pair<const char *, float> hz[4] = { { "20Hz", 150.0f }, { "200Hz", 215.0f }, { "2kHz", 325.0f }, { "20kHz", 30.0f } };
            for (auto &h : hz) {
                float a = juce::degreesToRadians(h.second);
                textAt(g, e.x + r * 1.75f * std::cos(a), e.y + r * 1.75f * std::sin(a), h.first, fsm, TXT);
            }
        }
        float ly = e.y + r + 17.0f;
        if (juce::String(e.id) == "glide") ly = e.y + 40.0f;
        if (juce::String(e.id) == "wide") ly = e.y + 38.0f;
        if (juce::String(e.id) == "splitLevel") ly = e.y + 34.0f;
        textAt(g, e.x, ly, e.label, fL, TXT, 96.0f);
        break;
    }
    case SELECTOR: case SELECTOR_VOICES: {
        float r = e.size;
        drawCentred(g, cache.get("sel" + ds + "_" + juce::String(seed), [&] { return knob(r * 0.92f * d, 's', seed, useOf(e.id)); }), e.x, e.y - knobLift(r * 0.92f) * 0.5f, d);
        auto opts = options(e);
        int n = opts.size();
        float span = n == 4 ? 100.0f : 150.0f;
        auto fopt = fonts.labelFont((e.kind == SELECTOR_VOICES ? 8.4f : 8.8f) * PRINT);
        for (int i = 0; i < n; i++) {
            float a = juce::degreesToRadians(-90.0f - span / 2 + span * (float)i / (float)(n - 1));
            float rad = e.kind == SELECTOR_VOICES ? 1.9f : 1.85f;
            float tx = e.x + r * rad * std::cos(a), ty = e.y + r * rad * std::sin(a);
            if (opts[i].startsWith("#")) waveIcon(g, tx, ty, opts[i].substring(1), 1.0f);
            else textAt(g, tx, ty, opts[i], fopt, TXT);
            if (e.kind == SELECTOR) {
                g.setColour(LINE);
                g.drawLine(e.x + r * 1.15f * std::cos(a), e.y + r * 1.15f * std::sin(a), e.x + r * 1.4f * std::cos(a), e.y + r * 1.4f * std::sin(a), 1.0f);
            }
        }
        if (e.kind == SELECTOR_VOICES) {
            textAt(g, e.x - 48.0f, e.y - 22.0f, "PARA", fS, TXT);
            textAt(g, e.x + 50.0f, e.y - 22.0f, "POLY", fS, TXT);
            textAt(g, e.x, e.y + 38.0f, e.label, fL, TXT);
        } else
            textAt(g, e.x, e.y + r + 18.0f, e.label, fL, TXT, juce::jmin(100.0f, edgeRoom(e, e.x)));
        break;
    }
    case TOGGLE: case TOGGLE_H: case TOGGLE_OCT: {
        auto opts = options(e);
        if (e.kind == TOGGLE_OCT) {
            auto f8 = fonts.labelFont(8.8f * PRINT);
            for (int i = 0; i < opts.size(); i++) textAt(g, e.x - 36.0f + (float)i * 36.0f, e.y + 20.0f, opts[i], f8, TXT);
            textAt(g, e.x, e.y + 34.0f, e.label, fL, TXT);
        } else if (e.kind == TOGGLE && e.flags == 0) {
            for (int i = 0; i < opts.size(); i++) {   /* the three positions centred under the switch */
                float ox = e.x - 30.0f + (float)i * 30.0f;
                textAt(g, ox, e.y + 27.0f, opts[i], fo, TXT, juce::jmin(26.0f, edgeRoom(e, ox)));
            }
            textAt(g, e.x, e.y + 40.0f, e.label, fL, TXT, edgeRoom(e, e.x));
        } else {
            /* the outer positions come in where the section is narrow (OUTPUT), so no word touches a frame */
            const auto &sec = sections[e.section];
            float widest = 0.0f;
            for (auto &o : opts) widest = juce::jmax(widest, textWidth(fo, o));
            float sp = juce::jmin(juce::jlimit(42.0f, 50.0f, widest + 8.0f), juce::jmin(e.x - sec.x0, sec.x1 - e.x) - 23.0f);
            for (int i = 0; i < opts.size(); i++) {
                float ox = e.x - sp + (float)i * sp, room = juce::jmin(sp - 5.0f, edgeRoom(e, ox));
                if (textWidth(fo, opts[i]) * 0.8f > room && opts[i].containsChar(' ')) {   /* too long for its place: two lines */
                    textAt(g, ox, e.y + 16.0f, opts[i].upToFirstOccurrenceOf(" ", false, false), fo, TXT, room);
                    textAt(g, ox, e.y + 27.0f, opts[i].fromFirstOccurrenceOf(" ", false, false), fo, TXT, room);
                } else
                    textAt(g, ox, e.y + 21.0f, opts[i], fo, TXT, room);
            }
            textAt(g, e.x, e.y + 39.0f, e.label, fL, TXT, 120.0f);
        }
        break;
    }
    case PARA_BOX: {
        float bw = e.size;
        g.setColour(Colour(206, 208, 210));
        g.fillRect(juce::Rectangle<float>(bw, bw).withCentre({ e.x, e.y }));
        textAt(g, e.x, e.y - bw / 2 + 13.0f, e.label, fonts.headingFont(9.2f * PRINT), DARK);
        auto f7 = fonts.labelFont(8.6f * PRINT);
        auto opts = options(e);
        for (int i = 0; i < opts.size(); i++) textAt(g, e.x - 14.0f + (float)i * 14.0f, e.y + 18.0f, opts[i], f7, DARK);
        textAt(g, e.x, e.y + 31.0f, "VOICE MODE", fL, DARK);
        break;
    }
    case BUTTON: case BUTTON_PERF: {
        float w = e.size;
        drawCentred(g, cache.get("btn0_" + ds + "_" + juce::String(seed % 7) + "_" + juce::String(w), [&] { return button(w * d, false, seed % 7); }), e.x, e.y, d);
        if (e.kind == BUTTON_PERF) {
            textAt(g, e.x, e.y + 32.0f, e.label, fL, TXT, buttonRoom(e, 96.0f));
            textAt(g, e.x, e.y - 30.0f, e.options, fS, TXT, buttonRoom(e, 96.0f));
        } else if (juce::String(e.id) == "split")
            textAt(g, e.x, e.y + 30.0f, e.label, fL, TXT);
        else
            textAt(g, e.x, e.y + w / 2 + 14.0f, e.label, fL, TXT, buttonRoom(e, 96.0f));
        break;
    }
    case LED: {
        drawCentred(g, cache.get("led0_" + ds, [&] { return led(3.6f * d, false); }), e.x, e.y, d);
        if (juce::String(e.label).isNotEmpty()) {
            textAt(g, e.x - 24.0f, e.y, e.label, fo, TXT);
            g.setColour(LINE);
            g.drawLine(e.x - 18.0f, e.y, e.x - 8.0f, e.y, 1.0f);
            juce::Path tri;
            tri.addTriangle(e.x - 8.0f, e.y, e.x - 12.0f, e.y - 3.0f, e.x - 12.0f, e.y + 3.0f);
            g.fillPath(tri);
        }
        break;
    }
    case SLIDER: {
        float top = e.y - e.size, bot = e.y + e.size;
        g.setColour(LINE.withAlpha(0.9f));
        for (int i = 0; i < 31; i++) {
            float yy = top + (bot - top) * (float)i / 30.0f;
            float ln = i % 5 == 0 ? 30.0f : 22.0f;
            g.drawLine(e.x - ln, yy, e.x - 8.0f, yy, 0.6f);
            g.drawLine(e.x + 8.0f, yy, e.x + ln, yy, 0.6f);
        }
        g.setColour(Colour(6, 6, 7));
        g.fillRect(juce::Rectangle<float>(e.x - 4.0f, top - 6.0f, 8.0f, bot - top + 12.0f));
        g.setColour(Colour(40, 40, 42));
        g.drawLine(e.x - 4.0f, top - 6.0f, e.x - 4.0f, bot + 6.0f, 0.5f);
        textAt(g, e.x, bot + 30.0f, e.label, fL, TXT);
        break;
    }
    case SPREAD: {
        for (int i = 0; i < 8; i++)
            drawCentred(g, cache.get("sled0_" + ds, [&] { return led(3.0f * d, false); }), e.x - 42.0f + (float)i * 12.0f, e.y, d);
        textAt(g, e.x - 42.0f, e.y + 18.0f, "L", fS, TXT);
        textAt(g, e.x + 42.0f, e.y + 18.0f, "R", fS, TXT);
        textAt(g, e.x, e.y + 46.0f, e.label, fL, TXT);
        break;
    }
    case KEY_DISPLAY: {
        auto r = juce::Rectangle<float>(e.x - 32.0f, e.y - 14.0f, 64.0f, 28.0f);
        g.setColour(Colour(6, 14, 16));
        g.fillRoundedRectangle(r, 3.0f);
        g.setColour(Colour(70, 72, 76));
        g.drawRoundedRectangle(r, 3.0f, 0.8f);
        textAt(g, e.x, e.y + 32.0f, e.label, fL, TXT);
        break;
    }
    case WHEEL: {
        auto r = juce::Rectangle<float>(e.x - 20.0f, e.y - e.size, 40.0f, e.size * 2.0f);
        g.setColour(Colour(8, 8, 9));
        g.fillRoundedRectangle(r, 4.0f);
        g.setColour(Colour(60, 60, 64));
        g.drawRoundedRectangle(r, 4.0f, 0.8f);
        textAt(g, e.x, e.y + e.size + 18.0f, e.label, fL, TXT);
        break;
    }
    default: break;
    }
}

void Panel::paintPerformanceStatic(juce::Graphics &g, float d)
{
    using namespace art;
    juce::ignoreUnused(d);
    const auto &s = sections[std::size(sections) - 1];
    float x0 = s.x0, y0 = s.y0, x1 = s.x1, y1 = s.y1, cx = (x0 + x1) / 2;
    auto &fonts = res.fonts;
    /* the logo (tools/make_logo.py: ink outlines off register, coloured linework, hair) */
    g.setOpacity(1.0f);
    g.drawImage(res.logo, juce::Rectangle<float>(cx - 230.0f, y0 + 4.0f, 460.0f, 104.0f), juce::RectanglePlacement::stretchToFit);
    textAt(g, cx, y0 + 112.0f, "SEMI-MODULAR PARA / POLY SYNTHESIZER", fonts.subFont(13.0f), TXT);
    g.setColour(LINE.withAlpha(0.78f));
    g.drawLine(x0 + 20.0f, y0 + 132.0f, x1 - 20.0f, y0 + 132.0f, 1.0f);
    auto fL = fonts.labelFont(10.0f * PRINT);
    auto sub = [&](float xa, float ya, float xb, float yb, const char *title) {
        g.setColour(LINE.withAlpha(0.78f));
        g.drawRoundedRectangle(xa, ya, xb - xa, yb - ya, 3.0f, 1.0f);
        float tw = textWidth(fL, title);
        g.setColour(PANEL);
        g.fillRect(juce::Rectangle<float>(tw + 10.0f, 12.0f).withCentre({ (xa + xb) / 2, ya }));
        textAt(g, (xa + xb) / 2, ya, title, fL, TXT);
    };
    sub(x0 + 22.0f, y0 + 262.0f, x0 + 405.0f, y0 + 372.0f, "VOICES");
    sub(x0 + 22.0f, y0 + 392.0f, x0 + 405.0f, y0 + 488.0f, "LOW SPLIT");
    /* the maker: the SWTDR34MZ logo, printed like the rest (a little off-white, not glowing) */
    {
        float lw = 170.0f, lh = lw * (float)res.maker.getHeight() / (float)juce::jmax(1, res.maker.getWidth());
        g.setOpacity(0.92f);
        g.drawImage(res.maker, juce::Rectangle<float>(x0 + 22.0f, y1 - 20.0f - lh * 0.5f, lw, lh), juce::RectanglePlacement::stretchToFit);
        g.setOpacity(1.0f);
    }
}

} // namespace mzp

/* ---------------------------------------------------------------------------------------------- the editor --- */
MzEditor::MzEditor(MzProcessor &p) : AudioProcessorEditor(&p), proc(p), panel(p, *resources)
{
    /* the size: the project's; in a new instance the last one used; the very first time a comfortable size (at most
     * the standard size and 70 % of the screen: hosts such as FL Studio add their own frame round it). Never larger than
     * the screen, whatever was saved. */
    float s = proc.uiScale.load();
    if (s <= 0.0f) s = (float)winsize::last("MATRATZE", -1.0);
    float fit = 2.5f;
    if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
        fit = juce::jmin((float)d->userArea.getWidth() * 0.92f / mzp::Panel::W, (float)d->userArea.getHeight() * 0.85f / mzp::Panel::H);
    if (s <= 0.0f) {
        s = 0.8f;
        if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            s = juce::jmin(1.0f, (float)d->userArea.getWidth() * 0.7f / mzp::Panel::W, (float)d->userArea.getHeight() * 0.7f / mzp::Panel::H);
    }
    s = juce::jlimit(0.35f, juce::jmax(0.35f, fit), s);
    proc.uiScale.store(s);
    addAndMakeVisible(panel);
    setResizable(true, true);
    getConstrainer()->setFixedAspectRatio((double)mzp::Panel::W / mzp::Panel::H);
    setResizeLimits((int)(mzp::Panel::W * 0.35f), (int)(mzp::Panel::H * 0.35f), (int)(mzp::Panel::W * 2.5f), (int)(mzp::Panel::H * 2.5f));
    zoom.setSections(panel.zoomSections());
    panel.onStudio = [this] { setStudio(!proc.studioView.load()); };
    help.withZoom();
    help.withManual(kManual, juce::String::fromUTF8("MATRATZE"));
    addAndMakeVisible(help);
    help.kofiAt((mz_layout::PLATE_X1 - 636.0f) / mzp::Panel::W, (mz_layout::HEADER_Y + 14.0f) / mzp::Panel::H);   // the Ko-fi button left of the preset (beside the ? it lay on FOLDER)
    ready = true;
    setSize((int)std::lround(mzp::Panel::W * s), (int)std::lround(mzp::Panel::H * s));
    if (proc.studioView.load()) setStudio(true);
    swtd::fitToScreen(*this);
    tips.setFinder([this](juce::Component &c, juce::Point<int>) -> swtd::Found {
        swtd::Found f;
        if (auto *k = dynamic_cast<mzp::Part *>(&c)) {
            if (k->param >= 0) f.param = proc.param(k->param);
            f.label = k->tipLabel();
        } else if (auto *fd = dynamic_cast<juce::Component *>(&c)) {
            if (fd->getTitle() == "SPLITTER") f.label = "SPLITTER";
        }
        return f;
    });
    if (welcome::pending("MATRATZE")) {
        welcome::Card::Info wi;
        wi.plugin = "MATRATZE";
        wi.title = "MATRATZE";
        wi.glow = juce::Colour(0xff2fe3ff);
        for (int i = 1; i < mz_npresets && i <= 3; i++)
            { juce::String n(mz_presets[i].name); wi.signature.add(n.startsWith("SIG ") ? n.substring(4) : n); }
        welcomeCard = std::make_unique<welcome::Card>(wi);
        welcomeCard->onClose = [sp = juce::Component::SafePointer<MzEditor>(this)] {
            if (sp != nullptr)
                sp->welcomeCard.reset();
        };
        addAndMakeVisible(*welcomeCard);
        welcomeCard->setBounds(getLocalBounds());
    }
}

MzEditor::~MzEditor()
{
    stopTimer();
    winsize::remember("MATRATZE", proc.uiScale.load());
}

void MzEditor::setStudio(bool on)
{
    panel.setStudio(on);
    zoom.setPanelSize(mzp::Panel::W, mzp::Panel::H);   /* (a zoom ends) */
    zoom.setSections(on ? std::vector<szoom::Section>() : panel.zoomSections());
    resized();
}

void MzEditor::resized()
{
    if (welcomeCard != nullptr)
        welcomeCard->setBounds(getLocalBounds());
    float s = (float)getWidth() / mzp::Panel::W;
    help.place((mz_layout::PLATE_X1 - 20.0f) / mzp::Panel::W, (mz_layout::HEADER_Y + 14.0f) / mzp::Panel::H, 28.0f / mzp::Panel::W);
    zoom.resized();
    if (ready) proc.uiScale.store(s);
    /* while the window is being dragged larger: the picture only stretched, made sharp again once it rests */
    panel.resizing = true;
    startTimer(220);
}

void MzEditor::timerCallback()
{
    stopTimer();
    panel.resizing = false;
    panel.repaint();
}
