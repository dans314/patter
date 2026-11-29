// Patter, phase 0: the sound test.
// Renders one pattern of pitched taps four ways, so the pitch methods can be compared by ear:
//   1 dry echoes      the same taps, no pitch (the reference)
//   2 gullay shifter  each tap through Gullay's CleanShifter (two heads, 150 ms windows), as Shift does today
//   3 crisp           sampler-style: each tap reads the buffer faster or slower, in grains that start on the
//                     source's attacks and on the pattern's grid; windowed-sinc reading, anti-aliased going up
//   4 smooth          each tap through Signalsmith Stretch (presetDefault), its latency taken off the tap's delay
// Offline and not real time; the plugin's engine is written later. 48 kHz, 24-bit WAV.
//   patter_soundtest <out dir> [your.wav ...]
// Copyright 2026 Otis Kanno. GPL-3.0-or-later. Signalsmith Stretch / Linear: MIT (libs/).
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "signalsmith-stretch/signalsmith-stretch.h"

static constexpr double SR = 48000.0, BPM = 120.0, PI = 3.14159265358979323846;
static constexpr int STEP = (int)(SR * 60.0 / BPM / 4.0); // a 1/16 at 120 bpm: 6000 samples

// ----- a tap of the pattern
struct Tap
{
    double beats;  // delay, in quarter notes
    float semi;    // pitch
    float level, pan; // pan 0 left .. 1 right
};
struct Pattern
{
    const char *name;
    std::vector<Tap> taps;
};

// ----- WAV in and out
static bool writeWav(const std::string &path, const std::vector<float> &l, const std::vector<float> &r, float gain)
{
    FILE *f = std::fopen(path.c_str(), "wb");
    if (!f)
        return false;
    const uint32_t n = (uint32_t)l.size(), bytes = n * 6;
    auto u32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); };
    auto u16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
    std::fwrite("RIFF", 1, 4, f), u32(36 + bytes), std::fwrite("WAVEfmt ", 1, 8, f), u32(16), u16(1), u16(2), u32((uint32_t)SR),
        u32((uint32_t)SR * 6), u16(6), u16(24), std::fwrite("data", 1, 4, f), u32(bytes);
    for (uint32_t i = 0; i < n; ++i)
        for (float s : {l[i], r[i]})
        {
            int32_t q = (int32_t)std::lround(std::clamp(s * gain, -1.f, 1.f) * 8388607.f);
            uint8_t b[3] = {(uint8_t)(q & 255), (uint8_t)((q >> 8) & 255), (uint8_t)((q >> 16) & 255)};
            std::fwrite(b, 1, 3, f);
        }
    std::fclose(f);
    return true;
}
// a PCM (16/24/32-bit) or float WAV, mixed to mono, resampled to 48 kHz (linear; fine for a test source)
static bool readWav(const std::string &path, std::vector<float> &out)
{
    FILE *f = std::fopen(path.c_str(), "rb");
    if (!f)
        return false;
    std::vector<uint8_t> d;
    uint8_t buf[65536];
    size_t k;
    while ((k = std::fread(buf, 1, sizeof buf, f)) > 0)
        d.insert(d.end(), buf, buf + k);
    std::fclose(f);
    if (d.size() < 44 || std::memcmp(d.data(), "RIFF", 4) || std::memcmp(d.data() + 8, "WAVE", 4))
        return false;
    int fmt = 0, ch = 0, bits = 0;
    double rate = 0;
    size_t p = 12;
    auto rd16 = [&](size_t o) { return (int)(d[o] | (d[o + 1] << 8)); };
    auto rd32 = [&](size_t o) { return (uint32_t)(d[o] | (d[o + 1] << 8) | (d[o + 2] << 16) | ((uint32_t)d[o + 3] << 24)); };
    while (p + 8 <= d.size())
    {
        uint32_t sz = rd32(p + 4);
        if (!std::memcmp(d.data() + p, "fmt ", 4))
        {
            fmt = rd16(p + 8), ch = rd16(p + 10), rate = rd32(p + 12), bits = rd16(p + 22);
            if (fmt == 0xFFFE && sz >= 26)
                fmt = rd16(p + 32);
        }
        else if (!std::memcmp(d.data() + p, "data", 4) && ch > 0 && bits >= 16)
        {
            const size_t bps = (size_t)bits / 8, frames = std::min<size_t>(sz, d.size() - p - 8) / (bps * (size_t)ch);
            std::vector<float> mono(frames);
            for (size_t i = 0; i < frames; ++i)
            {
                double s = 0;
                for (int c = 0; c < ch; ++c)
                {
                    size_t o = p + 8 + (i * (size_t)ch + (size_t)c) * bps;
                    if (fmt == 3 && bits == 32)
                    {
                        float v;
                        std::memcpy(&v, d.data() + o, 4);
                        s += v;
                    }
                    else if (bits == 16)
                        s += (int16_t)rd16(o) / 32768.0;
                    else if (bits == 24)
                        s += (double)((int32_t)((d[o] << 8) | (d[o + 1] << 16) | ((uint32_t)d[o + 2] << 24)) >> 8) / 8388608.0;
                    else if (bits == 32)
                        s += (int32_t)rd32(o) / 2147483648.0;
                }
                mono[i] = (float)(s / ch);
            }
            const double step = rate / SR;
            out.clear();
            for (double x = 0; x + 1 < (double)frames && out.size() < (size_t)(SR * 8); x += step)
            {
                size_t i = (size_t)x;
                out.push_back(mono[i] + (float)(x - (double)i) * (mono[i + 1] - mono[i]));
            }
            return !out.empty();
        }
        p += 8 + sz + (sz & 1);
    }
    return false;
}

// ----- test sources (mono, made here so the test needs no files)
static std::vector<float> srcPluck() // a phrase of three plucked notes, then a single note: sharp attacks, decays
{
    std::vector<float> o((size_t)(SR * 2.0), 0.f);
    uint32_t rng = 1;
    auto noise = [&]() { rng = rng * 1664525u + 1013904223u; return (float)((rng >> 9) * (1.0 / 4194304.0) - 1.0); };
    auto pluck = [&](double at, double hz, double len, float vel) {
        int n = (int)(SR / hz);
        std::vector<float> line((size_t)n);
        for (auto &v : line)
            v = noise() * vel;
        size_t s0 = (size_t)(at * SR);
        for (size_t i = 0; i < (size_t)(len * SR) && s0 + i < o.size(); ++i)
        {
            size_t j = i % (size_t)n, k = (i + 1) % (size_t)n;
            float y = 0.996f * 0.5f * (line[j] + line[k]);
            line[j] = y;
            o[s0 + i] += y;
        }
    };
    pluck(0.00, 261.63, 0.45, 0.8f), pluck(0.25, 329.63, 0.45, 0.6f), pluck(0.50, 392.00, 0.9, 0.7f);
    return o;
}
static std::vector<float> srcDrums() // one bar of kick, snare and hats
{
    std::vector<float> o((size_t)(SR * 2.0), 0.f);
    uint32_t rng = 7;
    auto noise = [&]() { rng = rng * 1664525u + 1013904223u; return (float)((rng >> 9) * (1.0 / 4194304.0) - 1.0); };
    auto kick = [&](double at) {
        double ph = 0;
        for (int i = 0; i < (int)(0.35 * SR); ++i)
        {
            double t = i / SR, f = 45 + 110 * std::exp(-t * 30);
            ph += 2 * PI * f / SR;
            size_t k = (size_t)(at * SR) + (size_t)i;
            if (k < o.size())
                o[k] += (float)(0.9 * std::sin(ph) * std::exp(-t * 9));
        }
    };
    auto snare = [&](double at) {
        float lp = 0;
        for (int i = 0; i < (int)(0.25 * SR); ++i)
        {
            double t = i / SR;
            lp += 0.5f * (noise() - lp);
            size_t k = (size_t)(at * SR) + (size_t)i;
            if (k < o.size())
                o[k] += (float)((0.45 * lp + 0.25 * std::sin(2 * PI * 190 * t)) * std::exp(-t * 18));
        }
    };
    auto hat = [&](double at, float v) {
        float prev = 0;
        for (int i = 0; i < (int)(0.06 * SR); ++i)
        {
            float x = noise(), hp = x - prev;
            prev = x;
            size_t k = (size_t)(at * SR) + (size_t)i;
            if (k < o.size())
                o[k] += (float)(v * hp * std::exp(-i / SR * 60));
        }
    };
    const double q = 0.5;
    kick(0), kick(2 * q), kick(2.5 * q), snare(q), snare(3 * q);
    for (int i = 0; i < 8; ++i)
        hat(i * q / 2, i % 2 ? 0.12f : 0.2f);
    return o;
}
static std::vector<float> srcVoice() // a sung-like "ah" to "oh": a buzzy tone through formants, with vibrato
{
    std::vector<float> o((size_t)(SR * 2.0), 0.f);
    struct Bp { double b0, a1, a2, x1{0}, x2{0}, y1{0}, y2{0}; };
    double ph = 0;
    for (int i = 0; i < (int)(1.4 * SR); ++i)
    {
        double t = i / SR, f0 = 220 * (1 + 0.006 * std::sin(2 * PI * 5.5 * t) * std::min(1.0, t * 2));
        ph += f0 / SR;
        ph -= std::floor(ph);
        double saw = 2 * ph - 1;
        double env = std::min(1.0, t / 0.04) * std::min(1.0, (1.4 - t) / 0.15);
        double w = std::min(1.0, t / 1.2); // ah -> oh
        double F[3] = {800 + (450 - 800) * w, 1150 + (800 - 1150) * w, 2900 + (2830 - 2900) * w}, A[3] = {1, 0.5, 0.25};
        double y = 0;
        static double s1[3], s2[3];
        for (int k = 0; k < 3; ++k)
        {
            double r = std::exp(-PI * 90 / SR), c = 2 * r * std::cos(2 * PI * F[k] / SR);
            double v = (1 - r) * saw + c * s1[k] - r * r * s2[k];
            s2[k] = s1[k], s1[k] = v;
            y += A[k] * v;
        }
        o[(size_t)i] = (float)(0.35 * y * env);
    }
    return o;
}

// ----- method 2: Gullay's CleanShifter, as it is in Gullay's gy_fx.h (v0.8.2)
struct CleanShifter
{
    std::vector<float> buf;
    int mask{0}, w{0};
    float phase{0}, ratio{1}, win{7200};
    void prepare(double sr)
    {
        int n = 1;
        while (n < (int)(0.4 * sr))
            n <<= 1;
        buf.assign((size_t)n, 0.f);
        mask = n - 1;
        win = (float)std::clamp(0.15 * sr, 512.0, (double)n / 2 - 4);
    }
    void setSemitones(float st) { ratio = std::exp2(st / 12.f); }
    float delaySamples() const { return 0.5f * win; }
    float read(float d) const
    {
        float pos = (float)w - d;
        int i = (int)std::floor(pos);
        float f = pos - (float)i;
        float a = buf[(size_t)(i & mask)], b = buf[(size_t)((i + 1) & mask)];
        return a + f * (b - a);
    }
    float process(float x)
    {
        buf[(size_t)(w & mask)] = x;
        phase += (1.f - ratio) / win;
        phase -= std::floor(phase);
        float p2 = phase + 0.5f;
        p2 -= std::floor(p2);
        float s1 = std::sin(3.14159265f * phase), s2 = std::sin(3.14159265f * p2);
        float y = read(phase * win + 1.f) * s1 * s1 + read(p2 * win + 1.f) * s2 * s2;
        ++w;
        return y;
    }
};

// ----- method 3: Crisp
// windowed-sinc reading: 32 points, Blackman-Harris window, cutoff lowered by 1/ratio going up (no aliasing)
static float sincRead(const std::vector<float> &x, double pos, double ratio)
{
    constexpr int H = 16;
    const double fc = 0.5 * 0.94 * std::min(1.0, 1.0 / ratio); // cycles per sample
    const long i0 = (long)std::floor(pos);
    const double fr = pos - (double)i0;
    double acc = 0, wsum = 0;
    for (int k = -H + 1; k <= H; ++k)
    {
        long j = i0 + k;
        double t = (double)k - fr;
        double u = (t + H) / (2.0 * H); // 0..1 across the window
        if (u <= 0 || u >= 1)
            continue;
        double win = 0.35875 - 0.48829 * std::cos(2 * PI * u) + 0.14128 * std::cos(4 * PI * u) - 0.01168 * std::cos(6 * PI * u);
        double s = t == 0 ? 2 * fc : std::sin(2 * PI * fc * t) / (PI * t);
        double c = s * win;
        wsum += c;
        if (j >= 0 && j < (long)x.size())
            acc += c * x[(size_t)j];
    }
    return (float)(wsum != 0 ? acc / wsum : 0.0);
}
// attacks in the source: a fast envelope jumping well over a slow one
static std::vector<long> findOnsets(const std::vector<float> &x)
{
    std::vector<long> on;
    double fast = 0, slow = 0;
    const double af = 1 - std::exp(-1 / (0.002 * SR)), as = 1 - std::exp(-1 / (0.060 * SR));
    long last = -1000000;
    for (long i = 0; i < (long)x.size(); ++i)
    {
        double a = std::fabs(x[(size_t)i]);
        fast += af * (a - fast), slow += as * (a - slow);
        if (fast > 0.02 && fast > 2.2 * slow + 0.004 && i - last > (long)(0.06 * SR))
            on.push_back(std::max(0L, i - (long)(0.003 * SR))), last = i; // a little before, to keep the whole attack
    }
    return on;
}
// one tap: grains begin on source attacks (short fade in: the attack is kept whole) and on the grid (longer
// crossfade: hides the seam in a held note). Going up, a grain may not catch the write head, so it is cut short.
static void crispTap(const std::vector<float> &src, const std::vector<long> &onsets, long delay, double ratio, std::vector<float> &out)
{
    const long N = (long)out.size();
    const long fadeOn = (long)(0.001 * SR), fadeGrid = (long)(0.012 * SR);
    const long gmax = ratio > 1.0 ? (long)((double)(delay - 40) / (ratio - 1.0)) : N; // keep 40 samples behind the head
    // grain starts, in source time: attacks and grid steps (both as source positions)
    struct Start { long at; bool attack; };
    std::vector<Start> st;
    for (long g = 0; g < (long)src.size(); g += STEP)
        st.push_back({g, false});
    for (long a : onsets)
        st.push_back({a, true});
    std::sort(st.begin(), st.end(), [](const Start &a, const Start &b) { return a.at < b.at; });
    // an attack replaces a grid start close to it
    std::vector<Start> s2;
    for (size_t i = 0; i < st.size(); ++i)
    {
        if (!st[i].attack)
        {
            bool near = false;
            for (size_t j = 0; j < st.size(); ++j)
                near = near || (st[j].attack && std::labs(st[j].at - st[i].at) < (long)(0.04 * SR));
            if (near)
                continue;
        }
        s2.push_back(st[i]);
    }
    // split grains that would catch the write head
    std::vector<Start> g;
    for (size_t i = 0; i < s2.size(); ++i)
    {
        long end = i + 1 < s2.size() ? s2[i + 1].at : (long)src.size() + delay;
        g.push_back(s2[i]);
        for (long t = s2[i].at + gmax; t < end - fadeGrid; t += gmax)
            g.push_back({t, false});
    }
    // where each grain reads from. On an attack: exactly there. Elsewhere (a seam inside a held sound): slid by up to
    // +-15 ms so its first 12 ms line up with what the grain before would have played (WSOLA): no phase jump
    std::vector<double> from(g.size());
    const long slide = (long)(0.015 * SR);
    auto lin = [&](double p) { long i = (long)std::floor(p); double f = p - (double)i; if (i < 0 || i + 1 >= (long)src.size()) return 0.0; return src[(size_t)i] + f * (src[(size_t)i + 1] - src[(size_t)i]); };
    for (size_t i = 0; i < g.size(); ++i)
    {
        from[i] = (double)g[i].at;
        if (g[i].attack || i == 0)
            continue;
        const long T = g[i].at + delay; // output time of the seam
        const double oldPos = from[i - 1] + ratio * (double)(T - (g[i - 1].at + delay)); // where the old grain is now
        long lo = -slide, hi = slide;
        if (ratio > 1.0) // going up, the new grain may not start nearer the write head than planned
            hi = 0;
        double best = -1e30;
        long bestD = 0;
        for (long dlt = lo; dlt <= hi; ++dlt)
        {
            double c = 0, e = 1e-12;
            for (long k = 0; k < fadeGrid; k += 2)
            {
                const double a = lin(oldPos + ratio * (double)k), b = lin((double)g[i].at + (double)dlt + ratio * (double)k);
                c += a * b, e += b * b;
            }
            const double score = c / std::sqrt(e);
            if (score > best)
                best = score, bestD = dlt;
        }
        from[i] = (double)(g[i].at + bestD);
    }
    // play: each grain starts at output time start + delay, reading the source from its 'from' at ratio
    for (size_t i = 0; i < g.size(); ++i)
    {
        const long t0 = g[i].at + delay, fin = g[i].attack ? fadeOn : fadeGrid;
        const long next = i + 1 < g.size() ? g[i + 1].at + delay : N;
        const long nextFade = i + 1 < g.size() ? (g[i + 1].attack ? fadeOn : fadeGrid) : 0;
        const long t1 = std::min(N, next + nextFade); // this grain fades out while the next fades in
        for (long t = t0; t < t1; ++t)
        {
            const double pos = from[i] + ratio * (double)(t - t0);
            if (pos + 17.0 > (double)t)
                break; // never past what has been written by now (source sample j is written at time j; sinc looks 16 ahead)
            // equal-gain fades (sin^2 / cos^2 sum to 1): the grains either side of a seam are lined up, so they add
            // like one signal (an equal-power fade would bump the level 3 dB at every seam)
            double w = 1.0;
            if (t - t0 < fin)
                w = std::pow(std::sin(0.5 * PI * (double)(t - t0) / (double)fin), 2.0);
            if (t >= next && nextFade > 0)
                w *= std::pow(std::cos(0.5 * PI * (double)(t - next) / (double)nextFade), 2.0);
            out[(size_t)t] += (float)(w * sincRead(src, pos, ratio));
        }
    }
}

// ----- render one pattern over one source, all four methods
static void render(const std::string &dir, const std::string &tag, const std::vector<float> &srcIn, const Pattern &pat)
{
    const long dmax = (long)(std::max_element(pat.taps.begin(), pat.taps.end(), [](const Tap &a, const Tap &b) { return a.beats < b.beats; })->beats * SR * 60.0 / BPM);
    std::vector<float> src = srcIn;
    const long N = (long)src.size() + dmax + (long)(1.5 * SR);
    src.resize((size_t)N, 0.f);
    const auto onsets = findOnsets(src);
    const char *names[4] = {"1 dry echoes", "2 gullay shifter", "3 crisp", "4 smooth"};
    std::vector<float> L[4], R[4];
    double secs[4] = {0, 0, 0, 0};
    for (int m = 0; m < 4; ++m)
    {
        L[m].assign((size_t)N, 0.f), R[m].assign((size_t)N, 0.f);
        auto t0 = std::chrono::steady_clock::now();
        for (const Tap &tp : pat.taps)
        {
            const long d = (long)std::lround(tp.beats * SR * 60.0 / BPM);
            const double ratio = std::exp2(tp.semi / 12.0);
            std::vector<float> y((size_t)N, 0.f);
            if (m == 0)
                for (long t = d; t < N; ++t)
                    y[(size_t)t] = src[(size_t)(t - d)];
            else if (m == 1)
            {
                CleanShifter cs;
                cs.prepare(SR), cs.setSemitones(tp.semi);
                const long dd = std::max(0L, d - (long)cs.delaySamples()); // its half window taken off the delay
                for (long t = 0; t < N; ++t)
                    y[(size_t)t] = cs.process(t >= dd ? src[(size_t)(t - dd)] : 0.f);
            }
            else if (m == 2)
            {
                if (tp.semi == 0.f)
                    for (long t = d; t < N; ++t)
                        y[(size_t)t] = src[(size_t)(t - d)];
                else
                    crispTap(src, onsets, d, ratio, y);
            }
            else
            {
                if (tp.semi == 0.f) // unpitched taps bypass the stretcher
                    for (long t = d; t < N; ++t)
                        y[(size_t)t] = src[(size_t)(t - d)];
                else
                {
                    signalsmith::stretch::SignalsmithStretch<float> sx;
                    sx.presetDefault(1, (float)SR);
                    sx.setTransposeSemitones(tp.semi);
                    const long lat = sx.inputLatency() + sx.outputLatency();
                    const long dd = std::max(0L, d - lat);
                    std::vector<float> in(64), ob(64);
                    for (long t = 0; t < N; t += 64)
                    {
                        const int n = (int)std::min<long>(64, N - t);
                        for (int i = 0; i < n; ++i)
                            in[(size_t)i] = t + i >= dd ? src[(size_t)(t + i - dd)] : 0.f;
                        float *ip[1] = {in.data()}, *op[1] = {ob.data()};
                        sx.process(ip, n, op, n);
                        for (int i = 0; i < n; ++i)
                            y[(size_t)(t + i)] = ob[(size_t)i];
                    }
                }
            }
            const float gl = tp.level * (float)std::cos(0.5 * PI * tp.pan), gr = tp.level * (float)std::sin(0.5 * PI * tp.pan);
            for (long t = 0; t < N; ++t)
                L[m][(size_t)t] += gl * y[(size_t)t], R[m][(size_t)t] += gr * y[(size_t)t];
        }
        secs[m] = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        for (long t = 0; t < N; ++t) // the dry sound first, in the middle
            L[m][(size_t)t] += 0.7f * src[(size_t)t], R[m][(size_t)t] += 0.7f * src[(size_t)t];
    }
    float peak = 1e-6f; // one gain for all four, so they compare at the same level
    for (int m = 0; m < 4; ++m)
        for (long t = 0; t < N; ++t)
            peak = std::max({peak, std::fabs(L[m][(size_t)t]), std::fabs(R[m][(size_t)t])});
    for (int m = 0; m < 4; ++m)
    {
        std::string p = dir + "/" + tag + " - " + pat.name + " - " + names[m] + ".wav";
        writeWav(p, L[m], R[m], 0.89f / peak);
        std::printf("  %-44s %6.2f s audio, rendered in %6.3f s\n", (tag + " / " + pat.name + " / " + names[m]).c_str(), N / SR, secs[m]);
    }
}

int main(int argc, char **argv)
{
    if (argc < 2)
    {
        std::fprintf(stderr, "usage: patter_soundtest <out dir> [your.wav ...]\n");
        return 1;
    }
    const std::string dir = argv[1];
    if (argc > 2 && std::string(argv[2]) == "--check") // single taps on a held 330 Hz sine, for measuring pitch and noise
    {
        std::vector<float> sine((size_t)(SR * 1.5));
        for (size_t i = 0; i < sine.size(); ++i)
            sine[i] = (float)(0.5 * std::sin(2 * PI * 330.0 * (double)i / SR) * std::min(1.0, i / (0.01 * SR)) * std::min(1.0, (double)(sine.size() - i) / (0.01 * SR)));
        for (float st : {7.f, 12.f, 24.f, -12.f, -24.f})
        {
            char nm[32];
            std::snprintf(nm, sizeof nm, "check%+g", (double)st);
            render(dir, nm, sine, Pattern{"one", {{1.0, st, 1.f, 0.5f}}});
        }
        return 0;
    }
    // a melody over two bars, every tap an 1/8 apart, in C minor: the core use (one phrase comes back as a tune)
    const Pattern melody{"melody", {{0.5, 0, 0.85f, 0.35f}, {1.0, 3, 0.8f, 0.65f}, {1.5, 7, 0.75f, 0.3f}, {2.0, 12, 0.7f, 0.7f},
                                    {2.5, 10, 0.65f, 0.4f}, {3.0, 7, 0.6f, 0.6f}, {3.5, 5, 0.55f, 0.35f}, {4.0, -5, 0.6f, 0.65f}}};
    // the edges: two octaves up and down, fifths, and a few cents of detune
    const Pattern wide{"wide", {{0.5, 12, 0.8f, 0.3f}, {1.0, -12, 0.8f, 0.7f}, {1.5, 19, 0.7f, 0.35f}, {2.0, -24, 0.8f, 0.65f},
                                {2.5, 24, 0.6f, 0.4f}, {3.0, 7.15f, 0.65f, 0.6f}, {3.5, -7, 0.65f, 0.5f}}};
    std::vector<std::pair<std::string, std::vector<float>>> srcs = {{"pluck", srcPluck()}, {"drums", srcDrums()}, {"voice", srcVoice()}};
    for (int i = 2; i < argc; ++i)
    {
        std::vector<float> s;
        std::string nm = argv[i];
        nm = nm.substr(nm.find_last_of("/\\") + 1);
        nm = nm.substr(0, nm.find_last_of('.'));
        if (readWav(argv[i], s))
        {
            if (s.size() > (size_t)(SR * 4))
                s.resize((size_t)(SR * 4)); // the first 4 s
            srcs.push_back({nm, s});
        }
        else
            std::fprintf(stderr, "could not read %s (PCM or float WAV only)\n", argv[i]);
    }
    {
        signalsmith::stretch::SignalsmithStretch<float> sx;
        sx.presetDefault(1, (float)SR);
        std::printf("Signalsmith presetDefault at 48 kHz: input latency %d, output latency %d samples (%.1f ms)\n", sx.inputLatency(), sx.outputLatency(),
                    1000.0 * (sx.inputLatency() + sx.outputLatency()) / SR);
        sx.presetDefault(1, (float)SR, true);
        std::printf("  with splitComputation: %d + %d samples (%.1f ms)\n", sx.inputLatency(), sx.outputLatency(), 1000.0 * (sx.inputLatency() + sx.outputLatency()) / SR);
    }
    for (auto &[nm, s] : srcs)
    {
        render(dir, nm, s, melody);
        render(dir, nm, s, wide);
    }
    return 0;
}
