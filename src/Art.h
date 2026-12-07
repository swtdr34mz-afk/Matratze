/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MATRATZE) */
/* The panel's parts as pictures, made for the pixels they will be shown at (sharp at any window size and in the
 * section zoom): Moog-style knobs (a black ribbed skirt, an aluminium cap - each a little different), black pointer
 * knobs, knurled jack nuts, cyan rubber buttons, cyan LEDs, real toggles (chrome nut, washer, bat lever), patch cables
 * and the splitter's chrome rosette. The room's lamp is at the top left. The pictures are kept in a cache that goes
 * with the last open window (nothing static: hosts that unload plugins never hang on it). */
#pragma once
#include <juce_graphics/juce_graphics.h>
#include <map>
#include <memory>

namespace mz_art {

const juce::Colour CYAN(40, 225, 235), LINE(196, 198, 200), TXT(222, 224, 226), DARK(30, 31, 33), PANEL(52, 53, 56);

struct Fonts
{
    juce::Typeface::Ptr label, heading, sub, logo, display;
    Fonts();
    juce::Font labelFont(float pt) const;     /* the labels: condensed bold */
    juce::Font headingFont(float pt) const;   /* the sections' names */
    juce::Font subFont(float pt) const;       /* SEMI-MODULAR PARA / POLY SYNTHESIZER, the maker's tag */
    juce::Font logoFont(float pt) const;      /* MATRATZE */
    juce::Font displayFont(float pt) const;   /* the displays */
};

/* the cache of the parts' pictures (one per editor resource; cleared with the last window) */
struct Cache
{
    std::map<juce::String, juce::Image> images;
    const juce::Image &get(const juce::String &key, const std::function<juce::Image()> &make);
    void trim();   /* (too many: start over) */
};

/* pictures, premultiplied ARGB; sizes in pixels; c: their centre is the image's centre */
juce::Image knob(float rPx, char kind, juce::uint32 seed, float use = 0.3f);   /* use: how much it was turned over the years (0..1) */
float knobLift(float r);
juce::Point<float> knobTop(float r, juce::uint32 seed);   /* the top's centre, from the element's centre (as drawn) */
juce::Image toggle(float pxPerUnit, float pos, juce::uint32 seed);   /* a whole toggle (nut, lever, shadow) at a position -1..1 */   /* how much higher its top is drawn than its foot (the knob's height, seen a little from the front) */   /* kind: 'k' knob, 'c' the big CUTOFF, 's' a pointer knob */
juce::Image jack(float rPx, juce::uint32 seed);
juce::Image button(float wPx, bool lit, juce::uint32 seed);
juce::Image led(float rPx, bool on);
juce::Image glow(float rPx, float strength);
juce::Image hub(float rPx, float pxPerUnit);

/* draws a picture made at density d, centred on (x, y) in units, onto a Graphics scaled to units */
void drawCentred(juce::Graphics &g, const juce::Image &img, float x, float y, float d, float opacity = 1.0f);

/* a toggle, seen from above (as on the other swtdr34mz panels) */
void toggleMount(juce::Graphics &g, juce::Point<float> c, float nut, juce::uint32 variant);
void toggleBat(juce::Graphics &g, juce::Point<float> c, juce::Point<float> tilt, float length, juce::uint32 variant);

/* a patch cable from a to b, hanging (sag in units); plug ends; colour: one of the cables' colours */
juce::Colour cableColour(int i);
constexpr int NCABLECOLOURS = 5;
void cable(juce::Graphics &g, juce::Point<float> a, juce::Point<float> b, juce::Colour c, float sag, bool body);
void plug(juce::Graphics &g, juce::Point<float> p, juce::Colour c);

/* a waveform's small picture (tri saw sq pul sine ramp stair rnd) */
void waveIcon(juce::Graphics &g, float x, float y, const juce::String &t, float s);

} // namespace mz_art
