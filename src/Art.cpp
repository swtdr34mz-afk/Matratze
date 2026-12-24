/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MATRATZE) */
#include "Art.h"
#include "BinaryData.h"
#include <cmath>
#include <vector>
#include "../common/SwtdPicture.h"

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
    Image img = swtd::picture(Image::ARGB, juce::jmax(1, S), juce::jmax(1, S), true);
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

constexpr float PLUG_LIFT = 11.0f;   /* (how far up the picture a plug's top stands over its jack) */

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
/* ------------------------------------------------------------------------------------- knobs and jacks --- */
/* lit, not painted: each point's surface direction (normal) against the lamp up left, a little in front, and the
 * room reflected in the glossy parts. Made at twice the pixels and scaled down (smooth flutes and rings). */
namespace {
struct V3 { float x, y, z; };
inline V3 nrm(float x, float y, float z) { float n = std::sqrt(x * x + y * y + z * z) + 1e-9f; return { x / n, y / n, z / n }; }
const V3 LMP = nrm(-0.5f, -0.75f, 1.1f);
const V3 HV = nrm(LMP.x, LMP.y, LMP.z + 1.0f);
inline float dot3(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float smoothstep(float e0, float e1, float x) { float t = clamp01((x - e0) / (e1 - e0)); return t * t * (3.0f - 2.0f * t); }
float envRefl(V3 n)
{
    float rx = 2 * n.z * n.x, ry = 2 * n.z * n.y, rz = 2 * n.z * n.z - 1;
    float up = clamp01(-ry * 0.6f + rz * 0.5f + 0.3f);
    float lamp = std::exp(-((rx - LMP.x) * (rx - LMP.x) + (ry - LMP.y) * (ry - LMP.y) + (rz - LMP.z) * (rz - LMP.z)) / 0.05f);
    float win = std::exp(-((rx + 0.1f) * (rx + 0.1f) + (ry + 0.9f) * (ry + 0.9f)) / 0.02f) * 0.4f;
    return 0.08f + 0.35f * up + 1.6f * lamp + win;
}
/* a picture made at twice the size, pixel by pixel (r, g, b 0..1, body coverage 0/1, shadow 0..1), scaled down */
template <typename F>
Image lit(int S, F f)
{
    const int S2 = S * 2;
    Image img = swtd::picture(Image::ARGB, juce::jmax(1, S2), juce::jmax(1, S2), true);
    {
        juce::Image::BitmapData bd(img, juce::Image::BitmapData::writeOnly);
        const float c = (float)S2 * 0.5f;
        for (int y = 0; y < S2; y++)
            for (int x = 0; x < S2; x++) {
                float r = 0, g = 0, b = 0, body = 0, sh = 0;
                f(((float)x - c + 0.5f) * 0.5f, ((float)y - c + 0.5f) * 0.5f, r, g, b, body, sh);
                float a = body + sh * (1.0f - body);
                auto *p = (juce::PixelARGB *)bd.getPixelPointer(x, y);
                p->setARGB(u8(a * 255.0f), u8(clamp01(r) * 255.0f * body), u8(clamp01(g) * 255.0f * body), u8(clamp01(b) * 255.0f * body));
            }
    }
    return img.rescaled(juce::jmax(1, S), juce::jmax(1, S), juce::Graphics::highResamplingQuality);
}
} // namespace

float knobLift(float r) { return r * 0.30f; }
juce::Point<float> knobTop(float r, juce::uint32 seed)
{
    /* where the knob's top sits over its foot (as knob() draws it, in the same units as r): higher or lower, a hair askew */
    Rng R(seed);
    float h = knobLift(r) * (0.9f + 0.2f * R.next());
    float tx = (R.next() - 0.5f) * 0.07f * r, ty = (R.next() - 0.5f) * 0.05f * r;
    return { tx, -h * 0.5f + ty - knobLift(r) * 0.5f };
}

Image knob(float rFull, char kind, juce::uint32 seed, float use)
{
    /* a tall Moog knob seen a little from the front: glossy black fluted skirt whose side shows below its top, a
     * narrow top ring, a big spun-aluminium cap (a pointer knob: a smaller cap).
     * Eight years on stage and in the studio (use: 0 rarely touched .. 1 turned every day): each sits a little
     * differently (pushed further down or not, a hair askew on its shaft), the flutes' crests rubbed glossy where the
     * fingers grip, dust and grime in the grooves, the cap dulled and greasy where it is touched, fine scratches,
     * a fingerprint; the rarely used ones dusty but crisp. */
    Rng R(seed);
    const float rr = rFull;
    const int pad = (int)(rr * 0.8f);
    const int S = (int)(2.0f * rr + 2.0f * (float)pad);
    const float h = knobLift(rr) * (0.9f + 0.2f * R.next());            /* (how far down it was pushed) */
    const float tiltX = (R.next() - 0.5f) * 0.07f * rr;                 /* (a hair askew: the top off its foot) */
    const float tiltY = (R.next() - 0.5f) * 0.05f * rr;
    const float nfl = kind == 'c' ? 18.0f : 14.0f;
    const float ph = R.next() * 6.28f;
    const float capr = rr * (kind == 'c' ? 0.74f : kind == 's' ? 0.42f : 0.8f);
    const float bright = 0.96f + 0.08f * R.next();
    const float wear = juce::jlimit(0.0f, 1.0f, use * (0.75f + 0.5f * R.next()));
    const float dust = (1.0f - use) * (0.6f + 0.4f * R.next());
    std::vector<float> rings((size_t)(capr * 2.0f) + 8);
    {
        Rng rn(seed + 77u);
        float prev = 0;
        for (auto &v : rings) { float n = (rn.next() + rn.next() + rn.next() - 1.5f) * 1.4f; v = (n + prev) * 0.5f; prev = n; }
    }
    /* the cap's history: grease (where the thumb rests), a fingerprint, scratches (short arcs and lines) */
    const float gx = (R.next() - 0.5f) * capr * 0.6f, gy = (R.next() - 0.3f) * capr * 0.6f, gr = capr * (0.45f + 0.3f * R.next());
    const bool print = R.next() < 0.35f + 0.5f * use;
    const float fx = (R.next() - 0.5f) * capr * 0.8f, fy = (R.next() - 0.5f) * capr * 0.8f;
    struct Scratch { float x0, y0, x1, y1; };
    std::vector<Scratch> scr;
    int nscr = (int)(1 + use * 5.0f * R.next() + R.next() * 2.0f);
    for (int k = 0; k < nscr; k++) {
        float a = R.next() * 6.283f, rad = capr * (0.2f + 0.7f * R.next()), l = capr * (0.15f + 0.35f * R.next()), b = a + (R.next() - 0.5f) * 1.2f;
        float x0 = std::cos(a) * rad, y0 = std::sin(a) * rad;
        scr.push_back({ x0, y0, x0 + std::cos(b) * l, y0 + std::sin(b) * l });
    }
    auto noise = [](float x, float y, juce::uint32 sd) {   /* (smooth value noise, for grime and grease) */
        int xi = (int)std::floor(x), yi = (int)std::floor(y);
        float fx_ = x - (float)xi, fy_ = y - (float)yi;
        auto hs = [sd](int a, int b) { juce::uint32 h_ = (juce::uint32)a * 374761393u + (juce::uint32)b * 668265263u + sd * 2246822519u; h_ = (h_ ^ (h_ >> 13)) * 1274126177u; return (float)((h_ ^ (h_ >> 16)) & 0xffff) / 65535.0f; };
        fx_ = fx_ * fx_ * (3 - 2 * fx_); fy_ = fy_ * fy_ * (3 - 2 * fy_);
        float a = hs(xi, yi), b = hs(xi + 1, yi), c = hs(xi, yi + 1), d = hs(xi + 1, yi + 1);
        return a + (b - a) * fx_ + (c - a) * fy_ + (a - b - c + d) * fx_ * fy_;
    };
    const float ns = 6.0f / rr;   /* (grime's grain: a few blotches a knob) */
    return lit(S, [&](float dx, float dy, float &cr, float &cg, float &cb, float &body, float &sh) {
        const float tdx = dx - tiltX;
        const float ty = dy + h * 0.5f - tiltY;
        const float td = std::hypot(tdx, ty), tth = std::atan2(ty, tdx);
        const float rtop = rr * 0.95f * (1.0f + 0.045f * std::abs(std::cos(tth * nfl * 0.5f + ph)) - 0.03f);
        const bool top = td <= rtop;
        const float footy = h * 0.5f + std::sqrt(juce::jmax(0.0f, rr * rr - dx * dx));
        const bool side = !top && std::abs(dx) < rr && dy < footy && dy > -h * 0.5f + tiltY;
        float v = 0, tintR = 1.0f, tintB = 1.03f;
        if (side) {
            float a = std::asin(juce::jlimit(-1.0f, 1.0f, dx / rr));
            float flute = std::sin(a * nfl * 0.5f + ph);
            V3 n = nrm(std::sin(a) - 0.6f * flute, 0.25f, std::cos(a));
            float sd = juce::jmax(0.0f, dot3(n, LMP)), shh = juce::jmax(0.0f, dot3(n, HV));
            /* crests rubbed glossy by the fingers; grime and dust settled in the grooves, more toward the foot */
            float crest = clamp01(std::cos(a * nfl * 0.5f + ph) * 1.5f);
            float low = smoothstep(-h * 0.5f, footy, dy);
            float grime = clamp01(1.0f - crest) * (0.35f * dust + 0.15f * wear) * (0.4f + 0.6f * low) * (0.6f + 0.8f * noise(dx * ns, dy * ns, seed));
            v = 0.03f + 0.05f * sd + (0.7f + 0.5f * wear * crest) * std::pow(shh, 18.0f - 6.0f * wear * crest) + 0.06f * std::pow(shh, 4.0f);
            v *= 0.75f + 0.25f * smoothstep(footy, -h * 0.5f, dy);
            v = v * (1.0f - grime) + grime * 0.16f;
            tintR = 1.0f + grime * 0.08f;
        } else if (top && td > capr) {
            float tt = clamp01((td - capr) / (rr * 0.96f - capr));
            float ux = tdx / (td + 1e-6f), uy = ty / (td + 1e-6f);
            float fl = -std::sin(tth * nfl + ph) * 0.4f * tt;
            V3 n = nrm(ux * (0.25f + 0.9f * tt * tt) - uy * fl, uy * (0.25f + 0.9f * tt * tt) + ux * fl, 1.0f);
            float rd = juce::jmax(0.0f, dot3(n, LMP)), rh = juce::jmax(0.0f, dot3(n, HV));
            /* the top ring: polished smooth by thumbs on the used ones, dust in the flutes' ends on the others */
            float valley = clamp01(-std::cos(tth * nfl + ph)) * tt;
            v = 0.035f + 0.05f * rd + (0.7f + 0.4f * wear) * std::pow(rh, 40.0f - 15.0f * wear) + 0.08f * std::pow(rh, 6.0f) + envRefl(n) * 0.02f;
            float dg = valley * dust * 0.5f * (0.5f + noise(tdx * ns * 2, ty * ns * 2, seed + 3));
            v = v * (1 - dg) + dg * 0.2f;
        } else if (top) {
            float t_ = td / capr, chamf = smoothstep(0.9f, 0.99f, t_);
            float ux = tdx / (td + 1e-6f), uy = ty / (td + 1e-6f);
            V3 n = nrm(ux * 0.85f * chamf, uy * 0.85f * chamf, 1.0f);
            float thh = -uy * HV.x + ux * HV.y;
            float s_ = std::sqrt(clamp01(1.0f - thh * thh));
            float ringv = rings[(size_t)juce::jlimit(0, (int)rings.size() - 1, (int)(td * 2.0f))] * 0.014f;
            float litv = juce::jlimit(-1.0f, 1.0f, -(tdx * HV.x + ty * HV.y) / capr);
            float cd = juce::jmax(0.0f, dot3(n, LMP));
            /* grease where it is touched: the brushed sheen blurred, a dull haze over it */
            float gd = std::hypot(tdx - gx, ty - gy) / gr;
            float grease = wear * clamp01(1.0f - gd) * (0.55f + 0.45f * noise(tdx * ns * 3, ty * ns * 3, seed + 9));
            float aniso = std::pow(s_, 40.0f - 30.0f * grease);
            float al = 0.5f + 0.1f * cd + (0.38f - 0.18f * grease) * aniso + 0.12f * std::pow(s_, 5.0f) + ringv - 0.06f * t_ + 0.12f * litv + 0.05f * grease;
            if (print) {   /* a fingerprint's ridges, faint */
                float pd = std::hypot(tdx - fx, (ty - fy) * 1.25f);
                float pm = clamp01(1.0f - pd / (capr * 0.42f));
                al += pm * pm * 0.05f * std::sin(pd * 2.2f * 25.0f / rr) * (0.4f + wear);
            }
            for (auto &k : scr) {   /* scratches catch the lamp */
                float vx = k.x1 - k.x0, vy = k.y1 - k.y0, l2 = vx * vx + vy * vy;
                float u = juce::jlimit(0.0f, 1.0f, ((tdx - k.x0) * vx + (ty - k.y0) * vy) / (l2 + 1e-6f));
                float dd = std::hypot(tdx - (k.x0 + vx * u), ty - (k.y0 + vy * u));
                if (dd < 0.6f) al += (0.6f - dd) * 0.18f * (0.5f + 0.5f * std::abs(vx * HV.y - vy * HV.x) / std::sqrt(l2 + 1e-6f));
            }
            float chs = std::pow(juce::jmax(0.0f, dot3(n, HV)), 25.0f - 10.0f * wear);   /* (the bevel's edge worn round on used ones) */
            v = (al * (1 - chamf) + chamf * (0.22f + 0.9f * chs)) * bright * (1.0f - 0.08f * dust);
            tintR = 1.0f + 0.03f * grease;
            tintB = 1.03f - 0.03f * grease;
        }
        cr = v * tintR; cg = v * 1.01f; cb = v * tintB;
        body = (top || side) ? 1.0f : 0.0f;
        float sdist = std::hypot(dx - rr * 0.2f, dy - h * 0.5f - rr * 0.25f);
        float s1 = std::pow(clamp01(1.0f - (sdist - rr * 0.8f) / (rr * 0.7f)), 1.5f) * 0.6f;
        float cdist = std::hypot(dx, (dy - h * 0.5f) / 0.95f);
        sh = juce::jmax(s1, clamp01(1.0f - (cdist - rr) / (rr * 0.1f)) * 0.8f);
    });
}

Image toggle(float u, float pos, juce::uint32 seed)
{
    /* a real bat-handle toggle, lit like the knobs: a washer and a chrome hex nut on a threaded bushing, the polished
     * lever rising out of it (3-D: thrown to its side or upright), a ball at its end, its shadow on the panel.
     * u: pixels a unit; pos: -1 .. 1 (left, middle, right). Seen a little from the front, like the knobs. */
    Rng R(seed);
    const float rot = R.next() * juce::MathConstants<float>::pi / 3.0f;
    const float nut = 8.2f * u, washer = nut * 1.3f;
    const int S = (int)(64.0f * u);
    const float tilt = 0.55f;                                  /* (height on the picture: y - z * tilt) */
    /* the lever in 3-D: from the bushing's top to the tip; thrown 52 degrees to the side, or upright */
    const float base_z = 3.0f * u, len = 16.0f * u;
    const float ang = pos * juce::degreesToRadians(52.0f);
    const float bx = 0, by = 0, bz = base_z;
    const float tx = std::sin(ang) * len, ty = -0.12f * len * (1.0f - std::abs(pos)) , tz = base_z + std::cos(ang) * len;
    const float r0 = 1.9f * u, r1 = 2.6f * u, ball = 2.6f * u;   /* (a bat: wider toward its end, the end rounded) */
    auto proj = [&](float x, float y, float z) { return juce::Point<float>(x, y - z * tilt); };
    const auto P0 = proj(bx, by, bz), P1 = proj(tx, ty, tz);
    const auto S0 = juce::Point<float>(bx - LMP.x / LMP.z * bz, by - LMP.y / LMP.z * bz);   /* (where the light throws them) */
    const auto S1 = juce::Point<float>(tx - LMP.x / LMP.z * tz, ty - LMP.y / LMP.z * tz);
    auto segDist = [](juce::Point<float> p, juce::Point<float> a, juce::Point<float> b, float &t) {
        auto ab = b - a;
        float l2 = ab.x * ab.x + ab.y * ab.y;
        t = l2 > 1e-6f ? juce::jlimit(0.0f, 1.0f, ((p.x - a.x) * ab.x + (p.y - a.y) * ab.y) / l2) : 0.0f;
        return p.getDistanceFrom(a + ab * t);
    };
    return lit(S, [&](float dx, float dy, float &cr, float &cg, float &cb, float &body, float &sh) {
        juce::Point<float> p(dx, dy);
        float v = 0;
        body = 0;
        /* the panel's shadow: the washer's, the lever's and the ball's, softly */
        float st;
        float sdl = segDist(p, S0, S1, st);
        float swr = juce::jmax(0.0f, 1.0f - (sdl - (r0 + (r1 - r0) * st)) / (2.5f * u));
        float sball = juce::jmax(0.0f, 1.0f - (p.getDistanceFrom(S1) - ball) / (3.0f * u));
        float swash = juce::jmax(0.0f, 1.0f - (std::hypot(dx - 1.2f * u, dy - 2.0f * u) - washer) / (2.0f * u));
        sh = juce::jmax(juce::jmax(swr * 0.45f, sball * 0.45f), swash * 0.6f);
        /* the washer and the hex nut */
        float d = std::hypot(dx, dy), th = std::atan2(dy, dx);
        const float sixth = juce::MathConstants<float>::pi / 3.0f;
        float rel = th - rot;
        rel -= std::floor(rel / sixth) * sixth;
        float hexd = d * std::cos(rel - sixth * 0.5f);
        if (d <= washer) {
            float ww = clamp01((d - nut * 0.9f) / (washer - nut * 0.9f));
            V3 n = nrm(dx / (d + 1e-6f) * 0.25f * ww, dy / (d + 1e-6f) * 0.25f * ww, 1.0f);
            float hh = juce::jmax(0.0f, dot3(n, HV));
            v = 0.32f + 0.2f * juce::jmax(0.0f, dot3(n, LMP)) + 0.5f * std::pow(hh, 30.0f) + 0.03f * std::sin(d / u * 7.0f);
            body = 1;
        }
        if (hexd <= nut) {
            float face = std::floor((th - rot) / sixth);
            float fa = rot + face * sixth + sixth * 0.5f;
            float bev = smoothstep(0.7f, 0.95f, hexd / nut);
            V3 n = nrm(std::cos(fa) * bev, std::sin(fa) * bev, 1.0f);
            float hh = juce::jmax(0.0f, dot3(n, HV));
            v = 0.4f + 0.22f * juce::jmax(0.0f, dot3(n, LMP)) + 0.75f * std::pow(hh, 28.0f) + envRefl(n) * 0.12f;
            body = 1;
        }
        if (d <= nut * 0.52f) {   /* the threaded bushing */
            v = 0.42f + 0.25f * juce::jlimit(-1.0f, 1.0f, -(dx * LMP.x + dy * LMP.y) / (nut * 0.52f)) + 0.1f * std::sin(d / u * 5.0f);
            if (d <= nut * 0.3f) v = 0.05f;
        }
        /* the lever: a tapered polished rod, then the ball */
        float t;
        float dl = segDist(p, P0, P1, t);
        float rad = r0 + (r1 - r0) * t;
        if (dl <= rad) {
            auto ax = P1 - P0;
            float L = ax.getDistanceFromOrigin() + 1e-6f;
            juce::Point<float> nn(-ax.y / L, ax.x / L);
            float side = ((p.x - P0.x) * nn.x + (p.y - P0.y) * nn.y) / rad;   /* -1 .. 1 across the rod */
            V3 n = nrm(nn.x * side, nn.y * side, std::sqrt(juce::jmax(0.0f, 1.0f - side * side)));
            float hh = juce::jmax(0.0f, dot3(n, HV));
            v = 0.3f + 0.2f * juce::jmax(0.0f, dot3(n, LMP)) + 1.0f * std::pow(hh, 30.0f) + envRefl(n) * 0.3f - 0.12f * std::abs(side);
            body = 1;
        }
        float db = p.getDistanceFrom(P1);
        if (db <= ball) {
            float zx = (dx - P1.x) / ball, zy = (dy - P1.y) / ball;
            V3 n = nrm(zx, zy, std::sqrt(juce::jmax(0.0f, 1.0f - zx * zx - zy * zy)));
            float hh = juce::jmax(0.0f, dot3(n, HV));
            v = 0.3f + 0.2f * juce::jmax(0.0f, dot3(n, LMP)) + 1.2f * std::pow(hh, 40.0f) + envRefl(n) * 0.3f;
            body = 1;
        }
        cr = v; cg = v * 1.005f; cb = v * 1.02f;
    });
}

Image jack(float rr, juce::uint32 seed)
{
    /* a chrome hex nut on a threaded bushing, the deep hole in it */
    Rng R(seed);
    const float rot = R.next() * juce::MathConstants<float>::pi / 3.0f;
    const int pad = (int)(rr * 0.6f);
    const int S = (int)(2.0f * rr + 2.0f * (float)pad);
    return lit(S, [&](float dx, float dy, float &cr, float &cg, float &cb, float &body, float &sh) {
        const float sixth = juce::MathConstants<float>::pi / 3.0f;
        float d = std::hypot(dx, dy), th = std::atan2(dy, dx);
        float rel = th - rot;
        rel -= std::floor(rel / sixth) * sixth;
        float hexd = d * std::cos(rel - sixth * 0.5f);
        float face = std::floor((th - rot) / sixth);
        float fa = rot + face * sixth + sixth * 0.5f;
        float bev = smoothstep(0.78f, 0.95f, hexd / rr);
        V3 n = nrm(std::cos(fa) * bev * 0.9f, std::sin(fa) * bev * 0.9f, 1.0f);
        float diff = juce::jmax(0.0f, dot3(n, LMP)), hh = juce::jmax(0.0f, dot3(n, HV));
        float v = 0.38f + 0.25f * diff + 0.7f * std::pow(hh, 30.0f) + envRefl(n) * 0.12f;
        if (d <= rr * 0.55f) v = 0.35f + 0.25f * juce::jlimit(-1.0f, 1.0f, -(dx * LMP.x + dy * LMP.y) / (rr * 0.55f)) + 0.08f * std::sin(d * 2.2f * 25.0f / rr);
        if (d <= rr * 0.36f) v = 0.02f + 0.06f * clamp01((dx * LMP.x + dy * LMP.y) / (rr * 0.36f));
        cr = v; cg = v * 1.005f; cb = v * 1.02f;
        body = hexd <= rr * 0.95f ? 1.0f : 0.0f;
        float sd = std::hypot(dx - rr * 0.12f, dy - rr * 0.2f);
        sh = std::pow(clamp01(1.0f - (sd - rr * 0.85f) / (rr * 0.4f)), 1.5f) * 0.5f;
    });
}

/* a grain per pixel, -1..1 (the same for the same pixel and seed) */
static float grain(float x, float y, juce::uint32 seed)
{
    juce::uint32 h = (juce::uint32)(int)std::floor(x) * 73856093u ^ (juce::uint32)(int)std::floor(y) * 19349663u ^ seed * 83492791u;
    h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
    return (float)(h & 0xffffu) / 32767.5f - 1.0f;
}

Image button(float w, bool lit, juce::uint32 seed)
{
    Rng R(seed);
    const float age = 0.9f + 0.12f * R.next();   /* (each cap a little differently worn) */
    /* eight years of use (7.12.): the rubber's grain, the middle polished smooth where the finger lands (a little
     * off centre, each cap elsewhere), grime in the edge's crease, the colour a touch faded on some */
    const float px = (R.next() - 0.5f) * w * 0.18f, py = (R.next() - 0.5f) * w * 0.18f, grime = 0.6f + 0.6f * R.next();
    const float fade = 0.9f + 0.1f * R.next();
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
        s *= 1.0f + 0.05f * grain(dx, dy, seed) + 0.03f * grain(dx * 0.35f, dy * 0.35f, seed + 7u);
        float crease = clamp01(1.0f - (-sdf) / (w * 0.10f)) * clamp01(-sdf / (w * 0.02f));
        s *= 1.0f - 0.22f * grime * crease;
        float polish = std::exp(-(std::pow(dx - px, 2.0f) + std::pow(dy - py, 2.0f)) / std::pow(hw * 0.42f, 2.0f)) * clamp01(-sdf / (w * 0.08f));
        cr = 40.0f * k * s * fade + 60.0f * k * (1.0f - fade); cg = 225.0f * k * s * fade; cb = 235.0f * k * s * fade;
        cr += 26.0f * polish * age; cg += 30.0f * polish * age; cb += 30.0f * polish * age;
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

/* a plug standing in its jack (seen a little from the front: its side shows), its top higher up the picture */
static void plugBody(juce::Graphics &g, juce::Point<float> p)
{
    const float pr = 4.6f, lift = PLUG_LIFT;
    auto t = p.translated(0.0f, -lift);
    juce::Path body;
    body.addRectangle(p.x - pr, t.y, pr * 2.0f, lift);
    body.addEllipse(p.x - pr, p.y - pr * 0.45f, pr * 2.0f, pr * 0.9f);
    juce::ColourGradient bg(Colour(0xff4a4a50), p.x - pr, p.y, Colour(0xff0c0c0d), p.x + pr, p.y, false);
    bg.addColour(0.18, Colour(0xff6e6e76));
    bg.addColour(0.32, Colour(0xff1c1c1f));
    bg.addColour(0.8, Colour(0xff121214));
    g.setGradientFill(bg);
    g.fillPath(body);
    for (int k = 0; k < 5; k++) {   /* the grip's rings */
        float yy = p.y - lift * (0.2f + 0.11f * (float)k);
        juce::Path arc;
        arc.addCentredArc(p.x, yy, pr, pr * 0.45f, 0.0f, juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi * 3.0f, true);
        g.setColour(Colour(0xc0060607));
        g.strokePath(arc, juce::PathStrokeType(0.5f));
    }
    g.setColour(Colour(0xff26262a));
    g.fillEllipse(t.x - pr, t.y - pr * 0.45f, pr * 2.0f, pr * 0.9f);
}

void plug(juce::Graphics &g, juce::Point<float> p, Colour c)
{
    juce::ignoreUnused(c);
    plugBody(g, p);
}

/* the cable's way: out of each boot along the plug's axis (leaning toward the other end), then a wide bend into
 * the hanging arc - one smooth line, no corner where boot and cable meet */
static std::vector<juce::Point<float>> cablePath(juce::Point<float> a, juce::Point<float> b, float sag, int &bootN)
{
    /* a real cable (7.12.: the old curve ran straight down with a kink): a chain of short links with a little
     * stiffness, pinned at both plugs, hanging under gravity - its slack falls to the lowest place, a cable between a
     * jack above and one below sags past the lower plug and comes up into it in a soft U. The boots leave the plugs
     * downward, toward the cable. Same inputs, same shape (it starts from the same guess every time). */
    using P2 = juce::Point<float>;
    auto norm = [](P2 v) { float d = v.getDistanceFromOrigin(); return d > 1e-5f ? v / d : P2(0.0f, 1.0f); };
    const int N = 40;
    const float dist = a.getDistanceFrom(b), slack = sag * 1.15f;
    const float seg = (dist + slack) / (float)(N - 1), bl = juce::jmin(seg, 9.0f);
    const float side = b.x >= a.x ? 1.0f : -1.0f;
    std::vector<P2> p((size_t)N), q((size_t)N);
    for (int i = 0; i < N; i++) {
        float t = (float)i / (float)(N - 1), s = std::sin(3.14159265f * t);
        p[(size_t)i] = a + (b - a) * t + P2(s * slack * 0.3f * side, s * slack * 0.5f);
    }
    q = p;
    auto pin = [&] {
        p[0] = a; p[(size_t)N - 1] = b;
        p[1] = a + norm(p[2] - a + P2(0.0f, seg)) * bl;
        p[(size_t)N - 2] = b + norm(p[(size_t)N - 3] - b + P2(0.0f, seg)) * bl;
    };
    for (int it = 0; it < 120; it++) {
        for (int i = 0; i < N; i++) { P2 v = p[(size_t)i] - q[(size_t)i]; q[(size_t)i] = p[(size_t)i]; p[(size_t)i] += v * 0.9f + P2(0.0f, 0.5f); }
        for (int k = 0; k < 8; k++) {
            pin();
            for (int i = 0; i + 1 < N; i++) {
                P2 d = p[(size_t)i + 1] - p[(size_t)i]; float l = d.getDistanceFromOrigin() + 1e-6f;
                P2 c = d * ((l - seg) / l * 0.5f); p[(size_t)i] += c; p[(size_t)i + 1] -= c;
            }
            for (int i = 0; i + 3 < N; i++) {   /* (stiffness: no sharp folds) */
                P2 d = p[(size_t)i + 3] - p[(size_t)i]; float l = d.getDistanceFromOrigin() + 1e-6f, m = 2.6f * seg;
                if (l < m) { P2 c = d * ((l - m) / l * 0.3f); p[(size_t)i] += c; p[(size_t)i + 3] -= c; }
            }
        }
        pin();
    }
    /* smooth: Catmull-Rom, four points a link; the first link is the boot */
    std::vector<P2> pts;
    const int sub = 4;
    for (int i = 0; i + 1 < N; i++) {
        P2 p0 = p[(size_t)juce::jmax(0, i - 1)], p1 = p[(size_t)i], p2 = p[(size_t)i + 1], p3 = p[(size_t)juce::jmin(N - 1, i + 2)];
        for (int k = 0; k < sub; k++) {
            float t = (float)k / (float)sub, t2 = t * t, t3 = t2 * t;
            pts.push_back((p1 * 2.0f + (p2 - p0) * t + (p0 * 2.0f - p1 * 5.0f + p2 * 4.0f - p3) * t2 + (p1 * 3.0f - p0 - p2 * 3.0f + p3) * t3) * 0.5f);
        }
    }
    pts.push_back(b);
    bootN = sub;
    return pts;
}

void cable(juce::Graphics &g, juce::Point<float> a, juce::Point<float> b, Colour c, float sag, bool bodyShown)
{
    auto at = a.translated(0.0f, -PLUG_LIFT), bt = b.translated(0.0f, -PLUG_LIFT);
    int bootN = 0;
    auto pts = cablePath(at, bt, sag, bootN);
    const int n = (int)pts.size();
    /* shadows: the plugs', and the cable's - further off where it hangs higher (its ends stand up on the plugs) */
    for (auto p : { a, b }) {
        g.setColour(Colour(0x38000000));
        g.fillEllipse(p.x - 1.0f, p.y - 2.0f, 13.0f, 11.0f);
        g.fillEllipse(p.x + 2.0f, p.y + 1.0f, 9.0f, 8.0f);
    }
    if (bodyShown) {
        for (int pass = 0; pass < 3; pass++) {
            juce::Path sp;
            for (int i = 0; i < n; i++) {
                float t = (float)i / (float)(n - 1);
                float hgt = 12.0f + 22.0f * std::sin(juce::MathConstants<float>::pi * t);
                auto q = pts[(size_t)i] + juce::Point<float>(hgt * 0.45f, hgt * 0.8f);
                if (i == 0) sp.startNewSubPath(q); else sp.lineTo(q);
            }
            g.setColour(Colour(0xff000000).withAlpha(0.10f + 0.06f * (float)pass));
            g.strokePath(sp, juce::PathStrokeType(9.0f - 2.5f * (float)pass, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }
    plugBody(g, a);
    plugBody(g, b);
    if (!bodyShown) return;
    /* the cable: one stroke along the whole way (edge, body, the lamp's sheen on its upper side) */
    juce::Path cp;
    for (int i = 0; i < n; i++) { if (i == 0) cp.startNewSubPath(pts[0]); else cp.lineTo(pts[(size_t)i]); }
    const float cw = 4.6f;
    g.setColour(c.darker(0.9f));
    g.strokePath(cp, juce::PathStrokeType(cw * 1.25f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(c);
    g.strokePath(cp, juce::PathStrokeType(cw * 0.92f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    juce::Path hp;
    for (int i = 0; i < n; i++) {
        auto d = pts[(size_t)juce::jmin(n - 1, i + 1)] - pts[(size_t)juce::jmax(0, i - 1)];
        float L = d.getDistanceFromOrigin() + 1e-6f;
        juce::Point<float> nn(-d.y / L, d.x / L);
        if (nn.x * -0.55f + nn.y * -0.83f < 0) nn = -nn;
        auto q = pts[(size_t)i] + nn * (cw * 0.2f);
        if (i == 0) hp.startNewSubPath(q); else hp.lineTo(q);
    }
    g.setColour(c.brighter(0.8f).withAlpha(0.6f));
    g.strokePath(hp, juce::PathStrokeType(cw * 0.22f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    /* the boots: molded black, wide at the plug, narrowing to the cable along the same line */
    for (int end = 0; end < 2; end++) {
        juce::Path boot;
        std::vector<juce::Point<float>> l, r;
        for (int k = 0; k <= bootN; k++) {
            int i = end == 0 ? k : n - 1 - k;
            float u = (float)k / (float)bootN;
            float w = cw * 0.62f + (4.6f * 0.78f - cw * 0.62f) * (1.0f - std::pow(u, 1.4f));
            auto d = pts[(size_t)juce::jmin(n - 1, i + 1)] - pts[(size_t)juce::jmax(0, i - 1)];
            float L = d.getDistanceFromOrigin() + 1e-6f;
            juce::Point<float> nn(-d.y / L, d.x / L);
            l.push_back(pts[(size_t)i] + nn * w);
            r.push_back(pts[(size_t)i] - nn * w);
        }
        boot.startNewSubPath(l[0]);
        for (size_t k = 1; k < l.size(); k++) boot.lineTo(l[k]);
        for (size_t k = r.size(); k-- > 0;) boot.lineTo(r[k]);
        boot.closeSubPath();
        auto p0 = pts[(size_t)(end == 0 ? 0 : n - 1)];
        juce::ColourGradient bg(Colour(0xff55555c), p0.x - 4.0f, p0.y, Colour(0xff111113), p0.x + 4.0f, p0.y, false);
        bg.addColour(0.3, Colour(0xff222225));
        g.setGradientFill(bg);
        g.fillPath(boot);
        for (int k = 1; k <= 3; k++) {   /* its ribs */
            int i = end == 0 ? k * bootN / 4 : n - 1 - k * bootN / 4;
            auto d = pts[(size_t)juce::jmin(n - 1, i + 1)] - pts[(size_t)juce::jmax(0, i - 1)];
            float L = d.getDistanceFromOrigin() + 1e-6f;
            juce::Point<float> nn(-d.y / L, d.x / L);
            float u = (float)(k * bootN / 4) / (float)bootN;
            float w = (cw * 0.62f + (4.6f * 0.78f - cw * 0.62f) * (1.0f - std::pow(u, 1.4f))) * 0.95f;
            g.setColour(Colour(0xd0050506));
            g.drawLine(juce::Line<float>(pts[(size_t)i] + nn * w, pts[(size_t)i] - nn * w), 0.5f);
        }
    }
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
