// Patter: engine tests. Build and run with run-tests.sh.
//  - no allocation on the audio path
//  - an unpitched tap is an exact delay (old-style echoes are untouched by the pitch code)
//  - Crisp pitch is in tune and clean; Smooth's latency is taken off its delay
//  - feedback (Repeat and Climb, at the top of the range) stays bounded
//  - random settings and patterns stay finite; switching patterns stays finite
//  - gates: Length, conditions
//  - CPU: the heaviest layout runs well under real time
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <new>
#include <vector>

static std::atomic<bool> gCount{false};
static std::atomic<long> gAllocs{0};
void *operator new(size_t n)
{
    if (gCount.load(std::memory_order_relaxed))
        gAllocs.fetch_add(1);
    if (void *p = std::malloc(n ? n : 1))
        return p;
    throw std::bad_alloc();
}
void *operator new[](size_t n) { return operator new(n); }
void *operator new(size_t n, const std::nothrow_t &) noexcept { return std::malloc(n ? n : 1); }
void operator delete(void *p) noexcept { std::free(p); }
void operator delete[](void *p) noexcept { std::free(p); }
void operator delete(void *p, size_t) noexcept { std::free(p); }
void operator delete[](void *p, size_t) noexcept { std::free(p); }

#include "pt_engine.h"
using namespace patter;

static int fails = 0;
static void check(bool ok, const char *what, const char *detail = "")
{
    std::printf("%s  %s %s\n", ok ? "ok  " : "FAIL", what, detail);
    if (!ok)
        ++fails;
}
static constexpr double SR = 48000;

static PatternData onePattern(float beats, float semi, int mode = ModeCrisp, float level = 1.f)
{
    PatternData p;
    p.lengthBeats = 4, p.grid = 4, p.n = 1;
    p.tap[0].beats = beats, p.tap[0].semi = semi, p.tap[0].mode = mode, p.tap[0].level = level, p.tap[0].pan = 0.5f;
    return p;
}
struct Rig
{
    Engine *e = new Engine();
    Params P;
    std::vector<float> L, R;
    Rig()
    {
        e->prepare(SR, 512);
        P.mix = 0.5f; // dry 1, wet 1
        P.feedback = 0;
        P.lowCut = 10, P.highCut = 20000;
        HostTime h;
        h.bpm = 120;
        e->setHostTime(h);
    }
    ~Rig() { delete e; }
    // runs src through (blocks of 256); returns the output, left channel
    std::vector<float> run(const std::vector<float> &src, size_t total, int block = 256)
    {
        L.assign(total, 0.f), R.assign(total, 0.f);
        std::vector<float> in(total, 0.f);
        std::copy(src.begin(), src.begin() + (long)std::min(src.size(), total), in.begin());
        for (size_t i = 0; i < total; i += (size_t)block)
        {
            const int n = (int)std::min<size_t>((size_t)block, total - i);
            e->process(in.data() + i, in.data() + i, L.data() + i, R.data() + i, n, P);
        }
        return L;
    }
};

static double freqOf(const std::vector<float> &x, size_t a, size_t b) // from rising zero crossings, interpolated
{
    double first = -1, last = -1;
    int count = 0;
    for (size_t i = a + 1; i < b; ++i)
        if (x[i - 1] < 0.f && x[i] >= 0.f)
        {
            const double t = (double)(i - 1) + (double)(-x[i - 1]) / (double)(x[i] - x[i - 1]);
            if (first < 0)
                first = t;
            last = t, ++count;
        }
    return count > 1 ? (count - 1) * SR / (last - first) : 0.0;
}

int main()
{
    // ----- an unpitched tap is an exact delay
    {
        Rig r;
        r.e->setPattern(0, onePattern(1.f, 0)); // one beat at 120 bpm: 24000 samples
        std::vector<float> imp(1, 1.f);
        auto y = r.run(imp, 30000);
        // dry impulse at 0; the echo at 24000, level 1 (shown level 1, squared), centre pan (unity)
        double err = 0;
        for (size_t i = 1; i < y.size(); ++i)
            err = std::max(err, std::fabs((double)y[i] - (i == 24000 ? 1.0 : 0.0)));
        char d[96];
        std::snprintf(d, sizeof d, "(largest error %.2e, echo %.6f)", err, (double)y[24000]);
        check(err < 1e-5, "an unpitched tap is an exact delay of its beats", d);
    }
    // ----- Crisp pitch: a held sine through one tap at several shifts
    for (float st : {7.f, 12.f, -12.f, 24.f, -24.f, 3.5f})
    {
        Rig r;
        r.P.mix = 1.f; // echoes only
        r.e->setPattern(0, onePattern(1.f, st));
        std::vector<float> s((size_t)(SR * 3));
        for (size_t i = 0; i < s.size(); ++i)
            s[i] = (float)(0.4 * std::sin(2 * kPi * 330.0 * (double)i / SR) * std::min(1.0, i / 480.0));
        auto y = r.run(s, (size_t)(SR * 3.4));
        const double want = 330.0 * std::exp2(st / 12.0), got = freqOf(y, (size_t)(SR * 0.9), (size_t)(SR * 2.9));
        const double cents = 1200.0 * std::log2(got / want);
        // how clean: what is left once the tone itself is taken out. The tone is followed by complex demodulation
        // (windows of 20 ms or 8 cycles: slow changes of level and phase, inaudible, count as the tone); clicks, buzz and sidebands
        // are what remains.
        const size_t a0 = (size_t)(SR * 1.0), a1 = (size_t)(SR * 2.8), W = (size_t)std::max(SR * 0.02, 8.0 * SR / want); // at least 8 cycles
        std::vector<double> re(a1 - a0), im(a1 - a0);
        for (size_t i = a0; i < a1; ++i)
            re[i - a0] = y[i] * std::cos(2 * kPi * want * (double)i / SR), im[i - a0] = -y[i] * std::sin(2 * kPi * want * (double)i / SR);
        auto smooth = [&](std::vector<double> &v) { // two passes of a moving average
            for (int pass = 0; pass < 2; ++pass)
            {
                std::vector<double> o(v.size());
                double acc = 0;
                for (size_t i = 0; i < v.size(); ++i)
                {
                    acc += v[i];
                    if (i >= W)
                        acc -= v[i - W];
                    o[i] = acc / (double)std::min(i + 1, W);
                }
                for (size_t i = 0; i + W / 2 < v.size(); ++i)
                    v[i] = o[i + W / 2];
            }
        };
        smooth(re), smooth(im);
        double tone = 0, rest = 0;
        for (size_t i = a0 + 2 * W; i < a1 - 2 * W; ++i)
        {
            const double ph = 2 * kPi * want * (double)i / SR, rec = 2.0 * (re[i - a0] * std::cos(ph) - im[i - a0] * std::sin(ph));
            tone += rec * rec, rest += (y[i] - rec) * (y[i] - rec);
        }
        const double snr = 10 * std::log10(tone / std::max(1e-20, rest));
        char what[64], d[96];
        std::snprintf(what, sizeof what, "Crisp %+g st: in tune and clean", (double)st);
        std::snprintf(d, sizeof d, "(%.1f Hz, %+.1f cents, tone %.1f dB over the rest)", got, cents, snr);
        check(std::fabs(cents) < 5.0 && snr > 60.0, what, d);
    }
    // ----- Smooth: in tune, and on time (its latency is taken off the delay)
    {
        Rig r;
        r.P.mix = 1.f;
        r.e->setPattern(0, onePattern(1.f, 12.f, ModeSmooth));
        std::vector<float> s((size_t)(SR * 3));
        for (size_t i = 0; i < s.size(); ++i)
            s[i] = (float)(0.4 * std::sin(2 * kPi * 330.0 * (double)i / SR));
        auto y = r.run(s, (size_t)(SR * 3.4));
        const double got = freqOf(y, (size_t)(SR * 1.2), (size_t)(SR * 2.9)), cents = 1200.0 * std::log2(got / 660.0);
        // the onset of the echo: where it first reaches half its held level
        double held = 0;
        for (size_t i = (size_t)(SR * 1.5); i < (size_t)(SR * 2.5); ++i)
            held = std::max(held, (double)std::fabs(y[i]));
        size_t on = 0;
        for (size_t i = 0; i < y.size(); ++i)
            if (std::fabs(y[i]) > 0.5 * held)
            {
                on = i;
                break;
            }
        const double lateMs = ((double)on - 24000.0) / SR * 1000.0;
        char d[128];
        std::snprintf(d, sizeof d, "(%.1f Hz, %+.1f cents; arrives %+.1f ms from its delay; latency %d samples)", got, cents, lateMs, r.e->smoothLatency());
        check(std::fabs(cents) < 10.0 && std::fabs(lateMs) < 25.0, "Smooth +12 st: in tune, its latency taken off", d);
    }
    // ----- feedback stays bounded: Repeat and Climb at 110 %, pitched taps, noise in, then silence
    for (int climb = 0; climb < 2; ++climb)
    {
        Rig r;
        r.P.mix = 1.f, r.P.feedback = 1.1f, r.P.climb = climb != 0, r.P.lowCut = 20, r.P.highCut = 20000;
        PatternData p;
        p.lengthBeats = 1, p.n = 8;
        for (int i = 0; i < 8; ++i)
            p.tap[(size_t)i].beats = 0.125f * (i + 1), p.tap[(size_t)i].semi = (i % 2) ? 12.f : 7.f, p.tap[(size_t)i].level = 1.f;
        r.e->setPattern(0, p);
        std::vector<float> s((size_t)(SR * 1));
        uint32_t q = 5;
        for (auto &v : s)
            q = q * 1664525u + 1013904223u, v = ((float)(q >> 9) / 4194304.f - 1.f) * 0.7f;
        auto y = r.run(s, (size_t)(SR * 20));
        double mx = 0;
        bool fin = true;
        for (size_t i = 0; i < y.size(); ++i)
            fin = fin && std::isfinite(y[i]) && std::isfinite(r.R[i]), mx = std::max(mx, (double)std::fabs(y[i]));
        char d[64];
        std::snprintf(d, sizeof d, "(peak %.2f over 20 s)", mx);
        check(fin && mx < 12.0, climb ? "Climb at 110 %: bounded" : "Repeat at 110 %: bounded", d);
    }
    // ----- gates: Length 1/4 of the cycle; condition 1:2
    {
        Rig r;
        r.P.mix = 1.f;
        PatternData p = onePattern(0.5f, 0);
        p.lengthBeats = 2; // a cycle of 48000 samples
        p.tap[0].length = 0.25f;
        r.e->setPattern(0, p);
        std::vector<float> s((size_t)(SR * 6), 0.3f); // a steady level
        auto y = r.run(s, (size_t)(SR * 6));
        // the tap opens at each cycle (its step) and stays open a quarter of it
        double openLvl = 0, closedLvl = 0;
        for (size_t i = (size_t)(48000 * 2 + 12000 + 1000); i < (size_t)(48000 * 2 + 12000 + 9000); ++i)
            openLvl = std::max(openLvl, (double)std::fabs(y[i]));
        for (size_t i = (size_t)(48000 * 2 + 12000 + 15000); i < (size_t)(48000 * 2 + 12000 + 40000); ++i)
            closedLvl = std::max(closedLvl, (double)std::fabs(y[i]));
        char d[64];
        std::snprintf(d, sizeof d, "(open %.3f, closed %.5f)", openLvl, closedLvl);
        check(openLvl > 0.25 && closedLvl < 0.001, "Length: a tap stays open a quarter of its cycle", d);
    }
    {
        Rig r;
        r.P.mix = 1.f;
        PatternData p = onePattern(0.5f, 0);
        p.lengthBeats = 2;
        p.tap[0].cond = 1; // 1:2
        r.e->setPattern(0, p);
        std::vector<float> s((size_t)(SR * 8), 0.3f);
        auto y = r.run(s, (size_t)(SR * 8));
        auto lvl = [&](int cyc) { double m = 0; for (size_t i = (size_t)(48000 * cyc + 12000 + 4000); i < (size_t)(48000 * cyc + 12000 + 40000); ++i) m = std::max(m, (double)std::fabs(y[i])); return m; };
        const double a = lvl(1), b = lvl(2), c = lvl(3), dd = lvl(4);
        char d[96];
        std::snprintf(d, sizeof d, "(cycles 1-4: %.2f %.2f %.2f %.2f)", a, b, c, dd);
        check(((a > 0.2) != (b > 0.2)) && ((a > 0.2) == (c > 0.2)) && ((b > 0.2) == (dd > 0.2)), "Condition 1:2 plays every other cycle", d);
    }
    // ----- no allocation; random settings and patterns stay finite; slot switching
    {
        Rig r;
        uint32_t q = 77;
        auto rnd = [&]() { q = q * 1664525u + 1013904223u; return (float)(q >> 8) / 16777216.f; };
        for (int s = 0; s < kSlots; ++s)
        {
            PatternData p;
            p.lengthBeats = 0.5f + 7.5f * rnd(), p.grid = (int[]){2, 3, 4, 6, 8}[(int)(rnd() * 4.99f)];
            p.n = 1 + (int)(rnd() * 31.99f);
            for (int i = 0; i < p.n; ++i)
            {
                auto &t = p.tap[(size_t)i];
                t.beats = 0.05f + p.lengthBeats * rnd(), t.semi = std::round(-24 + 48 * rnd()), t.cents = -50 + 100 * rnd();
                t.mode = rnd() < 0.2f ? ModeSmooth : rnd() < 0.2f ? ModeSpectral : ModeCrisp, t.level = rnd(), t.pan = rnd(), t.filt = (int)(rnd() * 3.99f);
                t.cutoff = 50 + 15000 * rnd() * rnd(), t.reso = rnd(), t.length = rnd() < 0.5f ? 1.f : rnd(), t.chance = rnd() < 0.5f ? 1.f : rnd();
                t.cond = rnd() < 0.7f ? 0 : (int)(rnd() * (float)(condList().size() - 1)), t.nudge = rnd() - 0.5f;
                t.height = 2 * rnd() - 1, t.distance = rnd(), t.rear = rnd() < 0.3f;
                for (int k = 0; k < numLocks; ++k) // random locks, in each setting's own range
                    if (rnd() < 0.2f)
                    {
                        const float lo[numLocks] = {-24, 0, 0, 2, 500, 0, -60, 0, 0, 0, 0, 0}, hi[numLocks] = {24, 2, 1, 16, 48000, 1, 70, 1, 1, 1, 1, 1};
                        t.lockMask |= 1u << k, t.lockVal[k] = lo[k] + (hi[k] - lo[k]) * rnd();
                    }
            }
            r.e->setPattern(s, p);
        }
        std::vector<float> in(4096), oL(4096), oR(4096);
        long bad = 0;
        double peak = 0;
        const int sizes[] = {1, 7, 32, 64, 128, 512, 999};
        int frame = 0;
        gCount = true;
        for (int run = 0; run < 60; ++run)
        {
            Params P;
            P.mix = rnd(), P.feedback = 1.1f * rnd(), P.climb = rnd() < 0.3f, P.lowCut = 20 + 500 * rnd(), P.highCut = 1000 + 19000 * rnd();
            P.transpose = std::round(-24 + 48 * rnd()), P.depth = 2 * rnd(), P.scale = (int)(rnd() * 11.99f), P.spread = rnd();
            P.sync = rnd() < 0.7f, P.freeMs = 100 + 5000 * rnd(), P.speed = (int)(rnd() * 4.99f), P.slot = (int)(rnd() * 7.99f), P.morphMs = 2000 * rnd();
            P.tape = rnd() < 0.3f, P.tapeDrive = rnd(), P.memRate = rnd() < 0.3f ? 4000 + 40000 * rnd() : 48000, P.sway = rnd(), P.swayRate = rnd();
            P.swayHold = rnd(), P.swayWander = rnd();
            for (int q = 0; q < numDrops; ++q)
                P.dropDest[q] = (int)(rnd() * 13.99f), P.dropAmt[q] = 2.f * rnd() - 1.f, P.dropDir[q] = (int)(rnd() * 2.99f);
            for (int q = 0; q < 9; ++q)
                P.wDir[q] = (int)(rnd() * 2.99f), P.wDepth[q] = rnd();
            P.weather = rnd();
            P.pan = 2 * rnd() - 1, P.spaceOn = rnd() < 0.5f, P.spaceMix = rnd(), P.spaceSize = 2 * rnd(), P.orbit = 2 * rnd() - 1;
            P.fModel = (int)(rnd() * (float)filterCatalogue().size() - 0.01f), P.fShape = (int)(rnd() * 12), P.fPlace = (int)(rnd() * 2.99f);
            P.fCutoff = -40 + 100 * rnd(), P.fReso = rnd(), P.fMorph = rnd(), P.fSend = rnd(), P.fMix = rnd();
            P.driveType = (int)(rnd() * 6.99f), P.driveAmt = rnd(), P.bits = 2 + 14 * rnd(), P.gritRate = 1000 + 40000 * rnd(), P.gritMix = rnd();
            P.gritTilt = 2 * rnd() - 1, P.gritNoise = rnd(), P.gritSmooth = rnd() < 0.5f, P.gritFollow = rnd() < 0.5f, P.mem16 = rnd() < 0.3f, P.gritPlace = (int)(rnd() * 3.99f);
            for (int k = 0; k < numModSlots; ++k)
                P.modSrc[k] = (int)(rnd() * ((float)numModSources - 0.01f)), P.modTgt[k] = (int)(rnd() * ((float)numModTargets - 0.01f)), P.modAmt[k] = 2 * rnd() - 1;
            // v0.3: finer pitch, the Resonator, Space's head and room, Droplet's sources, velocity, Spectral
            P.fine = 100 * rnd() - 50, P.detune = 50 * rnd(), P.glideMs = rnd() < 0.5f ? 0 : 2000 * rnd(), P.grainMs = 4 + 76 * rnd(), P.formant = rnd() < 0.5f;
            P.resOn = rnd() < 0.5f, P.resModel = (int)(rnd() * 2.99f), P.resPlace = (int)(rnd() * 1.99f), P.resFollow = rnd() < 0.5f, P.resTune = 48 * rnd() - 24;
            P.resDecay = 0.05f + 8 * rnd(), P.resBright = rnd(), P.resSpread = rnd(), P.resDrive = rnd(), P.resMix = rnd(), P.root = 24 + (int)(72 * rnd());
            P.heightOff = 2 * rnd() - 1, P.headSize = 0.5f + rnd(), P.shadow = rnd(), P.room = rnd(), P.air = rnd(), P.orbitSync = rnd() < 0.3f, P.orbitBars = 1 + 15 * rnd();
            P.gravity = rnd(), P.dropStepped = rnd() < 0.5f, P.dropSync = rnd() < 0.3f, P.dropFollow = rnd(), P.dropDepth = rnd();
            P.velLevel = rnd(), P.velCutoff = rnd(), P.velDrive = rnd(), P.velDist = rnd(), P.velFb = rnd(), P.velCurve = (int)(rnd() * 2.99f), P.noteVel = rnd();
            P.spec.shift = 48 * rnd() - 24, P.spec.harmonize = rnd(), P.spec.smear = rnd(), P.spec.freeze = rnd() < 0.5f ? 0 : rnd(), P.spec.tilt = 12 * rnd() - 6;
            P.spec.sparkle = rnd(), P.spec.gateDb = rnd() < 0.5f ? -90 : -60 * rnd(), P.spec.res = (int)(rnd() * 2.99f), P.spec.freezeMode = (int)(rnd() * 1.99f), P.specWidth = rnd();
            for (int b = 0; b < 40; ++b)
            {
                const int n = sizes[(b + run) % 7];
                for (int i = 0; i < n; ++i)
                    in[(size_t)i] = (frame++ % 9000) < 3000 ? 0.5f * std::sin(0.02f * (float)frame) * (rnd() * 0.5f + 0.5f) : 0.f;
                r.e->process(in.data(), in.data(), oL.data(), oR.data(), n, P);
                for (int i = 0; i < n; ++i)
                {
                    if (!std::isfinite(oL[(size_t)i]) || !std::isfinite(oR[(size_t)i]))
                        ++bad;
                    peak = std::max(peak, (double)std::fabs(oL[(size_t)i]));
                }
            }
        }
        gCount = false;
        char d[96];
        std::snprintf(d, sizeof d, "(%ld allocations)", gAllocs.load());
        check(gAllocs.load() == 0, "no allocation on the audio path (60 random settings incl. filter models, 8 random patterns with locks)", d);
        std::snprintf(d, sizeof d, "(%ld non-finite samples, peak %.2f, safety net %ld)", bad, peak, r.e->recoverCount);
        check(bad == 0 && peak < 16.0, "random settings and patterns: finite and bounded", d);
    }
    // ----- the filter (Out, per tap) and a lock: two taps, one locked dark, on a bright tone
    {
        Rig r;
        r.P.mix = 1.f;
        int lp = 0;
        const auto &cat = filterCatalogue();
        for (int m = 0; m < (int)cat.size() && !lp; ++m)
            if (cat[(size_t)m].name.find("Cytomic") != std::string::npos || cat[(size_t)m].name.find("SVF") != std::string::npos)
                lp = m;
        r.P.fModel = lp, r.P.fShape = 0, r.P.fPlace = 0, r.P.fCutoff = 60.f, r.P.fReso = 0.1f; // wide open
        PatternData p;
        p.lengthBeats = 4, p.n = 2;
        p.tap[0].beats = 1, p.tap[0].pan = 0.f, p.tap[0].level = 1; // left: follows the knob (open)
        p.tap[1].beats = 1, p.tap[1].pan = 1.f, p.tap[1].level = 1; // right: locked to 300 Hz
        p.tap[1].lockMask = 1u << LkCutoff, p.tap[1].lockVal[LkCutoff] = hzToSemi(300.0) - (60.f - 24.f); // a cutoff lock moves with the knob (set at its default, 24)
        r.e->setPattern(0, p);
        std::vector<float> s((size_t)(SR * 2));
        for (size_t i = 0; i < s.size(); ++i)
            s[i] = 0.4f * (float)std::sin(2 * kPi * 3000.0 * (double)i / SR);
        r.run(s, (size_t)(SR * 2));
        double l = 0, rr = 0;
        for (size_t i = (size_t)(SR * 1.2); i < (size_t)(SR * 1.8); ++i)
            l = std::max(l, (double)std::fabs(r.L[i])), rr = std::max(rr, (double)std::fabs(r.R[i]));
        char d[128];
        std::snprintf(d, sizeof d, "(%s: unlocked tap %.3f, tap locked to 300 Hz %.4f)", cat[(size_t)lp].name.c_str(), l, rr);
        check(l > 0.3 && rr < 0.1 * l, "the filter runs per tap, and a tap's Cutoff lock holds", d);
    }
    // ----- Space: a tap to the right arrives at the right ear first and louder
    {
        Rig r;
        r.P.mix = 1.f, r.P.spaceOn = true, r.P.spaceMix = 1.f;
        PatternData p = onePattern(1.f, 0);
        p.tap[0].pan = 1.f, p.tap[0].angle = 90.f; // v0.4.2: Space has its own direction per tap
        r.e->setPattern(0, p);
        std::vector<float> imp(1, 1.f);
        r.run(imp, 30000);
        int il = 0, ir = 0;
        double ml = 0, mr = 0;
        for (int i = 23900; i < 24200; ++i)
        {
            if (std::fabs(r.L[(size_t)i]) > ml) ml = std::fabs(r.L[(size_t)i]), il = i;
            if (std::fabs(r.R[(size_t)i]) > mr) mr = std::fabs(r.R[(size_t)i]), ir = i;
        }
        char d[96];
        std::snprintf(d, sizeof d, "(right ear %.3f at %d, left %.3f at %d: %.2f ms later)", mr, ir, ml, il, (il - ir) / SR * 1000.0);
        check(mr > ml && il - ir >= 20 && il - ir <= 40, "Space: a tap on the right reaches the right ear first and louder", d);
    }
    // ----- grit and drive change the sound; at zero they leave it exactly alone
    {
        auto runWith = [&](float bits, float gmix, float drv) {
            Rig r;
            r.P.mix = 1.f, r.P.bits = bits, r.P.gritMix = gmix, r.P.gritPlace = 1, r.P.driveAmt = drv;
            r.e->setPattern(0, onePattern(1.f, 0));
            std::vector<float> s((size_t)(SR * 1.5));
            for (size_t i = 0; i < s.size(); ++i)
                s[i] = 0.3f * (float)std::sin(2 * kPi * 220.0 * (double)i / SR);
            return r.run(s, (size_t)(SR * 1.5));
        };
        auto a = runWith(16, 0, 0), b = runWith(4, 1, 0), c = runWith(16, 0, 0.7f);
        Rig plain;
        plain.P.mix = 1.f;
        plain.e->setPattern(0, onePattern(1.f, 0));
        double dA = 0, dB = 0, dC = 0;
        for (size_t i = (size_t)(SR * 0.6); i < (size_t)(SR * 1.4); ++i)
        {
            const double ref = 0.3 * std::sin(2 * kPi * 220.0 * (double)(i - 24000) / SR);
            dA = std::max(dA, std::fabs(a[i] - ref)), dB = std::max(dB, std::fabs(b[i] - ref)), dC = std::max(dC, std::fabs(c[i] - ref));
        }
        char d[96];
        std::snprintf(d, sizeof d, "(off %.1e, 4-bit grit %.3f, drive %.3f)", dA, dB, dC);
        check(dA < 1e-4 && dB > 0.02 && dC > 0.02, "Grit and Drive change the echoes, and leave them alone at zero", d);
    }
    // ----- the drives leave no constant offset (Push, Fuzz, Rectify and a lopsided Fold used to); turned off, the echo is exact again
    {
        double worst = 0, jump = 0, back = 0;
        int worstType = 0;
        for (int type = 0; type < numDriveTypes; ++type)
        {
            Rig r;
            r.P.mix = 1.f, r.P.driveType = type, r.P.driveAmt = 0.8f, r.P.dx.bias = 0.6f, r.P.dx.sym = 0.6f;
            r.e->setPattern(0, onePattern(1.f, 0));
            auto tone = [](size_t from, size_t n) {
                std::vector<float> s(n);
                for (size_t i = 0; i < n; ++i)
                    s[i] = 0.4f * (float)std::sin(2 * kPi * 220.0 * (double)(from + i) / SR);
                return s;
            };
            const size_t on = (size_t)(SR * 3), off = (size_t)(SR * 2);
            auto y = r.run(tone(0, on), on);
            double dc = 0;
            const size_t from = (size_t)(SR * 2);
            for (size_t i = from; i < on; ++i)
                dc += y[i];
            dc = std::fabs(dc / (double)(on - from));
            if (dc > worst)
                worst = dc, worstType = type;
            r.P.driveAmt = 0.f;
            auto z = r.run(tone(on, off), off);
            for (size_t i = 64; i < off; ++i) // what the blocker held fades: no step once the drive is out
                jump = std::max(jump, (double)std::fabs(z[i] - z[i - 1]));
            for (size_t i = off - 4800; i < off; ++i)
                back = std::max(back, std::fabs(z[i] - 0.4 * std::sin(2 * kPi * 220.0 * (double)(on + i - 24000) / SR)));
        }
        char d[128];
        std::snprintf(d, sizeof d, "(largest %.5f, %s; switched off: largest step %.4f, then %.1e from the clean echo)", worst, driveName(worstType), jump, back);
        check(worst < 0.002 && jump < 0.02 && back < 1e-4, "No drive leaves a constant offset, and switching it off is clean", d);
    }
    // ----- Sway: drops cling and slide; the echoes move, and stay finite
    {
        Rig r;
        r.P.mix = 1.f, r.P.sway = 1.f, r.P.swayRate = 1.f, r.P.dropAmt[0] = 1.f, r.P.dropAmt[1] = 1.f, r.P.dropDest[0] = 1, r.P.dropDest[1] = 2; // Droplet 1 Time, 2 Pitch
        r.e->setPattern(0, onePattern(1.f, 0));
        std::vector<float> s((size_t)(SR * 6));
        for (size_t i = 0; i < s.size(); ++i)
            s[i] = 0.3f * (float)std::sin(2 * kPi * 440.0 * (double)i / SR);
        auto y = r.run(s, s.size());
        // the echo's pitch wanders (Doppler from the drop moving the delay, and the slide's droop)
        double lo = 1e9, hi = 0;
        for (int k = 2; k < 11; ++k)
        {
            const double f = freqOf(y, (size_t)(SR * 0.5 * k), (size_t)(SR * 0.5 * k + SR * 0.25));
            if (f > 0)
                lo = std::min(lo, f), hi = std::max(hi, f);
        }
        bool fin = true;
        for (float x : y)
            fin = fin && std::isfinite(x);
        char d[96];
        std::snprintf(d, sizeof d, "(the echo moved between %.1f and %.1f Hz)", lo, hi);
        check(fin && hi - lo > 2.0, "Sway: the raindrops move the echoes", d);
    }

    // ----- Spectral: in tune, and on time (a window's latency taken off the delay)
    {
        Rig r;
        r.P.mix = 1.f;
        r.e->setPattern(0, onePattern(1.f, 12.f, ModeSpectral));
        std::vector<float> s((size_t)(SR * 3));
        for (size_t i = 0; i < s.size(); ++i)
            s[i] = (float)(0.4 * std::sin(2 * kPi * 330.0 * (double)i / SR));
        auto y = r.run(s, (size_t)(SR * 3.4));
        const double got = freqOf(y, (size_t)(SR * 1.3), (size_t)(SR * 2.9)), cents = 1200.0 * std::log2(got / 660.0);
        double held = 0;
        for (size_t i = (size_t)(SR * 1.5); i < (size_t)(SR * 2.5); ++i)
            held = std::max(held, (double)std::fabs(y[i]));
        size_t on = 0;
        for (size_t i = 0; i < y.size(); ++i)
            if (std::fabs(y[i]) > 0.5 * held)
            {
                on = i;
                break;
            }
        const double lateMs = ((double)on - 24000.0) / SR * 1000.0;
        char d[128];
        std::snprintf(d, sizeof d, "(%.1f Hz, %+.1f cents, level %.2f; arrives %+.1f ms from its delay; latency %d)", got, cents, held, lateMs, r.e->specLatency());
        check(std::fabs(cents) < 10.0 && std::fabs(lateMs) < 30.0 && held > 0.15 && held < 0.8, "Spectral +12 st: in tune, at level, its latency taken off", d);
    }
    // ----- Spectral Harmonize: a note between the scale's notes is pulled onto the scale
    {
        Rig r;
        r.P.mix = 1.f, r.P.scale = 1, r.P.root = 60, r.P.spec.harmonize = 1.f; // C major
        r.e->setPattern(0, onePattern(1.f, 0.f, ModeSpectral));
        // 277.18 Hz is C#4 (not in C major): it should come out as C4 or D4
        std::vector<float> s((size_t)(SR * 3));
        for (size_t i = 0; i < s.size(); ++i)
            s[i] = (float)(0.4 * std::sin(2 * kPi * 277.18 * (double)i / SR));
        auto y = r.run(s, (size_t)(SR * 3.2));
        const double got = freqOf(y, (size_t)(SR * 1.4), (size_t)(SR * 2.9));
        const double note = 69.0 + 12.0 * std::log2(got / 440.0);
        char d[96];
        std::snprintf(d, sizeof d, "(C#4 in, %.1f Hz out: note %.2f)", got, note);
        check(std::fabs(note - 60.0) < 0.3 || std::fabs(note - 62.0) < 0.3, "Spectral Harmonize: notes land on the scale", d);
    }
    // ----- the Resonator rings at the tap's note after the sound stops
    {
        Rig r;
        r.P.mix = 1.f, r.P.resOn = true, r.P.resModel = 0, r.P.resFollow = true, r.P.resDecay = 2.f, r.P.resMix = 1.f, r.P.root = 57; // A3 = 220 Hz
        r.e->setPattern(0, onePattern(0.5f, 7.f)); // a fifth up: E4, 329.6 Hz
        std::vector<float> s((size_t)(SR * 0.05));
        uint32_t q = 3;
        for (auto &x : s)
            q = q * 1664525u + 1013904223u, x = ((float)(q >> 9) / 4194304.f - 1.f) * 0.5f;
        auto y = r.run(s, (size_t)(SR * 1.2));
        // after the echo of the noise burst (12000 .. 14400) the ring goes on
        // its pitch by autocorrelation (a string is rich in harmonics: zero crossings would count them)
        double got = 0;
        {
            const size_t a0 = (size_t)(SR * 0.4), len = 9600;
            std::vector<double> ac(600, 0.0);
            double best = -1e30;
            for (int lag = 60; lag < 600; ++lag)
            {
                for (size_t i = a0; i < a0 + len; ++i)
                    ac[(size_t)lag] += (double)y[i] * y[i + (size_t)lag];
                best = std::max(best, ac[(size_t)lag]);
            }
            int bl = 60; // the first peak near the best (the period, not a multiple of it)
            for (int lag = 61; lag < 599; ++lag)
                if (ac[(size_t)lag] >= 0.9 * best && ac[(size_t)lag] >= ac[(size_t)lag - 1] && ac[(size_t)lag] >= ac[(size_t)lag + 1])
                {
                    bl = lag;
                    break;
                }
            double cm = 0, c0 = 0, cp = 0;
            for (size_t i = a0; i < a0 + len; ++i)
                cm += (double)y[i] * y[i + (size_t)bl - 1], c0 += (double)y[i] * y[i + (size_t)bl], cp += (double)y[i] * y[i + (size_t)bl + 1];
            const double den = cm - 2 * c0 + cp, frac = den < 0 ? 0.5 * (cm - cp) / den : 0.0;
            got = SR / ((double)bl + frac);
        }
        double tail = 0;
        for (size_t i = (size_t)(SR * 0.5); i < (size_t)(SR * 0.6); ++i)
            tail = std::max(tail, (double)std::fabs(y[i]));
        char d[96];
        std::snprintf(d, sizeof d, "(rings at %.1f Hz, tail %.3f)", got, tail);
        check(std::fabs(1200.0 * std::log2(got / 329.63)) < 15.0 && tail > 0.003, "Resonator: the echo rings at the tap's note", d);
    }
    // ----- Room, head size and Behind change the 3D sound; velocity softens the echoes
    {
        auto runSpace = [&](float room, float head, bool rear) {
            Rig r;
            r.P.mix = 1.f, r.P.spaceOn = true, r.P.spaceMix = 1.f, r.P.room = room, r.P.headSize = head;
            PatternData p = onePattern(0.5f, 0.f);
            p.tap[0].pan = 0.8f, p.tap[0].rear = rear, p.tap[0].angle = rear ? 126.f : 54.f; // behind: mirrored to the back
            r.e->setPattern(0, p);
            std::vector<float> s((size_t)(SR * 0.6));
            for (size_t i = 0; i < s.size(); ++i)
                s[i] = (float)(0.3 * std::sin(2 * kPi * 3000.0 * (double)i / SR));
            r.run(s, s.size());
            double e = 0;
            for (size_t i = (size_t)(SR * 0.35); i < (size_t)(SR * 0.55); ++i)
                e += (double)r.L[i] * r.L[i] + (double)r.R[i] * r.R[i];
            return std::sqrt(e);
        };
        const double base = runSpace(0, 1, false), rm = runSpace(0.8f, 1, false), bk = runSpace(0, 1, true);
        Rig a, b;
        for (Rig *rr : {&a, &b})
            rr->P.mix = 1.f, rr->e->setPattern(0, onePattern(0.5f, 0.f)), rr->P.velLevel = 1.f, rr->P.velCurve = 1;
        a.P.noteVel = 1.f, b.P.noteVel = 0.3f;
        std::vector<float> s((size_t)(SR * 0.6));
        for (size_t i = 0; i < s.size(); ++i)
            s[i] = (float)(0.3 * std::sin(2 * kPi * 440.0 * (double)i / SR));
        auto ya = a.run(s, s.size()), yb = b.run(s, s.size());
        double pa = 0, pb = 0;
        for (size_t i = (size_t)(SR * 0.4); i < (size_t)(SR * 0.55); ++i)
            pa = std::max(pa, (double)std::fabs(ya[i])), pb = std::max(pb, (double)std::fabs(yb[i]));
        char d[160];
        std::snprintf(d, sizeof d, "(level: plain %.2f, room %.2f, behind %.2f; velocity 1: %.3f, 0.3: %.3f)", base, rm, bk, pa, pb);
        check(std::fabs(rm - base) > 0.02 * base && std::fabs(bk - base) > 0.02 * base && pb < 0.5 * pa, "Space's Room and Behind change the sound; soft notes give softer echoes", d);
    }
    // ----- Droplet (v0.4.1, Sway-like): a droplet to Pan, nothing shared: each tap's pan moves on its own
    {
        Rig r;
        r.P.mix = 1.f, r.P.sway = 1.f, r.P.swayRate = 1.f, r.P.gravity = 0.f;
        for (int q = 0; q < numDrops; ++q)
            r.P.dropAmt[q] = 0.f;
        r.P.dropDest[0] = 3, r.P.dropAmt[0] = 1.f;
        PatternData p = onePattern(0.25f, 0.f);
        p.n = 2, p.tap[1] = p.tap[0], p.tap[1].beats = 0.25f;
        r.e->setPattern(0, p);
        std::vector<float> s((size_t)(SR * 8));
        for (size_t i = 0; i < s.size(); ++i)
            s[i] = 0.3f * (float)std::sin(2 * kPi * 440.0 * (double)i / SR);
        r.run(s, s.size());
        // the two taps' pans differ (their drops wander apart): the balance moves
        double lo = 1e9, hi = -1e9;
        for (int k = 1; k < 16; ++k)
        {
            double el = 0, er = 0;
            for (size_t i = (size_t)(SR * 0.5 * k); i < (size_t)(SR * 0.5 * k + 4800); ++i)
                el += (double)r.L[i] * r.L[i], er += (double)r.R[i] * r.R[i];
            const double bal = (er - el) / (er + el + 1e-12);
            lo = std::min(lo, bal), hi = std::max(hi, bal);
        }
        char d[96];
        std::snprintf(d, sizeof d, "(balance moved between %+.2f and %+.2f)", lo, hi);
        check(hi - lo > 0.05, "Droplet Drift, routed per tap, moves the taps' pan (Droplet itself at 0)", d);
    }
    // ----- Fine and Glide: Fine moves the pitch; Glide gets there gradually
    {
        Rig r;
        r.P.mix = 1.f, r.P.fine = 50.f;
        r.e->setPattern(0, onePattern(0.5f, 0.f));
        std::vector<float> s((size_t)(SR * 2));
        for (size_t i = 0; i < s.size(); ++i)
            s[i] = (float)(0.4 * std::sin(2 * kPi * 330.0 * (double)i / SR));
        auto y = r.run(s, s.size());
        const double c1 = 1200.0 * std::log2(freqOf(y, (size_t)(SR * 0.8), (size_t)(SR * 1.8)) / 330.0);
        Rig g;
        g.P.mix = 1.f, g.P.glideMs = 600.f;
        g.e->setPattern(0, onePattern(0.5f, 0.f));
        g.run(s, (size_t)(SR * 0.6));
        g.e->setPattern(0, onePattern(0.5f, 12.f)); // up an octave, gliding
        std::vector<float> s2(s.begin() + (long)(SR * 0.6), s.end());
        auto y2 = g.run(s2, (size_t)(SR * 1.4));
        const double early = 1200.0 * std::log2(freqOf(y2, (size_t)(SR * 0.1), (size_t)(SR * 0.2)) / 330.0), late = 1200.0 * std::log2(freqOf(y2, (size_t)(SR * 1.2), (size_t)(SR * 1.35)) / 330.0);
        char d[128];
        std::snprintf(d, sizeof d, "(Fine +50: %+.1f cents; gliding up an octave: %+.0f, then %+.0f cents)", c1, early, late);
        check(std::fabs(c1 - 50.0) < 6.0 && early > 50 && early < 1000 && std::fabs(late - 1200.0) < 20.0, "Fine tunes every tap; Glide moves to a new pitch gradually", d);
    }
    // ----- CPU: 32 Crisp taps, all pitched, plus 4 Smooth lanes busy, Tape and the memory rate on
    {
        Rig r;
        PatternData p;
        p.lengthBeats = 4, p.grid = 4, p.n = 32;
        for (int i = 0; i < 32; ++i)
            p.tap[(size_t)i].beats = 0.125f * (i + 1), p.tap[(size_t)i].semi = (float)((i * 5) % 37 - 18), p.tap[(size_t)i].level = 0.5f,
            p.tap[(size_t)i].mode = i < 4 ? ModeSmooth : ModeCrisp, p.tap[(size_t)i].semi = i < 4 ? (float)(3 * i + 3) : p.tap[(size_t)i].semi;
        r.e->setPattern(0, p);
        r.P.mix = 0.5f, r.P.feedback = 0.6f, r.P.tape = true, r.P.memRate = 30000, r.P.sway = 0.5f;
        r.P.fModel = 1, r.P.fPlace = 0, r.P.fCutoff = 20, r.P.fReso = 0.5f, r.P.spaceOn = true, r.P.driveAmt = 0.4f, r.P.gritMix = 0.5f, r.P.bits = 8;
        r.P.resOn = true, r.P.resModel = 1, r.P.room = 0.3f; // v0.3: a modal resonator on every tap, the room, three Spectral lanes
        for (int i = 4; i < 7; ++i)
            p.tap[(size_t)i].mode = ModeSpectral, p.tap[(size_t)i].semi = (float)(2 * i);
        for (int i = 0; i < 32; ++i)
            p.tap[(size_t)i].lockMask = (i % 3 == 0) ? (1u << LkCutoff) : 0u, p.tap[(size_t)i].lockVal[LkCutoff] = (float)(i - 10);
        r.e->setPattern(0, p);
        std::vector<float> s((size_t)(SR * 10));
        uint32_t q = 9;
        for (size_t i = 0; i < s.size(); ++i)
            q = q * 1664525u + 1013904223u, s[i] = (i % 12000 < 2000) ? ((float)(q >> 9) / 4194304.f - 1.f) * 0.5f : 0.3f * std::sin(0.03f * (float)i);
        auto t0 = std::chrono::steady_clock::now();
        r.run(s, s.size(), 128);
        const double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        char d[96];
        std::snprintf(d, sizeof d, "(10 s of audio in %.2f s: %.0f %% of one core)", sec, 100.0 * sec / 10.0);
        const double limit = std::getenv("CI") ? 1.0 : 0.6; // shared CI machines (GitHub's) are slower and noisy: there, only under real time
        check(sec < 10.0 * limit, "heaviest layout (32 pitched taps, 4 Smooth and 3 Spectral lanes, a filter and a resonator per tap, Space and Room, drive, grit, Tape) runs under real time", d);
    }
    std::printf(fails ? "\n%d FAILED\n" : "\nall passed\n", fails);
    return fails ? 1 : 0;
}
