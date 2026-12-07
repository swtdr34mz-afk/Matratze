/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MATRATZE) */
#include "Art.h"
#include "BinaryData.h"
#include <cmath>

using juce::Colour;
using juce::Image;

namespace {
constexpr float LX = -0.55f, LY = -0.83f;   /* the lamp: up left */
const juce::Point<float> LIGHT(-0.55f, -0.83f);
struct Rng {
    juce::uint32 s;
    explicit Rng(juce::uint32 seed) : s(seed * 2654435761u + 0x9e3779b9u) { if (!s) s = 1; next(); }
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(s >> 8) / 16777216.0f; }   /* 0..1 */
    float bi() { return next() * 2.0f - 1.0f; }
};
inline float clamp01(float v) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }
inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
inline juce::uint8 u8(float v) { return (juce::uint8)juce::jlimit(0, 255, (int)std::lround(v)); }

/* a picture made pixel by pixel: f(dx, dy) -> r, g, b (0..255, not premultiplied) and alpha (0..1) */
template <typename F>
Image pixels(int S, F f)
{
    Image img(Image::ARGB, juce::jmax(1, S), juce::jmax(1, S), true);
    juce::Image::BitmapData bd(img, juce::Image::BitmapData::writeOnly);
    const float c = (float)S * 0.5f;
    for (int y = 0; y < S; y++)
        for (int x = 0; x < S; x++) {
            float r, g, b, a;
            f((float)x - c + 0.5f, (float)y - c + 0.5f, r, g, b, a);
            a = clamp01(a);
            auto *p = (juce::PixelARGB *)bd.getPixelPointer(x, y);
            p->setARGB(u8(a * 255.0f), u8(clampf(r, 0, 255) * a), u8(clampf(g, 0, 255) * a), u8(clampf(b, 0, 255) * a));
        }
    return img;
}
} // namespace

namespace mz_art {

/* ------------------------------------------------------------------------------------------------- fonts --- */
static juce::Typeface::Ptr tf(const void *data, int size) { return juce::Typeface::createSystemTypefaceFor(data, (size_t)size); }
Fonts::Fonts()
{
    label = tf(BinaryData::RobotoCondBold_ttf, BinaryData::RobotoCondBold_ttfSize);
    heading = tf(BinaryData::RobotoCondExtraBold_ttf, BinaryData::RobotoCondExtraBold_ttfSize);
    sub = tf(BinaryData::RobotoExtraBold_ttf, BinaryData::RobotoExtraBold_ttfSize);
    logo = tf(BinaryData::RobotoSemiCondLight_ttf, BinaryData::RobotoSemiCondLight_ttfSize);
    display = tf(BinaryData::RobotoSemiCondSemiBold_ttf, BinaryData::RobotoSemiCondSemiBold_ttfSize);
}
static juce::Font mk(const juce::Typeface::Ptr &t, float pt) { return juce::Font(juce::FontOptions(t).withPointHeight(pt)); }
juce::Font Fonts::labelFont(float pt) const { return mk(label, pt); }
juce::Font Fonts::headingFont(float pt) const { return mk(heading, pt); }
juce::Font Fonts::subFont(float pt) const { return mk(sub, pt); }
juce::Font Fonts::logoFont(float pt) const { return mk(logo, pt); }
juce::Font Fonts::displayFont(float pt) const { return mk(display, pt); }

const Image &Cache::get(const juce::String &key, const std::function<Image()> &make)
{
    auto it = images.find(key);
    if (it != images.end()) return it->second;
    trim();
    return images[key] = make();
}
void Cache::trim()
{
    if (images.size() > 1500) images.clear();
}

/* -------------------------------------------------------------------------------------------------- knobs --- */
Image knob(float r, char kind, juce::uint32 seed)
{
    Rng R(seed), R2(seed + 1u);
    const int pad = (int)(r * 0.5f);
    const int S = (int)(2.0f * r + 2.0f * (float)pad);
    const float d1 = r / 25.0f;   /* (pixels per unit of the preview's knob) */
    if (kind == 's') {
        const float rr = r;
        return pixels(S, [&](float dx, float dy, float &cr, float &cg, float &cb, float &a) {
            float d = std::hypot(dx, dy);
            float sd = std::hypot(dx - r * 0.18f, dy - r * 0.26f);
            float sh = std::pow(clamp01(1.0f - (sd - r * 0.92f) / (r * 0.38f)), 2.0f) * 0.75f;
            float lit = clampf(-(dx * LX + dy * LY) / rr, -1, 1);
            float shade = 26.0f + 22.0f * lit;
            float rim = clamp01((d - rr * 0.82f) / (rr * 0.18f));
            float col = shade * (1.0f - 0.4f * rim);
            cr = col; cg = col; cb = col * 1.03f;
            if (d < rr * 0.3f) {
                float cv = 150.0f + 80.0f * clampf(-(dx * LX + dy * LY) / (rr * 0.3f), -1, 1);
                cr = cv; cg = cv; cb = cv * 1.02f;
            }
            float cov = clamp01((r + 0.7f - d) / 1.4f);
            /* (body over its shadow: the shadow is black) */
            cr *= cov; cg *= cov; cb *= cov;
            a = juce::jmax(sh * (1.0f - cov), cov);
            if (a > 0.0f) { cr /= a; cg /= a; cb /= a; }
        });
    }
    const float capr = r * (kind == 'c' ? 0.58f : 0.62f);
    const float ribs = kind == 'c' ? 32.0f : 24.0f;
    const float ribPhase = R.next() * 6.283f;
    const float brushPh = R2.next() * 6.0f;
    const float specAmt = 40.0f + R.next() * 25.0f;
    const float bright = (R.next() - 0.5f) * 14.0f;
    const float wear = R.next();            /* (a few have a duller, rubbed cap) */
    const float tint = (R.next() - 0.5f) * 4.0f;
    return pixels(S, [&](float dx, float dy, float &cr, float &cg, float &cb, float &a) {
        float d = std::hypot(dx, dy), th = std::atan2(dy, dx);
        float sd = std::hypot(dx - r * 0.18f, dy - r * 0.26f);
        float sh = std::pow(clamp01(1.0f - (sd - r * 0.92f) / (r * 0.38f)), 2.0f) * 0.75f;
        float facing = clampf(-(dx * LX + dy * LY) / r, -1, 1);
        float notch = 0.5f + 0.5f * std::cos(th * ribs + ribPhase);
        float base = 22.0f + 18.0f * facing;
        float rib = d > capr * 1.05f ? base * (0.75f + 0.35f * std::pow(notch, 4.0f)) : base;
        float ring = std::exp(-std::pow((d - capr * 1.12f) / (r * 0.05f), 2.0f)) * 18.0f * clamp01(facing + 0.3f);
        float col = rib + ring;
        cr = col; cg = col; cb = col * 1.04f;
        if (d < capr) {
            float brush = std::sin(th * 180.0f + brushPh) * 3.0f + std::sin(d / d1 * 1.8f) * 2.0f;
            float conc = clampf((dx * LX + dy * LY) / capr, -1, 1);
            float sx = dx + LX * capr * 0.35f, sy = dy + LY * capr * 0.35f;
            float spec = std::exp(-(sx * sx + sy * sy) / std::pow(capr * 0.5f, 2.0f)) * specAmt * (1.0f - 0.45f * (wear > 0.7f ? 1.0f : 0.0f));
            float cv = 165.0f + 38.0f * conc + brush + spec * 0.6f + bright;
            float edge = clamp01((d - capr * 0.9f) / (capr * 0.1f));
            cv *= 1.0f - 0.35f * edge;
            cr = cv + tint; cg = cv * 1.005f; cb = cv * 1.02f - tint;
        }
        float cov = clamp01((r + 0.7f - d) / 1.4f);
        cr *= cov; cg *= cov; cb *= cov;
        a = juce::jmax(sh * (1.0f - cov), cov);
        if (a > 0.0f) { cr /= a; cg /= a; cb /= a; }
    });
}

Image jack(float r, juce::uint32 seed)
{
    Rng R(seed);
    const float ph = R.next() * 3.0f;
    const int pad = (int)(r * 0.4f);
    const int S = (int)(2.0f * r + 2.0f * (float)pad);
    return pixels(S, [&](float dx, float dy, float &cr, float &cg, float &cb, float &a) {
        float d = std::hypot(dx, dy), th = std::atan2(dy, dx);
        float sd = std::hypot(dx - r * 0.15f, dy - r * 0.22f);
        float sh = std::pow(clamp01(1.0f - (sd - r * 0.95f) / (r * 0.3f)), 2.0f) * 0.55f;
        float rib = 0.5f + 0.5f * std::cos(th * 30.0f + ph);
        float lit = clampf(-(dx * LX + dy * LY) / r, -1, 1);
        float v = 150.0f + 55.0f * lit + 25.0f * rib * (d > r * 0.72f ? 1.0f : 0.0f);
        if (d < r * 0.72f) v = 175.0f + 45.0f * clampf((dx * LX + dy * LY) / r, -1, 1);
        if (d < r * 0.5f) v = 30.0f + 10.0f * lit;
        if (d < r * 0.38f) v = 8.0f;
        cr = v; cg = v; cb = v * 1.02f;
        float cov = clamp01((r + 0.7f - d) / 1.4f);
        cr *= cov; cg *= cov; cb *= cov;
        a = juce::jmax(sh * (1.0f - cov), cov);
        if (a > 0.0f) { cr /= a; cg /= a; cb /= a; }
    });
}

Image button(float w, bool lit, juce::uint32 seed)
{
    Rng R(seed);
    const float age = 0.9f + 0.12f * R.next();   /* (each cap a little differently worn) */
    const int pad = (int)(w * 0.35f);
    const int S = (int)(w + 2.0f * (float)pad);
    const float hw = w * 0.5f, rr = w * 0.16f;
    return pixels(S, [&](float dx, float dy, float &cr, float &cg, float &cb, float &a) {
        auto sdfAt = [&](float x, float y) {
            float qx = std::abs(x) - (hw - rr), qy = std::abs(y) - (hw - rr);
            return std::hypot(juce::jmax(qx, 0.0f), juce::jmax(qy, 0.0f)) + juce::jmin(juce::jmax(qx, qy), 0.0f) - rr;
        };
        float sdf = sdfAt(dx, dy), ssdf = sdfAt(dx - w * 0.08f, dy - w * 0.12f);
        float sh = std::pow(clamp01(1.0f - ssdf / (w * 0.15f)), 2.0f) * 0.67f;
        float k = lit ? 1.0f : 0.55f * age;
        float dd = std::hypot(dx, dy) / hw;
        float shade = 1.0f + 0.18f * clampf(-(dx * LX + dy * LY) / hw, -1, 1);
        float dimple = 1.0f - 0.12f * std::exp(-(std::pow(dx - LX * hw * 0.1f, 2.0f) + std::pow(dy - LY * hw * 0.1f, 2.0f)) / std::pow(hw * 0.45f, 2.0f)) * ((dx * LX + dy * LY) < 0 ? 1.0f : 0.0f);
        float edge = clamp01(-sdf / (w * 0.07f));
        float s = shade * dimple * (0.72f + 0.28f * edge);
        cr = 40.0f * k * s; cg = 225.0f * k * s; cb = 235.0f * k * s;
        if (lit) {
            float h = 255.0f * 0.15f * std::exp(-std::pow(dd / 0.55f, 2.0f));
            cr = cr * 0.85f + h; cg = cg * 0.85f + h; cb = cb * 0.85f + h;
        }
        float cov = clamp01(0.5f - sdf);
        cr *= cov; cg *= cov; cb *= cov;
        a = juce::jmax(sh * (1.0f - cov), cov);
        if (a > 0.0f) { cr /= a; cg /= a; cb /= a; }
    });
}

Image led(float r, bool on)
{
    const int pad = (int)(r * 0.6f) + 1;
    const int S = (int)(2.0f * r * 1.35f + 2.0f * (float)pad);
    return pixels(S, [&](float dx, float dy, float &cr, float &cg, float &cb, float &a) {
        float d = std::hypot(dx, dy);
        float v = 25.0f + 20.0f * clampf(-(dx + dy) / (r * 1.4f), -1, 1);
        cr = cg = cb = v;
        if (d < r) {
            float k = on ? 1.0f : 0.25f;
            float hl = std::exp(-(std::pow(dx + r * 0.35f, 2.0f) + std::pow(dy + r * 0.4f, 2.0f)) / std::pow(r * 0.35f, 2.0f)) * 200.0f;
            float m = 0.7f + 0.3f * (1.0f - d / r);
            cr = 40.0f * k * m + hl; cg = 225.0f * k * m + hl; cb = 235.0f * k * m + hl;
        }
        a = clamp01((r * 1.35f + 0.7f - d) / 1.4f);
    });
}

Image glow(float r, float strength)
{
    const int S = (int)(r * 6.0f);
    return pixels(S, [&](float dx, float dy, float &cr, float &cg, float &cb, float &a) {
        float d = std::hypot(dx, dy);
        cr = 40.0f; cg = 225.0f; cb = 235.0f;
        a = std::exp(-std::pow(d / (r * 1.6f), 2.0f)) * strength;
    });
}

Image hub(float R0, float unitPx)
{
    const int S = (int)(R0 * 2.4f);
    return pixels(S, [&](float dx, float dy, float &cr, float &cg, float &cb, float &a) {
        float d = std::hypot(dx, dy);
        float sdf = d - R0 * 0.52f;
        for (int k = 0; k < 6; k++) {
            float an = (float)k * 1.0471976f + 1.5707963f;
            float cx = R0 * 0.66f * std::cos(an), cy = R0 * 0.66f * std::sin(an);
            sdf = juce::jmin(sdf, std::hypot(dx - cx, dy - cy) - R0 * 0.30f);
        }
        float lit = clampf(-(dx * LX + dy * LY) / R0, -1, 1);
        const float px = unitPx;   /* (pixels a unit) */
        float rim = std::exp(-std::pow((sdf + 2.5f * px) / (1.6f * px), 2.0f));
        float v = 34.0f + 18.0f * lit + 120.0f * rim * (0.5f + 0.5f * lit);
        cr = v; cg = v; cb = v * 1.05f;
        a = clamp01(-sdf * 2.0f / (px * 2.0f) + 0.5f);
    });
}

void drawCentred(juce::Graphics &g, const Image &img, float x, float y, float d, float opacity)
{
    if (!img.isValid()) return;
    g.setOpacity(opacity);   /* (an image takes the colour's alpha otherwise) */
    float w = (float)img.getWidth() / d, h = (float)img.getHeight() / d;
    g.drawImageTransformed(img, juce::AffineTransform::scale(1.0f / d).translated(x - w * 0.5f, y - h * 0.5f));
}

/* ------------------------------------------------------------------------------------------------ toggles --- */
static Colour chromeAt(juce::Point<float> n, float t, float spec = 1.0f)
{
    float facing = juce::jlimit(-1.0f, 1.0f, n.x * LIGHT.x + n.y * LIGHT.y);
    float base = 0.22f + 0.30f * (1.0f - t) + 0.35f * juce::jmax(0.0f, facing) * t;
    float hot = std::pow(juce::jmax(0.0f, facing), 18.0f) * spec * t;
    float v = juce::jlimit(0.0f, 1.0f, base + hot * 0.9f - juce::jmax(0.0f, -facing) * 0.16f * t);
    return Colour::fromFloatRGBA(v * 0.97f, v * 0.98f, v, 1.0f);
}

void toggleMount(juce::Graphics &g, juce::Point<float> c, float nut, juce::uint32 variant)
{
    Rng rv(variant * 2654435761u + 7u);
    const float washer = nut * 1.32f;
    for (int i = 6; i >= 1; i--) {
        g.setColour(Colour(0xff000000).withAlpha(0.07f));
        float e = (float)i * 0.9f * nut / 8.5f;
        g.fillEllipse(c.x - washer - e + 0.8f, c.y - washer - e + 1.6f, 2 * (washer + e), 2 * (washer + e));
    }
    {
        juce::ColourGradient wg(Colour(0xffb9bcc0), c.x + LIGHT.x * washer, c.y + LIGHT.y * washer, Colour(0xff2c2e31),
                                c.x - LIGHT.x * washer, c.y - LIGHT.y * washer, false);
        wg.addColour(0.45, Colour(0xff6c6f73));
        g.setGradientFill(wg);
        g.fillEllipse(c.x - washer, c.y - washer, 2 * washer, 2 * washer);
        Rng br(variant + 11u);
        for (int i = 0; i < 9; i++) {
            float rr = nut * 0.98f + (washer - nut) * br.next();
            g.setColour(Colour(br.next() < 0.5f ? 0x14ffffffu : 0x18000000u));
            g.drawEllipse(c.x - rr, c.y - rr, 2 * rr, 2 * rr, 0.35f);
        }
        g.setColour(Colour(0x70ffffff));
        juce::Path rim;
        rim.addCentredArc(c.x, c.y, washer - 0.4f, washer - 0.4f, 0.0f, -2.3f, -0.6f, true);
        g.strokePath(rim, juce::PathStrokeType(0.8f));
        g.setColour(Colour(0xc0000000));
        g.drawEllipse(c.x - washer, c.y - washer, 2 * washer, 2 * washer, 0.6f);
    }
    {
        float rot = rv.next() * juce::MathConstants<float>::pi / 3.0f;
        juce::Point<float> v[6], in[6];
        const float top = nut * 0.74f;
        for (int i = 0; i < 6; i++) {
            float an = rot + (float)i * juce::MathConstants<float>::pi / 3.0f;
            v[i] = c + juce::Point<float>(std::cos(an), std::sin(an)) * nut;
            in[i] = c + juce::Point<float>(std::cos(an), std::sin(an)) * top;
        }
        juce::Path outline;
        outline.startNewSubPath(v[0]);
        for (int i = 1; i < 6; i++) outline.lineTo(v[i]);
        outline.closeSubPath();
        juce::DropShadow(Colour(0xa0000000), 3, { 1, 2 }).drawForPath(g, outline);
        for (int i = 0; i < 6; i++) {
            int j = (i + 1) % 6;
            juce::Path f;
            f.startNewSubPath(v[i]);
            f.lineTo(v[j]);
            f.lineTo(in[j]);
            f.lineTo(in[i]);
            f.closeSubPath();
            auto mid = (v[i] + v[j]) * 0.5f - c;
            float len = std::sqrt(mid.x * mid.x + mid.y * mid.y);
            juce::Point<float> n(mid.x / len, mid.y / len);
            auto col = chromeAt(n, 0.85f, 0.9f + 0.2f * rv.next());
            juce::ColourGradient fg(col.brighter(0.08f), in[i].x, in[i].y, col.darker(0.25f), v[j].x, v[j].y, false);
            g.setGradientFill(fg);
            g.fillPath(f);
            g.setColour(Colour(0x60000000));
            g.strokePath(f, juce::PathStrokeType(0.35f));
        }
        juce::Path topFace;
        topFace.startNewSubPath(in[0]);
        for (int i = 1; i < 6; i++) topFace.lineTo(in[i]);
        topFace.closeSubPath();
        juce::ColourGradient tg(Colour(0xff9da0a5), c.x + LIGHT.x * top, c.y + LIGHT.y * top, Colour(0xff45474b), c.x - LIGHT.x * top,
                                c.y - LIGHT.y * top, false);
        g.setGradientFill(tg);
        g.fillPath(topFace);
        for (int i = 0; i < 3; i++) {
            float an = rv.next() * 6.283f, rr = top * (0.5f + 0.4f * rv.next());
            g.setColour(Colour(0x22ffffff));
            g.drawLine(c.x + std::cos(an) * rr * 0.4f, c.y + std::sin(an) * rr * 0.4f, c.x + std::cos(an) * rr, c.y + std::sin(an) * rr, 0.3f);
        }
        g.setColour(Colour(0x90000000));
        g.strokePath(outline, juce::PathStrokeType(0.5f));
    }
    {
        const float bu = nut * 0.5f;
        juce::ColourGradient bg(Colour(0xffd9dce0), c.x + LIGHT.x * bu, c.y + LIGHT.y * bu, Colour(0xff1d1e20), c.x - LIGHT.x * bu,
                                c.y - LIGHT.y * bu, false);
        bg.addColour(0.35, Colour(0xff8a8d92));
        g.setGradientFill(bg);
        g.fillEllipse(c.x - bu, c.y - bu, 2 * bu, 2 * bu);
        for (int i = 1; i <= 2; i++) {
            float rr = bu * (1.0f - 0.16f * (float)i);
            g.setColour(Colour(0x50000000));
            g.drawEllipse(c.x - rr, c.y - rr + 0.3f, 2 * rr, 2 * rr, 0.45f);
            g.setColour(Colour(0x30ffffff));
            g.drawEllipse(c.x - rr, c.y - rr - 0.2f, 2 * rr, 2 * rr, 0.3f);
        }
        const float hole = bu * 0.52f;
        juce::ColourGradient hg(Colour(0xff000000), c.x - hole * 0.3f, c.y - hole * 0.3f, Colour(0xff26272a), c.x + hole, c.y + hole, true);
        g.setGradientFill(hg);
        g.fillEllipse(c.x - hole, c.y - hole, 2 * hole, 2 * hole);
    }
}

void toggleBat(juce::Graphics &g, juce::Point<float> c, juce::Point<float> tilt, float length, juce::uint32 variant)
{
    Rng rv(variant * 40503u + 3u);
    auto tip = c + tilt * length;
    auto d = tip - c;
    float L = std::sqrt(d.x * d.x + d.y * d.y);
    const float w0 = length * 0.17f, w1 = length * 0.11f, ball = length * 0.2f;
    juce::Point<float> ax = L > 0.5f ? juce::Point<float>(d.x / L, d.y / L) : juce::Point<float>(0.0f, -1.0f);
    juce::Point<float> nx(-ax.y, ax.x);
    {
        juce::Point<float> sh(-LIGHT.x * length * 0.55f, -LIGHT.y * length * 0.55f);
        for (int i = 0; i < 5; i++) {
            float k = (float)i;
            g.setColour(Colour(0xff000000).withAlpha(0.13f - 0.02f * k));
            juce::Path s;
            s.startNewSubPath(c);
            s.lineTo(tip + sh * (0.6f + 0.1f * k));
            g.strokePath(s, juce::PathStrokeType(w0 * (1.4f + 0.45f * k), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        auto bs = tip + sh * 0.75f;
        g.setColour(Colour(0x50000000));
        g.fillEllipse(bs.x - ball * 1.3f, bs.y - ball * 1.1f, ball * 2.6f, ball * 2.2f);
    }
    if (L > 0.5f) {
        juce::Path rod;
        rod.startNewSubPath(c + nx * w0);
        rod.lineTo(tip + nx * w1);
        rod.lineTo(tip - nx * w1);
        rod.lineTo(c - nx * w0);
        rod.closeSubPath();
        float side = nx.x * LIGHT.x + nx.y * LIGHT.y;
        auto lit = side > 0 ? 1.0f : -1.0f;
        auto mid = (c + tip) * 0.5f;
        juce::ColourGradient cg(Colour(0xff1b1c1e), mid.x + nx.x * w0 * lit, mid.y + nx.y * w0 * lit, Colour(0xff1b1c1e), mid.x - nx.x * w0 * lit,
                                mid.y - nx.y * w0 * lit, false);
        cg.addColour(0.12, Colour(0xff8c9096));
        cg.addColour(0.26, Colour(0xfff6f8fa));
        cg.addColour(0.38, Colour(0xffa5a9ae));
        cg.addColour(0.62, Colour(0xff3b3d40));
        cg.addColour(0.84, Colour(0xff6f7277));
        g.setGradientFill(cg);
        g.fillPath(rod);
        juce::ColourGradient lg(Colour(0x40000000), c.x, c.y, Colour(0x00000000), tip.x, tip.y, false);
        g.setGradientFill(lg);
        g.fillPath(rod);
        g.setColour(Colour(0x70000000));
        g.strokePath(rod, juce::PathStrokeType(0.4f));
        for (int i = 0; i < 2; i++) {
            float t0 = 0.2f + 0.6f * rv.next(), off = rv.bi() * w1 * 0.6f;
            auto p0 = c + d * t0 + nx * off;
            g.setColour(Colour(0x30ffffff));
            g.drawLine(p0.x, p0.y, p0.x + ax.x * 2.5f, p0.y + ax.y * 2.5f, 0.25f);
        }
    }
    {
        juce::ColourGradient sg(Colour(0xffe9ecef), tip.x + LIGHT.x * ball * 0.45f, tip.y + LIGHT.y * ball * 0.45f, Colour(0xff16171a),
                                tip.x - LIGHT.x * ball * 1.1f, tip.y - LIGHT.y * ball * 1.1f, true);
        sg.addColour(0.35, Colour(0xff8e9298));
        sg.addColour(0.7, Colour(0xff35373b));
        g.setGradientFill(sg);
        g.fillEllipse(tip.x - ball, tip.y - ball, 2 * ball, 2 * ball);
        juce::Path rim;
        rim.addCentredArc(tip.x, tip.y, ball - 0.35f, ball - 0.35f, 0.0f, 1.9f, 3.6f, true);
        g.setColour(Colour(0x55c8ccd2));
        g.strokePath(rim, juce::PathStrokeType(0.6f));
        auto hs = tip + LIGHT * (ball * 0.42f);
        juce::ColourGradient hg(Colour(0xf0ffffff), hs.x, hs.y, Colour(0x00ffffff), hs.x + ball * 0.5f, hs.y, true);
        g.setGradientFill(hg);
        g.fillEllipse(hs.x - ball * 0.5f, hs.y - ball * 0.5f, ball, ball);
        g.setColour(Colour(0xffffffff));
        g.fillEllipse(hs.x - ball * 0.13f, hs.y - ball * 0.1f, ball * 0.26f, ball * 0.2f);
        g.setColour(Colour(0x90000000));
        g.drawEllipse(tip.x - ball, tip.y - ball, 2 * ball, 2 * ball, 0.4f);
        if (rv.next() < 0.4f) {
            g.setColour(Colour(0x14ffffff));
            g.fillEllipse(tip.x - ball * 0.6f + rv.bi() * ball * 0.2f, tip.y - ball * 0.2f, ball * 1.0f, ball * 0.8f);
        }
    }
}

/* ------------------------------------------------------------------------------------------------ cables --- */
Colour cableColour(int i)
{
    static const juce::uint32 c[NCABLECOLOURS] = { 0xff28c8d2, 0xffd7d7d4, 0xff96989b, 0xff46464a, 0xff1e1e20 };
    return Colour(c[((i % NCABLECOLOURS) + NCABLECOLOURS) % NCABLECOLOURS]);
}

void plug(juce::Graphics &g, juce::Point<float> p, Colour c)
{
    g.setColour(Colour(0x6e000000));
    g.fillEllipse(p.x - 8.0f + 3.0f, p.y - 8.0f + 4.0f, 16.0f, 16.0f);
    juce::ColourGradient pg(c.brighter(0.35f), p.x - 4.0f, p.y - 5.0f, c.darker(0.5f), p.x + 6.0f, p.y + 7.0f, true);
    g.setGradientFill(pg);
    g.fillEllipse(p.x - 7.5f, p.y - 7.5f, 15.0f, 15.0f);
    g.setColour(c.darker(0.4f));
    g.drawEllipse(p.x - 7.5f, p.y - 7.5f, 15.0f, 15.0f, 0.8f);
    g.setColour(c.brighter(0.6f).withAlpha(0.7f));
    g.fillEllipse(p.x - 4.0f, p.y - 5.0f, 3.5f, 3.5f);
    /* the plug's grip: rings */
    g.setColour(Colour(0x30000000));
    g.drawEllipse(p.x - 5.0f, p.y - 5.0f, 10.0f, 10.0f, 0.6f);
}

void cable(juce::Graphics &g, juce::Point<float> a, juce::Point<float> b, Colour c, float sag, bool body)
{
    if (body) {
        float mx = (a.x + b.x) * 0.5f;
        float my = juce::jmax(a.y, b.y) + std::abs(a.x - b.x) * 0.22f + sag;
        juce::Path p;
        p.startNewSubPath(a);
        p.quadraticTo(mx, my, b.x, b.y);
        juce::Path sh(p);
        sh.applyTransform(juce::AffineTransform::translation(6.0f, 10.0f));
        g.setColour(Colour(0x50000000));
        g.strokePath(sh, juce::PathStrokeType(7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(c.darker(0.25f));
        g.strokePath(p, juce::PathStrokeType(5.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(c);
        g.strokePath(p, juce::PathStrokeType(4.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        juce::Path hl(p);
        hl.applyTransform(juce::AffineTransform::translation(-1.1f, -1.4f));
        g.setColour(c.brighter(0.7f).withAlpha(0.55f));
        g.strokePath(hl, juce::PathStrokeType(1.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    plug(g, a, c);
    plug(g, b, c);
}

void waveIcon(juce::Graphics &g, float x, float y, const juce::String &t, float s)
{
    const float w = 9.0f * s, h = 6.0f * s;
    juce::Path p;
    auto pts = [&](std::initializer_list<std::pair<float, float>> l) {
        bool first = true;
        for (auto &q : l) {
            juce::Point<float> pt(x - w / 2 + w * q.first, y + h / 2 * q.second);
            if (first) p.startNewSubPath(pt), first = false;
            else p.lineTo(pt);
        }
    };
    if (t == "sine" || t == "rnd") {
        for (int i = 0; i <= 16; i++) {
            float u = (float)i / 16.0f;
            float v = t == "sine" ? std::sin(u * 6.2832f) : (std::sin(u * 9.0f) * 0.6f + std::sin(u * 23.0f) * 0.4f);
            juce::Point<float> pt(x - w / 2 + w * u, y - h / 2 * v);
            if (i == 0) p.startNewSubPath(pt);
            else p.lineTo(pt);
        }
    } else if (t == "tri") pts({ { 0, 1 }, { .5f, -1 }, { 1, 1 } });
    else if (t == "saw") pts({ { 0, 1 }, { 1, -1 }, { 1, 1 } });
    else if (t == "sq") pts({ { 0, 1 }, { 0, -1 }, { .5f, -1 }, { .5f, 1 }, { 1, 1 } });
    else if (t == "pul") pts({ { 0, 1 }, { 0, -1 }, { .22f, -1 }, { .22f, 1 }, { 1, 1 } });
    else if (t == "ramp") pts({ { 0, -1 }, { 1, 1 }, { 1, -1 } });
    else if (t == "stair") pts({ { 0, 1 }, { 0, .3f }, { .33f, .3f }, { .33f, -.3f }, { .66f, -.3f }, { .66f, -1 }, { 1, -1 } });
    g.setColour(LINE);
    g.strokePath(p, juce::PathStrokeType(0.75f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

} // namespace mz_art
