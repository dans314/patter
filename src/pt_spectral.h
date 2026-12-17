// Patter: Spectral, the third way to pitch a tap.
//
// A lane takes what is written into the memory, pulls it apart into its partials (a short-time Fourier transform,
// Hann windows, four overlapping frames per window) and moves those: shifted by the lane's pitch with a phase
// vocoder, so the length stays; pulled onto the scale (Harmonize); blurred over time (Smear); held still (Freeze);
// tilted; thinned to the loud partials (Gate); and scattered in phase (Sparkle). The result goes into the lane's own
// buffer, a window's length later; a Spectral tap reads it with that latency taken off its delay, as Smooth does.
//
// Real-time safe: every buffer is sized in prepare() for the largest window; changing the resolution clears the
// lane and rebuilds its tables in place.
//
// Copyright 2026 Otis Kanno. GPL-3.0-or-later.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace patter
{
struct SpecSettings
{
    float shift{0};      // semitones, on top of the taps' own pitch
    float harmonize{0};  // 0..1: each partial pulled onto the scale
    float smear{0};      // 0..1
    float freeze{0};     // 0..1: how much of the held spectrum
    float tilt{0};       // dB per octave around 1 kHz, -6..6
    float sparkle{0};    // 0..1: random phase
    float gateDb{-90};   // partials this far under the frame's loudest are dropped (-90: off)
    int res{1};          // 0 1024, 1 2048, 2 4096 (at 48 kHz; scaled with the sample rate)
    int freezeMode{0};   // 0 hold while Freeze is up, 1 a new hold each pattern cycle
    int scale{0};
    int root{60};        // MIDI note of the scale's root (the sound's own key)
};

class SpecLane
{
  public:
    static constexpr int kMaxN = 8192;
    std::vector<float> buf; // its output, on the memory's clock
    bool active{false};
    float key{1e9f};        // the pitch it serves, semitones
    int64_t validFrom{0};
    int latency() const { return std::max(0, N - 1); }

    void prepare(double sr, size_t bufLen)
    {
        sampleRate = sr;
        buf.assign(bufLen, 0.f);
        inRing.assign(kMaxN, 0.f), outAcc.assign(2 * kMaxN, 0.f);
        win.assign(kMaxN, 0.f), re.assign(kMaxN, 0.f), im.assign(kMaxN, 0.f);
        const int nb = kMaxN / 2 + 1;
        lastPhase.assign(nb, 0.f), sumPhase.assign(nb, 0.f), sMag.assign(nb, 0.f), sBin.assign(nb, 0.f), smearMag.assign(nb, 0.f), frozenMag.assign(nb, 0.f),
            frozenBin.assign(nb, 0.f), shown.assign(64, 0.f);
        twr.assign(kMaxN, 0.f), twi.assign(kMaxN, 0.f), rev.assign(kMaxN, 0);
        setRes(1);
    }
    // the window for a resolution (scaled so it lasts about the same time at any sample rate)
    static int sizeFor(int res, double sr)
    {
        int n = res <= 0 ? 1024 : res == 1 ? 2048 : 4096;
        if (sr > 70000)
            n *= 2;
        return std::min(n, kMaxN);
    }
    void setRes(int res)
    {
        const int n = sizeFor(res, sampleRate);
        if (n == N && resNow == res)
            return;
        resNow = res, N = n, hop = N / 4;
        for (int i = 0; i < N; ++i)
            win[(size_t)i] = 0.5f - 0.5f * std::cos(2.f * 3.14159265f * (float)i / (float)N);
        int bits = 0;
        while ((1 << bits) < N)
            ++bits;
        for (int i = 0; i < N; ++i)
        {
            int r = 0;
            for (int b = 0; b < bits; ++b)
                r |= ((i >> b) & 1) << (bits - 1 - b);
            rev[(size_t)i] = r;
        }
        // the twiddles of each stage side by side (stage `half` starts at `half`), so the butterflies run several at a time
        for (int half = 1; half < N; half <<= 1)
            for (int k = 0, step = N / (2 * half); k < half; ++k)
            {
                const int i = k * step;
                twr[(size_t)(half + k)] = std::cos(-2.0f * 3.14159265f * (float)i / (float)N), twi[(size_t)(half + k)] = std::sin(-2.0f * 3.14159265f * (float)i / (float)N);
            }
        // the picture's 64 bands
        const float binHz = (float)sampleRate / (float)N;
        for (int b = 0; b < 64; ++b)
        {
            const float f0 = 40.f * std::pow(400.f, (float)b / 64.f), f1 = 40.f * std::pow(400.f, (float)(b + 1) / 64.f);
            bandLo[b] = std::max(1, (int)(f0 / binHz)), bandHi[b] = std::min(N / 2 - 1, std::max(bandLo[b], (int)(f1 / binHz)));
        }
        clear();
    }
    void clear()
    {
        std::fill(inRing.begin(), inRing.end(), 0.f), std::fill(outAcc.begin(), outAcc.end(), 0.f);
        std::fill(lastPhase.begin(), lastPhase.end(), 0.f), std::fill(sumPhase.begin(), sumPhase.end(), 0.f);
        std::fill(smearMag.begin(), smearMag.end(), 0.f), std::fill(frozenMag.begin(), frozenMag.end(), 0.f);
        inPos = 0, sinceFrame = 0, outRead = 0, captured = false;
    }
    void resetAll()
    {
        clear();
        std::fill(buf.begin(), buf.end(), 0.f);
        active = false, key = 1e9f, validFrom = 0;
    }
    // v0.4.9: a Clear on the audio thread: the buffer is not zeroed; what it holds from before `from` reads as silence
    void clearFrom(int64_t from)
    {
        clear();
        active = false, key = 1e9f, validFrom = from;
    }
    // n samples of what was written, at memory time T0; their result lands in buf at T0 (a window late)
    void process(const float *x, int n, int64_t T0, int64_t mask, float semis, const SpecSettings &s, int64_t cycle)
    {
        if (s.freezeMode == 1 && cycle != lastCycle)
            captured = false;
        lastCycle = cycle;
        for (int j = 0; j < n; ++j)
        {
            inRing[(size_t)inPos] = x[j];
            inPos = (inPos + 1) % N;
            if (++sinceFrame >= hop)
                sinceFrame = 0, frame(semis, s);
            // one sample out of the overlap-add
            const float y = outAcc[(size_t)outRead];
            outAcc[(size_t)outRead] = 0.f;
            outRead = (outRead + 1) % (2 * N);
            buf[(size_t)((T0 + j) & mask)] = std::isfinite(y) ? y : 0.f;
        }
    }
    float band(int i) const { return shown[(size_t)std::clamp(i, 0, 63)]; }

  private:
    static void butterflies(float *__restrict ra, float *__restrict ia, float *__restrict rb, float *__restrict ib, const float *__restrict cr, const float *__restrict ci, float sign, int half)
    {
        for (int k = 0; k < half; ++k)
        {
            const float wr = cr[k], wi = sign * ci[k];
            const float xr = rb[k] * wr - ib[k] * wi, xi = rb[k] * wi + ib[k] * wr;
            rb[k] = ra[k] - xr, ib[k] = ia[k] - xi;
            ra[k] += xr, ia[k] += xi;
        }
    }
    void fft(bool inverse)
    {
        for (int i = 0; i < N; ++i)
            if (const int r = rev[(size_t)i]; r > i)
                std::swap(re[(size_t)i], re[(size_t)r]), std::swap(im[(size_t)i], im[(size_t)r]);
        for (int len = 2; len <= N; len <<= 1)
        {
            const int half = len / 2;
            for (int i = 0; i < N; i += len)
                butterflies(&re[(size_t)i], &im[(size_t)i], &re[(size_t)(i + half)], &im[(size_t)(i + half)], &twr[(size_t)half], &twi[(size_t)half], inverse ? -1.f : 1.f, half);
        }
    }
    float rnd() { rng = rng * 1664525u + 1013904223u; return (float)(rng >> 8) * (1.f / 16777216.f); }
    static float snapNote(float note, int scale, int root, float (*snap)(float, int))
    {
        if (scale <= 0)
            return std::round(note);
        return (float)root + snap(std::round(note - (float)root), scale);
    }
    void frame(float semis, const SpecSettings &s)
    {
        const float pi2 = 6.2831853f, expct = pi2 * (float)hop / (float)N;
        // the last N samples, windowed
        for (int i = 0; i < N; ++i)
            re[(size_t)i] = inRing[(size_t)((inPos + i) % N)] * win[(size_t)i], im[(size_t)i] = 0.f;
        fft(false);
        const int nb = N / 2;
        const float ratio = std::exp2(std::clamp(semis + s.shift, -48.f, 48.f) / 12.f);
        const float binHz = (float)sampleRate / (float)N;
        std::fill(sMag.begin(), sMag.begin() + nb + 1, 0.f);
        std::fill(sBin.begin(), sBin.begin() + nb + 1, 0.f);
        float peak = 1e-12f;
        for (int k = 0; k <= nb; ++k)
            peak = std::max(peak, re[(size_t)k] * re[(size_t)k] + im[(size_t)k] * im[(size_t)k]);
        const float gateP = s.gateDb > -89.f ? peak * std::pow(10.f, s.gateDb / 10.f) : -1.f;
        const float harm = std::clamp(s.harmonize, 0.f, 1.f);
        for (int k = 0; k <= nb; ++k)
        {
            const float pr = re[(size_t)k] * re[(size_t)k] + im[(size_t)k] * im[(size_t)k];
            const float mag = std::sqrt(pr), ph = std::atan2(im[(size_t)k], re[(size_t)k]);
            float dp = ph - lastPhase[(size_t)k] - (float)k * expct;
            lastPhase[(size_t)k] = ph;
            dp -= pi2 * std::round(dp / pi2);
            const float trueBin = (float)k + dp * 4.f / pi2; // four frames per window
            if (pr < gateP)
                continue;
            float tb = trueBin * ratio;
            if (harm > 0.001f && tb * binHz > 30.f)
            {
                const float note = 69.f + 12.f * std::log2(tb * binHz / 440.f);
                const float to = snapNote(note, s.scale, s.root, snapToScaleFn);
                tb = 440.f * std::exp2((note + harm * (to - note) - 69.f) / 12.f) / binHz;
            }
            const int idx = (int)std::lround(tb);
            if (idx < 1 || idx >= nb)
                continue;
            if (mag > sMag[(size_t)idx]) // the louder partial owns the bin
                sBin[(size_t)idx] = tb;
            sMag[(size_t)idx] += mag;
        }
        // smear, freeze, tilt
        const float sm = 0.97f * std::clamp(s.smear, 0.f, 1.f), fr = std::clamp(s.freeze, 0.f, 1.f);
        if (fr > 0.001f && !captured)
        {
            for (int k = 0; k <= nb; ++k)
                frozenMag[(size_t)k] = sMag[(size_t)k], frozenBin[(size_t)k] = sBin[(size_t)k] > 0.f ? sBin[(size_t)k] : (float)k;
            captured = true;
        }
        if (fr <= 0.001f && s.freezeMode == 0)
            captured = false;
        const float tilt = std::clamp(s.tilt, -12.f, 12.f);
        for (int k = 1; k < nb; ++k)
        {
            float m = sMag[(size_t)k];
            float b = sBin[(size_t)k] > 0.f ? sBin[(size_t)k] : (float)k;
            if (sm > 0.f)
                smearMag[(size_t)k] = sm * smearMag[(size_t)k] + (1.f - sm) * m, m = smearMag[(size_t)k];
            if (fr > 0.001f)
            {
                if (frozenMag[(size_t)k] > m)
                    b = b + fr * (frozenBin[(size_t)k] - b);
                m = m + fr * (frozenMag[(size_t)k] - m);
            }
            if (std::fabs(tilt) > 0.01f)
                m *= std::pow(10.f, tilt * std::log2(std::max(20.f, (float)k * binHz) / 1000.f) / 20.f);
            sumPhase[(size_t)k] += expct * b;
            if (s.sparkle > 0.001f)
                sumPhase[(size_t)k] += s.sparkle * 3.14159265f * (2.f * rnd() - 1.f);
            sumPhase[(size_t)k] -= pi2 * std::floor(sumPhase[(size_t)k] / pi2);
            re[(size_t)k] = m * std::cos(sumPhase[(size_t)k]), im[(size_t)k] = m * std::sin(sumPhase[(size_t)k]);
            sMag[(size_t)k] = m;
        }
        re[0] = im[0] = re[(size_t)nb] = im[(size_t)nb] = 0.f;
        for (int k = 1; k < nb; ++k) // the mirror half, so the result is real
            re[(size_t)(N - k)] = re[(size_t)k], im[(size_t)(N - k)] = -im[(size_t)k];
        fft(true);
        // windowed again and overlapped: Hann squared at a quarter-window hop sums to 1.5
        const float g = 1.f / (1.5f * (float)N);
        for (int i = 0; i < N; ++i)
            outAcc[(size_t)((outRead + i) % (2 * N))] += re[(size_t)i] * win[(size_t)i] * g;
        // 64 bands for the window's picture (log spaced, 40 Hz .. 16 kHz)
        for (int b = 0; b < 64; ++b)
        {
            float mx = 0;
            for (int k = bandLo[b]; k <= bandHi[b]; ++k)
                mx = std::max(mx, sMag[(size_t)k]);
            const float db = 20.f * std::log10(std::max(1e-7f, mx * 2.f / (float)N));
            shown[(size_t)b] = std::clamp((db + 72.f) / 72.f, 0.f, 1.f);
        }
    }
  public:
    static float (*snapToScaleFn)(float, int);

  private:
    double sampleRate{48000};
    int N{0}, hop{0}, resNow{-1};
    std::vector<float> inRing, outAcc, win, re, im, lastPhase, sumPhase, sMag, sBin, smearMag, frozenMag, frozenBin, shown, twr, twi;
    std::vector<int> rev;
    int bandLo[64]{}, bandHi[64]{};
    int inPos{0}, sinceFrame{0}, outRead{0};
    bool captured{false};
    int64_t lastCycle{-1};
    uint32_t rng{0x2545f491u};
};
inline float (*SpecLane::snapToScaleFn)(float, int) = nullptr;
} // namespace patter
