// Patter: the sound shapers brought over from Gullay (and Three's Company), and Patter's own Space and raindrops.
//   - the filter catalogue: every sst-filters model (Surge, GPL3) and Gullay's Z-Plane, as Gullay offers them
//   - ZPlane: Gullay's morphing filter (one resonant low-pass and six peaking sections, moved in the z-plane)
//   - the seven drives (Warm, Push, Bite, Fuzz, Fold, Rectify, Crush) from Three's Company
//   - Grit: Gullay's crusher (bits, sample rate, mix, tilt, noise, smooth), one channel
//   - Space: a light binaural panner (time and level between the ears, head shadow, height, distance)
//   - Raindrop: Sway's drop running down a window (clings, then slides; wanders sideways)
// Copyright 2026 Otis Kanno. GPL-3.0-or-later.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "sst/filters++.h"

namespace patter
{
namespace sfpp = sst::filtersplusplus;

// ----- filters: what the menu lists. Model 0 is "None"; the last is Gullay's Z-Plane.
struct ZFrame
{
    float f[6], g[6], q[6]; // Hz at 1 kHz, dB, Q
    float lpF{0}, lpQ{0.707f};
};
struct ZDesign
{
    const char *name;
    ZFrame a, b;
};
inline const ZDesign *zDesigns(int &count) // Gullay's, unchanged
{
    static const ZDesign d[] = {
        {"Vowel Ah > Ee", {{730, 1090, 2440, 3400, 150, 9000}, {14, 11, 8, 4, -6, -10}, {7, 8, 9, 9, 0.7f, 0.7f}}, {{270, 2290, 3010, 3700, 150, 9000}, {13, 12, 9, 4, -6, -10}, {7, 9, 10, 9, 0.7f, 0.7f}}},
        {"Vowel Oh > Ah", {{570, 840, 2410, 3300, 150, 9000}, {14, 11, 7, 3, -6, -12}, {7, 8, 9, 9, 0.7f, 0.7f}}, {{730, 1090, 2440, 3400, 150, 9000}, {14, 11, 8, 4, -6, -10}, {7, 8, 9, 9, 0.7f, 0.7f}}},
        {"Vowel Oo > Eh", {{300, 870, 2240, 3200, 150, 9000}, {15, 10, 6, 3, -6, -14}, {7, 8, 9, 9, 0.7f, 0.7f}}, {{530, 1840, 2480, 3500, 150, 9000}, {14, 12, 8, 4, -6, -10}, {7, 9, 9, 9, 0.7f, 0.7f}}},
        {"Phaser Notches", {{180, 520, 1500, 4300, 9000, 13000}, {-24, -24, -24, -24, -12, -6}, {2.5f, 2.5f, 2.5f, 2.5f, 2, 2}}, {{360, 1040, 3000, 8600, 12000, 15000}, {-24, -24, -24, -24, -12, -6}, {2.5f, 2.5f, 2.5f, 2.5f, 2, 2}}},
        {"Comb Shift", {{250, 500, 750, 1000, 1250, 1500}, {9, 9, 8, 8, 7, 7}, {14, 16, 18, 20, 22, 24}}, {{370, 740, 1110, 1480, 1850, 2220}, {9, 9, 8, 8, 7, 7}, {14, 16, 18, 20, 22, 24}}},
        {"Talking Bass", {{180, 420, 1200, 2600, 5200, 9000}, {15, -6, -12, -18, -24, -24}, {3, 1, 1, 1, 1, 1}}, {{900, 1600, 2800, 4200, 7000, 11000}, {14, 4, -6, -14, -20, -24}, {3, 1.5f, 1, 1, 1, 1}}},
        {"Bell Ring", {{300, 828, 1620, 2679, 4002, 5592}, {12, 10, 8, 7, 6, 5}, {25, 25, 25, 25, 25, 25}}, {{520, 1435, 2808, 4644, 6937, 9693}, {12, 10, 8, 7, 6, 5}, {25, 25, 25, 25, 25, 25}}},
        {"Hollow > Bright", {{400, 1000, 2500, 6000, 120, 12000}, {-18, -12, 6, 8, -6, 0}, {1.5f, 1.5f, 2, 2, 0.7f, 1}}, {{250, 700, 3500, 9000, 120, 12000}, {8, -14, -10, 10, 0, 6}, {1.5f, 1.5f, 2, 2, 0.7f, 1}}},
        {"Lowpass > Bandpass", {{60, 150, 400, 1000, 2500, 6000}, {0, 0, 0, 0, 0, 0}, {1, 1, 1, 1, 1, 1}, 1200, 0.9f}, {{60, 150, 400, 1000, 2500, 6000}, {-24, -20, -12, 6, 0, 0}, {0.8f, 0.8f, 1, 2, 1, 1}, 1400, 4.f}},
        {"Resonant Sweep", {{500, 1000, 2000, 4000, 8000, 12000}, {0, 0, 0, 0, 0, 0}, {1, 1, 1, 1, 1, 1}, 250, 6.f}, {{500, 1000, 2000, 4000, 8000, 12000}, {0, 0, 0, 0, 0, 0}, {1, 1, 1, 1, 1, 1}, 6000, 6.f}},
        {"BroadRes", {{80, 160, 320, 2000, 6000, 10000}, {0, 0, 0, 0, 0, 0}, {3, 3, 3, 4, 4, 4}}, {{80, 160, 320, 2000, 6000, 10000}, {-24, -24, -24, 12, 12, 12}, {3, 3, 3, 4, 4, 4}}},
        {"Rubber Hose", {{47, 95, 190, 380, 750, 1500}, {-3, 2, 2, 2, 2, 2}, {4, 5, 5, 5, 5, 5}}, {{47, 95, 190, 380, 750, 1500}, {-24, 12, 12, 12, 11, 10}, {4, 5, 5, 5, 5, 5}}},
        {"Swingshift", {{349, 494, 698, 988, 1397, 1976}, {0, 0, 0, 0, 0, 0}, {8, 8, 8, 8, 8, 8}, 250, 0.7f}, {{349, 494, 698, 988, 1397, 1976}, {12, 12, 11, 10, 8, 6}, {8, 8, 8, 8, 8, 8}}},
        {"500 Up", {{500, 1000, 1500, 2000, 2500, 3000}, {3, -3, 3, -3, 3, -3}, {6, 6, 6, 6, 6, 6}}, {{500, 1000, 1500, 2000, 2500, 3000}, {10, -24, 10, -24, 10, -24}, {6, 6, 6, 6, 6, 6}}},
        {"Odd > Even", {{110, 330, 550, 770, 990, 1210}, {12, 12, 11, 10, 9, 8}, {12, 14, 16, 18, 20, 22}}, {{220, 440, 660, 880, 1100, 1320}, {12, 12, 11, 10, 9, 8}, {12, 14, 16, 18, 20, 22}}},
        {"Guitar Body", {{100, 210, 390, 800, 2200, 4800}, {9, 7, -6, 4, 3, -8}, {6, 8, 3, 4, 3, 1.5f}, 7000, 0.7f}, {{120, 260, 470, 1100, 2700, 5600}, {6, 10, -9, 7, 6, -4}, {5, 9, 4, 5, 4, 1.5f}, 9000, 0.7f}},
    };
    count = (int)(sizeof(d) / sizeof(d[0]));
    return d;
}
struct FilterModelInfo
{
    sfpp::FilterModel model{sfpp::FilterModel::None};
    std::string name;
    std::vector<sfpp::ModelConfig> configs;
    std::vector<std::string> labels;
    bool zplane{false};
};
inline const std::vector<FilterModelInfo> &filterCatalogue()
{
    static const std::vector<FilterModelInfo> &cat = *new std::vector<FilterModelInfo>([] {
        std::vector<FilterModelInfo> r;
        for (auto m : sfpp::Filter::availableModels())
        {
            FilterModelInfo mi;
            mi.model = m, mi.name = sfpp::toString(m);
            if (m != sfpp::FilterModel::None)
                mi.configs = sfpp::Filter::availableModelConfigurations(m, true);
            for (auto &c : mi.configs)
            {
                auto lab = c.toString();
                mi.labels.push_back(lab.empty() ? std::string("Default") : lab);
            }
            r.push_back(std::move(mi));
        }
        if (r.empty() || r[0].model != sfpp::FilterModel::None)
        {
            FilterModelInfo none;
            none.name = "None";
            r.insert(r.begin(), none);
        }
        FilterModelInfo z;
        z.name = "Z-Plane", z.zplane = true;
        int n = 0;
        const ZDesign *d = zDesigns(n);
        for (int i = 0; i < n; ++i)
            z.configs.push_back(sfpp::ModelConfig{}), z.labels.push_back(d[i].name);
        r.push_back(std::move(z));
        return r;
    }());
    return cat;
}
static constexpr int maxFilterShapes = 32; // the Shape parameter's range (each model uses as many as it has)
inline float hzToSemi(double hz) { return (float)(12.0 * std::log2(hz / 440.0)); }

// ----- Gullay's Z-Plane, for one channel: seven sections whose poles and zeros glide between two frames
struct ZPlane
{
    struct Sec { float b0{1}, b1{0}, b2{0}, a1{0}, a2{0}, z1{0}, z2{0}; };
    Sec s[7];
    float comp{1}, compT{1};
    float lastC{-999}, lastR{-1}, lastM{-1};
    int lastD{-1};
    void reset() { for (auto &x : s) x.z1 = x.z2 = 0.f; }
    static void move(double c1a, double c2a, double c1b, double c2b, double t, double &c1, double &c2)
    {
        const bool ca = c1a * c1a < 4.0 * c2a && c2a > 0, cb = c1b * c1b < 4.0 * c2b && c2b > 0;
        if (ca && cb)
        {
            const double ra = std::sqrt(c2a), rb = std::sqrt(c2b);
            const double tha = std::acos(std::clamp(-c1a / (2.0 * ra), -1.0, 1.0)), thb = std::acos(std::clamp(-c1b / (2.0 * rb), -1.0, 1.0));
            const double r = ra + t * (rb - ra), th = tha + t * (thb - tha);
            c1 = -2.0 * r * std::cos(th), c2 = r * r;
        }
        else
            c1 = c1a + t * (c1b - c1a), c2 = c2a + t * (c2b - c2a);
    }
    // cutoff in semitones re 440 Hz (Frequency Tracking), reso 0..1 (Transform 2), morph 0..1 (frame A to B)
    void set(int design, float cutoffSemi, float reso, float morph, double sr)
    {
        if (design == lastD && std::fabs(cutoffSemi - lastC) < 0.05f && std::fabs(reso - lastR) < 0.002f && std::fabs(morph - lastM) < 0.002f)
            return;
        lastD = design, lastC = cutoffSemi, lastR = reso, lastM = morph;
        int n = 0;
        const ZDesign *d = zDesigns(n);
        const ZDesign &D = d[std::clamp(design, 0, n - 1)];
        const float t = std::clamp(morph, 0.f, 1.f);
        const float shift = std::exp2(3.f * std::tanh((cutoffSemi - hzToSemi(1000.0)) / 36.f));
        const float qs = 0.5f + 2.5f * std::pow(std::clamp(reso, 0.f, 1.f), 1.5f), gs = 0.6f + 0.8f * std::clamp(reso, 0.f, 1.f);
        const double fMax = 0.45 * sr;
        struct BQ { double b0, b1, b2, a1, a2; };
        auto peak = [&](double f, double gDb, double q) -> BQ {
            const double A = std::pow(10.0, gDb / 40.0), w0 = 2.0 * 3.14159265358979 * f / sr, al = std::sin(w0) / (2.0 * q), cs = std::cos(w0), a0 = 1.0 + al / A;
            return {(1.0 + al * A) / a0, -2.0 * cs / a0, (1.0 - al * A) / a0, -2.0 * cs / a0, (1.0 - al / A) / a0};
        };
        auto low = [&](double f, double q) -> BQ {
            const double w0 = 2.0 * 3.14159265358979 * f / sr, al = std::sin(w0) / (2.0 * q), cs = std::cos(w0), a0 = 1.0 + al;
            return {(1.0 - cs) / 2.0 / a0, (1.0 - cs) / a0, (1.0 - cs) / 2.0 / a0, -2.0 * cs / a0, (1.0 - al) / a0};
        };
        auto stage = [&](const ZFrame &F, int k, float &pk) -> BQ {
            if (k == 0)
                return F.lpF <= 0.f ? BQ{1, 0, 0, 0, 0} : low(std::clamp((double)F.lpF * shift, 20.0, fMax), std::max(0.5, (double)F.lpQ * (0.6 + 0.4 * qs)));
            const int j = k - 1;
            const float g = F.g[j] * (F.g[j] > 0 ? gs : 1.f);
            pk = std::max(pk, g);
            return peak(std::clamp((double)F.f[j] * shift, 20.0, fMax), g, (double)F.q[j] * qs);
        };
        float pa = 0, pb = 0;
        for (int k = 0; k < 7; ++k)
        {
            const BQ A = stage(D.a, k, pa), B = stage(D.b, k, pb);
            double a1, a2, n1, n2;
            move(A.a1, A.a2, B.a1, B.a2, t, a1, a2);
            const double za = std::fabs(A.b0) > 1e-12 ? A.b0 : 1e-12, zb = std::fabs(B.b0) > 1e-12 ? B.b0 : 1e-12;
            move(A.b1 / za, A.b2 / za, B.b1 / zb, B.b2 / zb, t, n1, n2);
            const double g0 = std::exp(std::log(std::fabs(za)) + t * (std::log(std::fabs(zb)) - std::log(std::fabs(za))));
            s[k].b0 = (float)g0, s[k].b1 = (float)(g0 * n1), s[k].b2 = (float)(g0 * n2), s[k].a1 = (float)a1, s[k].a2 = (float)a2;
        }
        compT = std::pow(10.f, -0.4f * (pa + t * (pb - pa)) / 20.f);
    }
    inline float tick(float x)
    {
        comp += 0.002f * (compT - comp);
        for (auto &z : s)
        {
            const float y = z.b0 * x + z.z1;
            z.z1 = z.b1 * x - z.a1 * y + z.z2;
            z.z2 = z.b2 * x - z.a2 * y;
            if (std::fabs(z.z1) < 1e-20f) z.z1 = 0.f;
            if (std::fabs(z.z2) < 1e-20f) z.z2 = 0.f;
            x = y;
        }
        return std::clamp(x * comp, -8.f, 8.f);
    }
};

// ----- the drives (Three's Company's), unchanged
enum DriveType { DrWarm = 0, DrPush, DrBite, DrFuzz, DrFold, DrRectify, DrCrush, numDriveTypes };
inline const char *driveName(int t)
{
    static const char *n[numDriveTypes] = {"Warm", "Push", "Bite", "Fuzz", "Fold", "Rectify", "Crush"};
    return n[std::clamp(t, 0, (int)numDriveTypes - 1)];
}
inline float warmShape(float x)
{
    x = std::clamp(x, -3.f, 3.f);
    return x * (27.f + x * x) / (27.f + 9.f * x * x);
}
// v0.4.3: each type's own setting (the defaults are the sound before)
struct DriveX { float bias{0}, sym{0}, rect{1}, bits{16}; };
inline float driveShape(int type, float x, float amt, const DriveX &dx = DriveX{})
{
    switch (type)
    {
    default:
    case DrWarm: return warmShape(x);
    case DrPush: return (warmShape(x + 0.4f) - 0.382f) * 1.15f;
    case DrBite: { const float a = std::fabs(x); if (a <= 0.8f) return x; const float y = a >= 1.2f ? 1.f : a - (a - 0.8f) * (a - 0.8f) * 1.25f; return x < 0 ? -y : y; }
    case DrFuzz: { // Bias: pushed off centre, so quiet parts gate and sputter (the offset taken back out)
        auto fz = [](float u) { u = std::clamp(u, -30.f, 30.f); return u >= 0 ? 1.f - std::exp(-u) : -0.8f * (1.f - std::exp(u * 1.25f)); };
        const float b = -1.5f * std::clamp(dx.bias, 0.f, 1.f);
        return b == 0.f ? fz(x) : (fz(x + b) - fz(b)) / (1.f + 0.6f * std::fabs(b)); }
    case DrFold: { const float o = 1.2f * std::clamp(dx.sym, 0.f, 1.f); return std::sin(std::clamp(x + o, -64.f, 64.f)) - std::sin(o); } // Symmetry: folds one side sooner
    case DrRectify: { const float rc = std::clamp(dx.rect, 0.f, 1.f), rx = rc * std::fabs(x) + (1.f - rc) * std::max(0.f, x) * 1.6f; // Half (only the top) to Full
        return warmShape((1.f - amt) * x + amt * 1.5f * rx); }
    case DrCrush: { const float bitsA = 15.f - 14.f * std::clamp(amt, 0.f, 1.f), bits = std::min(bitsA, std::clamp(dx.bits, 1.f, 16.f) - 1.f); // Bits: a ceiling under Drive's own
        const float levels = std::exp2(std::max(0.f, bits)); return std::clamp(std::round(std::clamp(x, -1.f, 1.f) * levels) / levels, -1.f, 1.f); }
    }
}
inline float driveGain(int type, float a)
{
    const float a2 = a * a;
    switch (type)
    {
    default:
    case DrWarm: return 1.f + 15.f * a2;
    case DrCrush: return 1.f;
    case DrPush:
    case DrBite: return 1.f + 31.f * a2;
    case DrFuzz: return 1.f + 99.f * a2;
    case DrFold: return 1.f + 7.f * a2;
    case DrRectify: return 1.f + 3.f * a2;
    }
}
// a drive at amount a (0: untouched), level-matched (Three's Company's Auto Gain, simplified)
inline float drive(int type, float x, float a, const DriveX &dx = DriveX{})
{
    if (a <= 0.0005f)
        return x;
    const float g = driveGain(type, a);
    const float y = driveShape(type, x * g, a, dx);
    const float comp = type == DrCrush ? 1.f : 1.f / std::sqrt(g);
    const float w = std::min(1.f, a * 8.f); // fades in over the first 12 % of the knob, so 0 is exactly dry
    return x + w * (y * comp - x);
}
// the drives that treat the two halves of the wave differently, and so leave a constant offset behind (a DC blocker follows them)
inline bool driveMakesDc(int type, const DriveX &dx) { return type == DrPush || type == DrFuzz || type == DrRectify || (type == DrFold && dx.sym > 0.f); }
// the same drive with its gains worked out once (they only change from block to block); the same result
struct DriveSet
{
    int type;
    float a, g, comp, w;
    DriveSet(int t, float amt) : type(t), a(amt), g(driveGain(t, amt)), comp(t == DrCrush ? 1.f : 1.f / std::sqrt(g)), w(std::min(1.f, amt * 8.f)) {}
    inline float run(float x, const DriveX &dx) const
    {
        const float y = driveShape(type, x * g, a, dx);
        return x + w * (y * comp - x);
    }
};

// ----- oversampling (v0.4): a 47-tap half-band FIR (Kaiser), 2x per stage; Off, 2x or 4x around a function
struct HalfBand
{
    static const float *even() // h[2m], m = 0..23 (the centre tap, h[23] = 0.5, is the only odd one)
    {
        // v0.4.9: built once, thread-safely (a plain flag let two instances build it at once, one reading it half made);
        // Engine::prepare calls this on the main thread, so the audio thread never builds it
        struct Table
        {
            float e[24];
            Table()
            {
                auto bessel0 = [](double x) { double s = 1, t = 1; for (int k = 1; k < 30; ++k) { t *= (x / (2.0 * k)) * (x / (2.0 * k)); s += t; } return s; };
                const double beta = 8.0, c = 23.0;
                for (int m = 0; m < 24; ++m)
                {
                    const double n = 2.0 * m - c, x = n / 2.0;
                    const double sinc = std::sin(3.14159265358979 * x) / (3.14159265358979 * x);
                    const double w = bessel0(beta * std::sqrt(std::max(0.0, 1.0 - (n / c) * (n / c)))) / bessel0(beta);
                    e[m] = (float)(0.5 * sinc * w);
                }
            }
        };
        static const Table t;
        return t.e;
    }
    const float *ev{even()}; // looked up once, not every sample
    float xh[128]{};
    int xi{0};
    float sh[128]{};
    int si{0};
    void reset() { std::fill(std::begin(xh), std::end(xh), 0.f), std::fill(std::begin(sh), std::end(sh), 0.f), xi = si = 0; }
    inline void up(float x, float &y0, float &y1)
    {
        xi = (xi + 1) & 63, xh[xi] = xh[xi + 64] = x;
        const float *e = ev, *hp = &xh[xi + 64];
        float a = 0;
        for (int m = 0; m < 24; ++m)
            a += e[m] * hp[-m];
        y0 = 2.f * a, y1 = hp[-11];
    }
    inline float down(float a, float b)
    {
        si = (si + 1) & 63, sh[si] = sh[si + 64] = a;
        si = (si + 1) & 63, sh[si] = sh[si + 64] = b;
        const float *e = ev, *hp = &sh[si + 64];
        float y = 0.5f * hp[-23];
        for (int m = 0; m < 24; ++m)
            y += e[m] * hp[-2 * m];
        return y;
    }
};
struct Oversampler
{
    HalfBand s1, s2;
    int f{1};
    void setFactor(int nf) { nf = nf >= 4 ? 4 : nf >= 2 ? 2 : 1; if (nf != f) f = nf, s1.reset(), s2.reset(); }
    template <class Fn> inline float run(float x, Fn &&fn)
    {
        if (f == 1)
            return fn(x);
        float u0, u1;
        s1.up(x, u0, u1);
        if (f == 2)
            return s1.down(fn(u0), fn(u1));
        float w0, w1, d[2];
        const float us[2] = {u0, u1};
        for (int k = 0; k < 2; ++k)
            s2.up(us[k], w0, w1), d[k] = s2.down(fn(w0), fn(w1));
        return s1.down(d[0], d[1]);
    }
};

// ----- Grit: Gullay's crusher, one channel (bits, sample-and-hold rate, mix, tilt, noise, smooth)
struct Grit
{
    float bits{16}, rateHz{48000}, mix{0}, tilt{0}, noise{0};
    bool smooth{false};
    double sr{48000}, ph{0};
    float hold{0}, sm{0}, lo{0}, lo2{0}, nEnv{0};
    uint32_t seed{0x9E3779B9u};
    inline float white()
    {
        seed ^= seed << 13, seed ^= seed >> 17, seed ^= seed << 5;
        return (float)(int32_t)seed * (1.f / 2147483648.f);
    }
    inline float tick(float x)
    {
        if (mix <= 0.f && noise <= 0.f)
            return x;
        const float aSplit = (float)std::clamp(2.0 * 3.14159265 * 900.0 / sr, 0.001, 1.0);
        const float gHi = std::exp2(std::clamp(tilt, -1.f, 1.f) * -2.f);
        const float dry = x;
        if (tilt != 0.f)
            lo += aSplit * (x - lo), x = lo / gHi + (x - lo) * gHi;
        ph += std::clamp((double)rateHz, 200.0, sr) / sr;
        const bool take = ph >= 1.0;
        if (take)
            ph -= std::floor(ph);
        const float steps = std::exp2(std::clamp(bits, 2.f, 16.f) - 1.f);
        if (take)
            hold = std::round(std::clamp(x, -1.f, 1.f) * steps) / steps;
        float v = hold;
        if (smooth)
            sm += 0.35f * (v - sm), v = sm;
        if (tilt != 0.f)
            lo2 += aSplit * (v - lo2), v = lo2 * gHi + (v - lo2) / gHi;
        float y = dry + mix * (v - dry);
        if (noise > 0.f)
        {
            nEnv = std::max(std::fabs(dry), nEnv * 0.99996f);
            y += noise * 0.05f * white() * std::min(1.f, nEnv * 20.f);
        }
        return y;
    }
    void reset() { hold = sm = lo = lo2 = nEnv = 0, ph = 0; }
};

// ----- Space: where a tap sits around your head. Azimuth (-pi..pi, 0 ahead, +right), height (-1 below .. 1 above),
// distance (0 close .. 1 far). Time between the ears (Woodworth), head shadow and level on the far ear, a pinna
// notch that rises with height, a darker back, and distance as level and air.
struct Space
{
    float ring[64]{};
    int w{0};
    float shL{0}, shR{0}, air{0}, back{0};
    float n_b0{1}, n_b1{0}, n_b2{0}, n_a1{0}, n_a2{0}, n_z1{0}, n_z2{0}; // the pinna notch
    float dL{0}, dR{0}, gL{1}, gR{1}, aL{1}, aR{1}, aAir{1}, aBack{1}, backMix{0}, distG{1};
    void reset()
    {
        std::fill(std::begin(ring), std::end(ring), 0.f);
        shL = shR = air = back = n_z1 = n_z2 = 0.f;
    }
    // head: 1 an average head (0.5 .. 1.5 smaller / larger); shadow 0..1: how much the head darkens the far ear;
    // air 0..1: how much distance dulls the highs (1: as before)
    // v0.4.2: distance law (0 Real 1/r from 1 m, 1 Gentle as before, 2 Flat) and how dark behind you gets (Front/Back, 1 as before)
    void set(float az, float height, float dist, double sr, float head = 1.f, float shadow = 1.f, float airAmt = 1.f, int law = 1, float frontBack = 1.f)
    {
        const float lat = std::asin(std::clamp(std::sin(az), -1.f, 1.f)); // left-right only (front and back alike)
        const float el = std::clamp(height, -1.f, 1.f) * 1.2f, ce = std::cos(el);
        const float a = std::fabs(lat) * ce;
        const float itd = 0.0875f * std::clamp(head, 0.4f, 1.6f) / 343.f * (a + std::sin(a)); // seconds
        const float d = std::min(60.f, itd * (float)sr);
        dL = lat > 0 ? d : 0.f, dR = lat > 0 ? 0.f : d; // the far ear hears it later
        const float shade = std::sin(a) * std::clamp(shadow, 0.f, 1.f); // 0 ahead, 1 at the side
        const float farFc = 20000.f * (1.f - 0.88f * shade), farG = 1.f - 0.32f * shade, nearG = 1.f + 0.12f * shade;
        const float aFar = 1.f - std::exp(-2.f * 3.14159265f * std::min(farFc, 0.45f * (float)sr) / (float)sr);
        aL = lat > 0 ? aFar : 1.f, aR = lat > 0 ? 1.f : aFar, gL = lat > 0 ? farG : nearG, gR = lat > 0 ? nearG : farG;
        backMix = std::clamp((std::fabs(az) - 1.5708f) / 1.5708f, 0.f, 1.f) * 0.55f * std::clamp(frontBack, 0.f, 1.8f); // behind you: darker
        aBack = 1.f - std::exp(-2.f * 3.14159265f * 4500.f / (float)sr);
        const float dd = std::clamp(dist, 0.f, 1.f);
        const float meters = 0.5f * std::pow(40.f, std::clamp(dist, 0.f, 2.f)); // 0.5 m .. 20 m (more with Size)
        distG = law == 0 ? std::min(1.f, 1.f / std::max(1.f, meters)) : law == 2 ? 1.f : 1.f / (1.f + 2.2f * dd);
        aAir = 1.f - std::exp(-2.f * 3.14159265f * std::min(20000.f * (1.f - 0.82f * std::clamp(airAmt, 0.f, 1.f) * dd), 0.45f * (float)sr) / (float)sr);
        // the pinna notch: 6.5 kHz ahead and level, up to 10.5 kHz above, down to 5 kHz below
        const float fN = 6500.f + 4000.f * std::max(0.f, height) - 1500.f * std::max(0.f, -height);
        const float depth = -10.f * (0.4f + 0.6f * std::fabs(height)) * ce, q = 2.2f;
        const double A = std::pow(10.0, depth / 40.0), w0 = 2.0 * 3.14159265358979 * std::min((double)fN, 0.45 * sr) / sr, al = std::sin(w0) / (2.0 * q), cs = std::cos(w0), a0 = 1.0 + al / A;
        n_b0 = (float)((1.0 + al * A) / a0), n_b1 = (float)(-2.0 * cs / a0), n_b2 = (float)((1.0 - al * A) / a0), n_a1 = n_b1, n_a2 = (float)((1.0 - al / A) / a0);
    }
    inline void tick(float x, float &l, float &r)
    {
        // height (the notch), distance (air, level), back (darker)
        float y = n_b0 * x + n_z1;
        n_z1 = n_b1 * x - n_a1 * y + n_z2, n_z2 = n_b2 * x - n_a2 * y;
        air += aAir * (y - air), y = air * distG;
        back += aBack * (y - back), y += backMix * (back - y);
        ring[w & 63] = y;
        auto rd = [&](float dl) { const int i = (int)dl; const float f = dl - (float)i; const float a = ring[(w - i) & 63], b = ring[(w - i - 1) & 63]; return a + f * (b - a); };
        const float xl = rd(dL), xr = rd(dR);
        ++w;
        shL += aL * (xl - shL), shR += aR * (xr - shR);
        l = shL * gL, r = shR * gR;
    }
};

// ----- Sway: a raindrop on a window. It clings, lets go, slides (faster as it goes), catches and clings again;
// it wanders a little sideways; at the bottom a new drop starts at the top. Control rate, per tap.
struct Raindrop
{
    float y{0}, x{0}, v{0}, xv{0}, cling{0};
    bool stuck{true};
    uint32_t seed{1};
    float rnd() { seed = seed * 1664525u + 1013904223u; return (float)(seed >> 8) * (1.f / 16777216.f); }
    void init(uint32_t s)
    {
        seed = s * 2654435761u + 12345u;
        y = rnd(), x = 2.f * rnd() - 1.f, v = 0, stuck = true, cling = rnd() * 2.f;
    }
    // rate 0..1: how often drops let go; hold 0..1: how readily a sliding drop catches; wander 0..1: sideways;
    // gravity 0..1 (0.5 as before): how fast a drop runs; clingSec > 0: the mean cling time (Sync), else from rate
    float vmax{1.6f};
    void step(float dt, float rate, float hold, float wander, float gravity = 0.5f, float clingSec = 0.f)
    {
        const float meanCling = clingSec > 0.f ? clingSec : 6.f * std::exp2(-5.f * std::clamp(rate, 0.f, 1.f)); // 6 s down to 0.2 s
        const float g = std::clamp(gravity, 0.f, 1.f);
        vmax = 1.6f * (0.4f + 1.2f * g);
        if (stuck)
        {
            cling -= dt;
            if (cling <= 0.f)
                stuck = false, v = 0.05f, xv = (2.f * rnd() - 1.f) * 0.3f * wander;
        }
        else
        {
            v = std::min(vmax, v + 1.4f * (0.3f + 1.4f * g) * dt); // gravity, to a terminal speed (panes per second)
            if (rnd() < dt * (0.3f + 5.f * hold) * (1.f - 0.4f * v / vmax * 1.6f)) // a dry patch catches it
                stuck = true, v = 0.f, cling = meanCling * (0.3f - std::log(std::max(1e-4f, rnd())) * 0.7f);
            xv += (2.f * rnd() - 1.f) * wander * 3.f * dt, xv *= 1.f - std::min(1.f, 2.f * dt);
            x = std::clamp(x + xv * dt, -1.f, 1.f);
        }
        y += v * dt;
        if (y >= 1.f) // off the bottom: a new drop at the top
            y -= 1.f, x = 2.f * rnd() - 1.f, stuck = true, v = 0.f, cling = meanCling * rnd();
    }
    float slide() const { return std::clamp(v / std::max(0.1f, vmax), 0.f, 1.f); }
};

// ----- Room (Space): a few close walls, early reflections on the echoes (stereo, fixed taps, a darker return)
struct Room
{
    std::vector<float> bl, br;
    int mask{0}, w{0};
    int tl[4]{}, tr[4]{};
    float lpL{0}, lpR{0};
    void prepare(double sr)
    {
        int n = 1;
        while (n < (int)(0.14 * sr) + 4)
            n <<= 1;
        bl.assign((size_t)n, 0.f), br.assign((size_t)n, 0.f), mask = n - 1;
        const float msL[4] = {7.3f, 13.1f, 19.7f, 29.3f}, msR[4] = {8.9f, 15.4f, 23.2f, 31.6f};
        for (int k = 0; k < 4; ++k)
            tl[k] = (int)(msL[k] * 0.001 * sr), tr[k] = (int)(msR[k] * 0.001 * sr);
        reset();
    }
    void reset()
    {
        std::fill(bl.begin(), bl.end(), 0.f), std::fill(br.begin(), br.end(), 0.f);
        lpL = lpR = 0;
    }
    // v0.4.2: size scales the walls' distance (0.5..2), damp darkens their returns (0..1)
    inline void tick(float &l, float &r, float amt, float size = 1.f, float damp = 0.5f)
    {
        bl[(size_t)(w & mask)] = l, br[(size_t)(w & mask)] = r;
        const float sz = std::clamp(size, 0.5f, 2.f), lpA = 0.75f - 0.7f * std::clamp(damp, 0.f, 1.f);
        static const float g[4] = {0.55f, 0.4f, 0.3f, 0.2f};
        float el = 0, er = 0;
        for (int k = 0; k < 4; ++k) // the walls cross over: the left wall's return reaches the right ear too
        {
            const int a = (int)((float)tl[k] * sz), b2 = (int)((float)tr[k] * sz);
            el += g[k] * ((k & 1) ? br[(size_t)((w - a) & mask)] : bl[(size_t)((w - a) & mask)]),
                er += g[k] * ((k & 1) ? bl[(size_t)((w - b2) & mask)] : br[(size_t)((w - b2) & mask)]);
        }
        ++w;
        lpL += lpA * (el - lpL), lpR += lpA * (er - lpR);
        l += amt * lpL, r += amt * lpR;
    }
};

// ----- the Resonator (after Gullay's Tune): a ring tuned to the tap's note, the echo plays it
// models: 0 String (a plucked string: damped feedback comb), 1 Modal (three struck-bar modes), 2 Comb (metallic, undamped)
struct Resonator
{
    float *mem{nullptr};
    int n{0}, w{0};
    float lp{0}, fb{0}, period{100}, inG{1}, bright{0.6f}, drive{0}, dcX{0}, dcY{0};
    int model{0};
    // modal: three band-pass SVFs
    float ic1[3]{}, ic2[3]{}, a1[3]{}, a2[3]{}, a3[3]{}, k[3]{}, mg[3]{};
    int fresh{0}; // v0.4.9: samples written since a reset; older ones read as silence (the memory is not zeroed on the audio thread)
    void attach(float *m, int len)
    {
        mem = m, n = len;
        if (mem)
            std::fill(mem, mem + n, 0.f);
        reset();
    }
    void reset()
    {
        lp = 0, w = 0, dcX = dcY = 0, fresh = 0;
        for (int i = 0; i < 3; ++i)
            ic1[i] = ic2[i] = 0.f;
    }
    // control rate
    void set(int mdl, float hz, float decaySec, float brightness, float drv, double sr)
    {
        model = mdl, bright = std::clamp(brightness, 0.f, 1.f), drive = std::clamp(drv, 0.f, 1.f);
        hz = std::clamp(hz, 25.f, 0.42f * (float)sr);
        const float dec = std::clamp(decaySec, 0.02f, 12.f);
        if (model == 1)
        {
            static const float ratio[3] = {1.f, 2.756f, 5.404f}, gain[3] = {1.f, 0.55f, 0.32f};
            for (int i = 0; i < 3; ++i)
            {
                const float f = std::min(hz * ratio[i], 0.45f * (float)sr);
                const float bw = 1.f / (3.14159265f * dec * (1.f - 0.25f * (float)i)); // higher modes die sooner
                const float q = std::clamp(f / std::max(0.5f, bw), 1.f, 4000.f);
                const float g = std::tan(3.14159265f * f / (float)sr);
                k[i] = 1.f / q, a1[i] = 1.f / (1.f + g * (g + k[i])), a2[i] = g * a1[i], a3[i] = g * a2[i];
                mg[i] = gain[i] * (i == 0 ? 1.f : 0.2f + 1.6f * bright) * k[i] * 2.f * std::sqrt(q); // a narrow band rings quietly: lift it (peak 2 sqrt(Q))
            }
            return;
        }
        // the damping filter delays the loop a little (a one-pole's delay at low notes): take it off, so it rings in tune
        const float lpA = model == 0 ? 0.08f + 0.9f * bright : 0.6f + 0.4f * bright;
        const float w0 = 6.2831853f * hz / (float)sr;
        const float lpDelay = std::atan2((1.f - lpA) * std::sin(w0), 1.f - (1.f - lpA) * std::cos(w0)) / std::max(1e-6f, w0);
        period = std::clamp((float)sr / hz - lpDelay, 2.f, (float)(n - 4));
        fb = std::min(0.9995f, std::exp(std::log(0.001f) * (period / (float)sr) / dec));
        inG = std::min(1.f, 0.7f * std::sqrt(1.f - fb * fb)); // a burst rings about as loud as it came in
    }
    inline float tick(float x)
    {
        if (model == 1)
        {
            float y = 0;
            for (int i = 0; i < 3; ++i)
            {
                const float v3 = x - ic2[i], v1 = a1[i] * ic1[i] + a2[i] * v3, v2 = ic2[i] + a2[i] * ic1[i] + a3[i] * v3;
                ic1[i] = 2.f * v1 - ic1[i], ic2[i] = 2.f * v2 - ic2[i];
                y += mg[i] * v1;
            }
            if (drive > 0.001f)
                y = std::tanh(y * (1.f + 4.f * drive)) / (1.f + 2.f * drive);
            return std::clamp(y, -4.f, 4.f);
        }
        // the delayed sample, between samples (linear)
        const float rp = (float)w - period;
        const int i0 = (int)std::floor(rp);
        const float f = rp - (float)i0;
        const int ageA = w - i0, ageB = ageA - 1; // 1: the last sample written
        const float a = ageA <= fresh ? mem[(size_t)((i0 % n + n) % n)] : 0.f, b = ageB <= fresh ? mem[(size_t)(((i0 + 1) % n + n) % n)] : 0.f;
        float d = a + f * (b - a);
        const float lpA = model == 0 ? 0.08f + 0.9f * bright : 0.6f + 0.4f * bright;
        lp += lpA * (d - lp), d = lp;
        float y = inG * x + fb * d;
        // no DC round the loop (a string would hold an offset forever)
        const float hp = y - dcX + 0.9995f * dcY;
        dcX = y, dcY = hp, y = hp;
        if (drive > 0.001f) // a limiter in the loop: never more gain than none (it must not ring on by itself)
            y = std::tanh(y * (1.f + 3.f * drive)) / (1.f + 3.f * drive);
        y = std::clamp(y, -4.f, 4.f);
        mem[(size_t)w] = y;
        if (++w >= n)
            w = 0;
        if (fresh < n)
            ++fresh;
        return y / (1.f + 0.3f * std::fabs(y)); // a held note right on the ring builds up: round it off (outside the loop)
    }
};
} // namespace patter
