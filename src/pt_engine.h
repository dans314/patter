// Patter: the audio engine.
//
// A tap delay for melodies. The input (summed to mono) is written into one buffer; up to 32 taps read it back,
// each at its own delay (its place in the pattern) with its own pitch, level, pan, filter, length, chance and
// condition. Two ways to pitch a tap:
//   Crisp  (default) sampler-style: the read head runs faster or slower through the buffer, in grains. A grain
//          starts on each attack in the sound (so the attack plays whole) and on each step of the pattern's grid;
//          a seam inside a held sound is slid by up to 15 ms so the two grains line up (WSOLA), and crossfaded
//          with equal-gain fades. Windowed-sinc reading, its cutoff lowered going up, so nothing aliases.
//   Smooth Signalsmith Stretch, in shared lanes: each lane pitches what is written, into its own buffer, and a
//          Smooth tap reads the lane nearest its pitch, its delay shortened by the stretcher's latency.
// The feedback either repeats the whole pattern (Repeat: what was heard comes round again at the same pitches)
// or feeds the taps back in (Climb: pitches stack on each repeat). Eight pattern slots, with a morph between.
//
// Real-time safe: everything is allocated in prepare(); process() never allocates, locks or does I/O.
// Every read is at least 64 samples behind the write head and the engine works in blocks of at most 32, so a
// block's reads only ever see samples written before the block began.
//
// Copyright 2026 Otis Kanno. GPL-3.0-or-later.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "signalsmith-stretch/signalsmith-stretch.h"
#include "pt_fx.h"
#include "pt_tape.h"
#include "pt_tapo_tables.h"
#include "pt_spectral.h"

#ifndef PT_SPEC_LANES
#define PT_SPEC_LANES 3 // shared Spectral lanes
#endif
#ifndef PT_SMOOTH_LANES
#define PT_SMOOTH_LANES 4 // shared Signalsmith stretchers (compile-time, to compare against one per tap: 32)
#endif

namespace patter
{
static constexpr int kTaps = 32, kSlots = 8, kSnapSlots = 8, kAllSlots = kSlots + kSnapSlots, kLanes = PT_SMOOTH_LANES, kSpecLanes = PT_SPEC_LANES, kCtl = 32, kWave = 128;
// slots 0-7 are the pattern slots you see; 8-15 hold the eight snapshots' own patterns
static constexpr double kPi = 3.14159265358979323846;

// ----- trig conditions (Elektron style), the same list the window shows
struct Cond { int a, b; bool neg; int special; }; // special: 0 A:B / Always, 1 First, 2 Not First
inline const std::vector<Cond> &condList()
{
    static const std::vector<Cond> l = [] {
        std::vector<Cond> v{{0, 0, false, 0}};
        for (int b = 2; b <= 8; ++b)
            for (int a = 1; a <= b; ++a)
                v.push_back({a, b, false, 0});
        for (int b = 2; b <= 4; ++b)
            for (int a = 1; a <= b; ++a)
                v.push_back({a, b, true, 0});
        v.push_back({0, 0, false, 1});
        v.push_back({0, 0, false, 2});
        return v;
    }();
    return l;
}
inline std::string condName(int i)
{
    const auto &l = condList();
    if (i <= 0 || i >= (int)l.size())
        return "Always";
    const auto &c = l[(size_t)i];
    if (c.special == 1)
        return "First";
    if (c.special == 2)
        return "Not first";
    return std::string(c.neg ? "Not " : "") + std::to_string(c.a) + ":" + std::to_string(c.b);
}

// ----- scales for pitch snap (semitones above the root)
static constexpr int numScales = 12;
inline const char *scaleName(int i)
{
    static const char *n[numScales] = {"Off", "Major", "Minor", "Dorian", "Phrygian", "Lydian", "Mixolydian", "Harmonic minor",
                                       "Major pentatonic", "Minor pentatonic", "Blues", "Whole tone"};
    return n[std::clamp(i, 0, numScales - 1)];
}
inline float snapToScale(float st, int scale)
{
    static const int sc[numScales][8] = {{0}, {7, 0, 2, 4, 5, 7, 9, 11}, {7, 0, 2, 3, 5, 7, 8, 10}, {7, 0, 2, 3, 5, 7, 9, 10},
                                         {7, 0, 1, 3, 5, 7, 8, 10}, {7, 0, 2, 4, 6, 7, 9, 11}, {7, 0, 2, 4, 5, 7, 9, 10},
                                         {7, 0, 2, 3, 5, 7, 8, 11}, {5, 0, 2, 4, 7, 9}, {5, 0, 3, 5, 7, 10}, {6, 0, 3, 5, 6, 7, 10},
                                         {6, 0, 2, 4, 6, 8, 10}};
    if (scale <= 0 || scale >= numScales)
        return st;
    const int n = sc[scale][0];
    const float oct = std::floor(st / 12.f), within = st - 12.f * oct;
    float best = 0, bd = 1e9f;
    for (int k = 1; k <= n + 1; ++k) // the root an octave up as well
    {
        float deg = k <= n ? (float)sc[scale][k] : 12.f;
        if (std::fabs(deg - within) < bd)
            bd = std::fabs(deg - within), best = deg;
    }
    return 12.f * oct + best;
}

// ----- parameter locks (Elektron style): a tap can hold its own value of these settings
enum LockId { LkTranspose = 0, LkDepth, LkDrive, LkBits, LkGritRate, LkGritMix, LkCutoff, LkReso, LkMorph, LkFSend, LkFMix, LkSway, numLocks };
inline const char *lockName(int k)
{
    static const char *n[numLocks] = {"Transpose", "Pitch Depth", "Drive", "Bits", "Grit Rate", "Grit Mix", "Filter Cutoff", "Filter Reso", "Filter Morph", "Filter Send", "Filter Mix", "Droplet"};
    return n[std::clamp(k, 0, numLocks - 1)];
}

// a tap's pitch: its own (semitones, cents) scaled by Depth, plus Transpose. With a scale, the tap's pitch and the
// Transpose each land on the scale, and so does their sum (the cents stay: they are a detune)
// chroma (v0.4): the tap was set by semitone, off the scale on purpose: only Transpose stays on the scale
inline float tapPitch(float semi, float cents, float depth, float transpose, int scale, bool chroma = false)
{
    if (scale <= 0)
        return (semi + 0.01f * cents) * depth + transpose;
    if (chroma)
        return std::round(semi * depth) + snapToScale(std::round(transpose), scale) + 0.01f * cents;
    const float a = snapToScale(std::round(semi * depth), scale), t = snapToScale(std::round(transpose), scale);
    return snapToScale(a + t, scale) + 0.01f * cents;
}

// ----- a tap and a pattern (what the window edits and the state saves)
enum FiltType { FiltOff = 0, FiltLow, FiltHigh, FiltBand };
enum PitchMode { ModeCrisp = 0, ModeSmooth = 1, ModeSpectral = 2 };
struct TapData
{
    bool on{true};
    float beats{0.5f};   // delay, in quarter notes (> 0)
    float nudge{0};      // micro-timing, in 1/16 notes (-0.5 .. 0.5)
    float semi{0};       // -24 .. 24
    float cents{0};      // -50 .. 50
    int mode{ModeCrisp};
    float level{0.8f};   // 0..1
    float pan{0.5f};     // 0 left .. 1 right
    int filt{FiltOff};
    float cutoff{2000};  // Hz
    float reso{0.2f};    // 0..1
    float length{1};     // share of the pattern's cycle the tap stays open after its step (1: always, an ordinary echo)
    float chance{1};     // 0..1, per cycle
    int cond{0};         // into condList()
    float height{0};     // Space: -1 below .. 1 above
    float distance{0};   // Space: 0 close .. 1 far
    bool rear{false};    // Space: behind you (its pan mirrored to the back)
    int ratchet{1};      // v0.4: the echo plays 1-8 times inside its step
    int rShape{0};       // 0 even, 1 speeding up, 2 slowing down
    float rFade{0.3f};   // each repeat this much quieter (0..1)
    bool chroma{false};  // set by semitone: its note stays off the scale
    // v0.4.2 Space, its own (independent of Pan): direction in degrees (0 ahead, +90 right, ±180 behind), width,
    // and a move: 0 Static, 1 Orbit, 2 Swing, 3 Rise, 4 Approach (speed 0..1 = 0.05..2 Hz, range 0..1)
    float angle{0}, width{0};
    int move{0};
    float mSpeed{0.3f}, mRange{0.5f};
    uint32_t lockMask{0};            // which settings this tap locks
    float lockVal[numLocks]{};       // and their values (in the parameters' own units)
    bool locked(int k) const { return (lockMask >> k) & 1u; }
};
struct PatternData
{
    float lengthBeats{4}; // the cycle (and the Repeat feedback's time), quarter notes
    float grid{4};        // steps per quarter note: 1 (1/4), 2 (1/8), 3 (1/8T), 4 (1/16), 6 (1/16T), 8, 16; dotted: 4/3 (1/8D), 8/3 (1/16D)
    int n{0};
    std::array<TapData, kTaps> tap{};
};

// ----- every setting the engine needs (plain values; the plugin turns its parameters into these)
static constexpr int numLfoShapes = 11, numLfoDivs = 10, numModSlots = 16, numLfos = 3, numDrops = 7;
// v0.4.1: Gullay's shapes; 0 is the drawn curve
inline const char *lfoShapeName(int i) { static const char *n[] = {"Drawn", "Sine", "Triangle", "Ramp", "Square", "Pump", "Swell", "Bounce", "Stairs", "S&H", "Steps"}; return n[std::clamp(i, 0, numLfoShapes - 1)]; }
static constexpr double lfoDivBeats[numLfoDivs] = {0.25, 0.5, 1, 2, 4, 8, 16, 32, 64, 128};
inline const char *lfoDivName(int i) { static const char *n[] = {"1/16", "1/8", "1/4", "1/2", "1 bar", "2 bars", "4 bars", "8 bars", "16 bars", "32 bars"}; return n[std::clamp(i, 0, numLfoDivs - 1)]; }
// v0.4.1: the raindrop sources went (Droplet is Sway-like now, with its own seven destinations); LFO 3 came
enum ModSource { SrcNone = 0, SrcLfo1, SrcLfo2, SrcRandom, SrcFollower, SrcModWheel, SrcVelocity, SrcLfo3, SrcWeather, numModSources };
inline const char *modSourceName(int i) { static const char *n[] = {"None", "LFO 1", "LFO 2", "Random", "Follower", "Mod wheel", "Velocity", "LFO 3", "Weather"}; return n[std::clamp(i, 0, numModSources - 1)]; }
// each source's depth knob (Gullay's): LFO 1, 2, 3, Random, Follower, Wheel, Velocity
inline int srcDepthIndex(int s) { static const int m[numModSources] = {-1, 0, 1, 3, 4, 5, 6, 2, -1}; return m[std::clamp(s, 0, numModSources - 1)]; }
enum ModTarget { TgtNone = 0, TgtMix, TgtFeedback, TgtLowCut, TgtHighCut, TgtTranspose, TgtDepth, TgtSpread, TgtFreeLength, TgtMorph,
                 TgtTapeDrive, TgtMemRate, TgtSway, TgtOutput, TgtTapLevel, TgtPan, TgtCutoff, TgtReso, TgtFMorph, TgtDrive, TgtBits,
                 TgtGritRate, TgtGritMix, TgtOrbit, TgtSpaceMix, TgtFine, TgtResMix, TgtResDecay, TgtResBright, TgtSpecShift, TgtSpecHarm, TgtSpecSmear, TgtSpecFreeze, TgtHeight, TgtWeather, TgtDuck, numModTargets };
inline const char *modTargetName(int i)
{
    static const char *n[] = {"None", "Mix", "Feedback", "Low Cut", "High Cut", "Transpose", "Pitch Depth", "Spread", "Free Length", "Morph",
                              "Tape Drive", "Memory Rate", "Droplet", "Output", "Tap Levels", "Pan", "Filter Cutoff", "Filter Reso", "Filter Morph",
                              "Drive", "Bits", "Grit Rate", "Grit Mix", "Orbit", "Space Mix", "Fine Tune", "Resonator Mix", "Resonator Decay", "Resonator Bright",
                              "Spectral Shift", "Harmonize", "Smear", "Freeze", "Height", "Weather", "Duck Amount"};
    return n[std::clamp(i, 0, numModTargets - 1)];
}
static constexpr int numSpeeds = 5;
static constexpr double speedFactor[numSpeeds] = {0.25, 0.5, 1, 2, 4}; // the pattern plays at x of the tempo
inline const char *speedName(int i) { static const char *n[] = {"1/4x", "1/2x", "1x", "2x", "4x"}; return n[std::clamp(i, 0, numSpeeds - 1)]; }

struct Params
{
    float mix{0.35f}, outDb{0}, feedback{0.3f};
    bool climb{false};
    float lowCut{80}, highCut{12000};
    float transpose{0}, depth{1};
    int scale{0};
    float spread{1};
    bool sync{true};
    float freeMs{2000};
    int speed{2};
    int slot{0};
    float morphMs{250};
    bool tape{false};
    float tapeDrive{0.4f}, tapeSat{0.5f}, tapeBias{0.5f};
    float memRate{48000}; // Hz; 44.1 kHz and up: off
    // Sway: a raindrop on a window per tap
    float sway{0}, swayRate{0.4f}, swayHold{0.5f}, swayWander{0.4f};
    float swayTime{0.6f}, swayPitch{0.3f}, swayPan{0.3f}, swayLevel{0.2f}, swayTone{0.2f};
    // pan and Space
    float pan{0};          // -1 .. 1: every tap moved left or right
    bool spaceOn{false};
    float spaceMix{1}, spaceSize{1}, orbit{0}; // orbit -1..1: turns every tap around you (either way)
    // the filter (Gullay's): model, shape, place (0 Out, per tap; 1 In; 2 Loop), cutoff in semitones re 440 Hz
    int fModel{0}, fShape{0}, fPlace{0};
    float fCutoff{24}, fReso{0.2f}, fMorph{0}, fSend{1}, fMix{1};
    // character: drive (per tap), grit (Gullay's crusher), 16-bit memory
    int driveType{0};
    float driveAmt{0};
    float bits{16}, gritRate{48000}, gritMix{0}, gritTilt{0}, gritNoise{0};
    bool gritSmooth{false}, gritFollow{false}, mem16{false};
    int gritPlace{1}; // 0 Loop, 1 Out (per tap), 2 In, 3 Both (In and Out)
    // pitch, finer: Fine (cents, every tap), Detune (cents, taps pulled apart), Glide (ms), Grain (Crisp's seams, ms),
    // Formant (Smooth keeps a voice's formants)
    float fine{0}, detune{0}, glideMs{0}, grainMs{12};
    bool formant{false};
    int root{60}; // MIDI note: the sound's own key (0 semitones)
    // the Resonator: 0 String, 1 Modal, 2 Comb; on the taps (place 0) or in the repeats (1)
    bool resOn{false}, resFollow{true};
    int resModel{0}, resPlace{0};
    float resTune{0}, resDecay{1.2f}, resBright{0.55f}, resSpread{0.2f}, resDrive{0.1f}, resMix{0.3f};
    // Space, finer
    float heightOff{0}, headSize{1}, shadow{1}, room{0}, air{1};
    bool orbitSync{false};
    float orbitBars{4};
    // Droplet, finer
    float gravity{0.5f};
    bool dropPerTap{true}, dropSync{false};
    // velocity of the notes played in: how far it reaches (0 none)
    float velLevel{0}, velCutoff{0}, velDrive{0}, velDist{0}, velFb{0};
    int velCurve{1};
    // Spectral
    SpecSettings spec{};
    float specWidth{0};
    float lfoRate[numLfos]{1.f, 0.2f, 0.5f};
    int lfoShape[numLfos]{1, 2, 1};
    bool lfoSync[numLfos]{false, false, false};
    int lfoDiv[numLfos]{4, 6, 4};
    float lfoPhase[numLfos]{}, lfoSmooth[numLfos]{}, lfoDrop[numLfos]{}, lfoAmt[numLfos]{};
    bool lfoUni[numLfos]{};
    int lfoTgt[numLfos]{};
    float srcDepth[7]{1, 1, 1, 1, 1, 1, 1};
    int modSwing[numModSlots]{}; // 0 as the source moves, 1 both ways (around the knob), 2 one way (up from it)
    // Droplet (v0.4.1, as Gullay's Sway): per tap, seven slow movements, each to a destination
    int dropSyncIdx{4}, dropDest[numDrops]{}, dropDir[numDrops]{}; // dropDir: 0 both ways, 1 only up, 2 only down
    bool dropStepped{false};
    float dropFollow{0}, dropDepth{1}, dropAmt[numDrops]{};
    // Weather (v0.4.1: here so it can be modulated)
    float weather{0};
    int weatherCurve{1};
    float wDepth[9]{};
    int wDir[9]{}; // v0.4.3: 0 the usual way (more storm, more of it), 1 the other way, 2 both ways (it swings)
    // v0.4.2: the LFOs' Steps shape (Hydrasynth-style; 24 semitones per 1.0 when quantized)
    float lfoStep[numLfos][16]{};
    int lfoSteps[numLfos]{8, 8, 8}, lfoQuant[numLfos]{};
    float lfoGlide[numLfos]{};
    // v0.4.2: Space's room and listener
    int distLaw{1};
    bool doppler{false};
    float frontBack{1}, roomSize{1}, roomDamp{0.5f};
    bool metro{false};
    float randRate{2.f};
    int modSrc[numModSlots]{}, modTgt[numModSlots]{};
    float modAmt[numModSlots]{};
    float modWheel{0}, velocity{0};
    float noteVel{1}; // the last note's velocity for the Velocity section (1 until a note is played)
    // v0.4
    int tapFilt{1}; // v0.4.6: the taps' own filters: 0 as made, 1 follow the Filter's cutoff, 2 off
    bool pitchOff{false}; // v0.4.3: Pitch off: every tap plays at its own pitch (no shifting anywhere), its notes kept
    int memBits{0};     // Clarity: 0 Clean, 1 16-bit, 2 12-bit
    float headroom16{0}, roll12{12000}, grain12{0.25f}; // v0.4.3: 16-bit Headroom (dB), 12-bit Roll-off (Hz) and Grain
    DriveX dx;          // v0.4.3: the drive type's own setting
    float driveTone{0}; // v0.4.3: after the drive, -1 darker .. +1 brighter
    int oversample{1};  // 1, 2 or 4 (Drive per tap and Tape)
    float wChance{0};   // Weather: each tap's chance pulled down by up to this, by a different amount per tap
    bool ratchetLive{false};
    float ratchetAmt{0.4f};
    int ratchetMax{4};
    bool freeze{false}, freezeMute{false}, freezeRand{false};
    int freezeLen{0}, freezeHold{0}, freezeLens{5}; // freezeLen 0 the cycle, 1 one bar, 2 one beat, 3 an eighth; freezeLens a mask of them
    float freezeChance{0.25f};
    int folSrc{0}, folChan{0}, folMode{0}; // 0 Input, 1 Sidechain, 2 Both; 0 L+R, 1 L, 2 R, 3 Side; 0 Smooth, 1 Gate, 2 Peak hold
    bool folInv{false};
    float folLo{20}, folHi{20000}, folAtt{5}, folRel{150}, folGain{0}, folThr{-48};
    bool duckOn{false};
    float duckAmt{0.45f};
    int duckRel{1}; // Fast, Medium, Slow, Very slow
};

struct HostTime
{
    bool playing{false}, beatsValid{false};
    double bpm{120}, beats{0};
};

// ----- reading the buffer
// windowed sinc, 24 points, 256 phases (linear between them); one table per cutoff. Going up by r the cutoff
// is 0.47/r of the sample rate (no aliasing); table 0 (r <= 1) is 0.47.
struct SincBank
{
    static constexpr int H = 12, W = 2 * H, P = 256, numTables = 19; // tables every 2 semitones up to +36
    std::vector<float> c, dc; // [table][phase][W]
    void build()
    {
        c.assign((size_t)numTables * (P + 1) * W, 0.f), dc.assign(c.size(), 0.f);
        for (int t = 0; t < numTables; ++t)
        {
            const double r = std::exp2(2.0 * t / 12.0), fc = 0.47 / std::max(1.0, r);
            for (int p = 0; p <= P; ++p)
            {
                const double fr = (double)p / P;
                double row[W], sum = 0;
                for (int k = 0; k < W; ++k)
                {
                    const double x = (double)(k - H + 1) - fr; // taps at i0-11 .. i0+12
                    const double u = (x + H) / (2.0 * H);
                    double w = 0;
                    if (u > 0 && u < 1)
                        w = 0.35875 - 0.48829 * std::cos(2 * kPi * u) + 0.14128 * std::cos(4 * kPi * u) - 0.01168 * std::cos(6 * kPi * u);
                    const double s = std::fabs(x) < 1e-9 ? 2 * fc : std::sin(2 * kPi * fc * x) / (kPi * x);
                    row[k] = s * w, sum += row[k];
                }
                for (int k = 0; k < W; ++k)
                    c[((size_t)t * (P + 1) + (size_t)p) * W + (size_t)k] = (float)(row[k] / sum);
            }
            for (int p = 0; p < P; ++p)
                for (int k = 0; k < W; ++k)
                {
                    const size_t a = ((size_t)t * (P + 1) + (size_t)p) * W + (size_t)k;
                    dc[a] = c[a + W] - c[a];
                }
        }
    }
    static int tableFor(double ratio)
    {
        if (ratio <= 1.0001)
            return 0;
        const double st = 12.0 * std::log2(ratio);
        return std::clamp((int)std::ceil(st / 2.0 - 1e-6), 0, numTables - 1);
    }
};

class Engine
{
  public:
    // ----- not real time
    void prepare(double sr, int /*maxBlock*/)
    {
        sampleRate = sr;
        // the buffer holds the longest delay (delays are kept under 20 s)
        size_t n = 1;
        while ((double)n < 20.5 * sr)
            n <<= 1;
        buf.assign(n, 0.f), mask = (int64_t)n - 1;
        for (auto &l : lanes)
        {
            l.buf.assign(n, 0.f);
            l.st = std::make_unique<signalsmith::stretch::SignalsmithStretch<float>>();
            // v0.4.9: split computation spreads each 30 ms interval's spectral work across the interval (Glass Choir at 64-sample
            // blocks: worst block 151 % -> 19 %); it adds one interval (30 ms) of latency, taken off each Smooth tap's delay as
            // before, so a Smooth tap needs 150 ms (was 120 ms). The output is otherwise the same.
            l.st->presetDefault(1, (float)sr, true);
            l.latency = l.st->inputLatency() + l.st->outputLatency();
            l.in.assign(kCtl, 0.f), l.out.assign(kCtl, 0.f);
        }
        for (auto &sl : spec)
            sl.prepare(sr, n);
        if (SpecLane::snapToScaleFn != snapToScale) // v0.4.9: written once, by the first prepare, before any lane runs
            SpecLane::snapToScaleFn = snapToScale;
        driveToneA = 1.f - std::exp(-2.f * 3.14159265f * 1200.f / (float)sampleRate);
        driveDcA = 1.f - std::exp(-2.f * 3.14159265f * 5.f / (float)sampleRate);
        (void)shapeTables(), (void)HalfBand::even(); // v0.4.9: the shared tables are built here, not on the audio thread
        {
            int rn = 1;
            while (rn < (int)(sr / 25.0) + 8)
                rn <<= 1;
            resMem.assign((size_t)rn * (2 * kTaps + 1), 0.f);
            for (int b = 0; b < 2; ++b)
                for (int i = 0; i < kTaps; ++i)
                    bank[b][i].res.attach(&resMem[(size_t)(b * kTaps + i) * (size_t)rn], rn);
            loopRes.attach(&resMem[(size_t)(2 * kTaps) * (size_t)rn], rn);
        }
        room.prepare(sr);
        rN = (int)std::ceil(0.375 * sr) + 8; // ratchets reach back at most 375 ms (a step longer than that is squeezed)
        ratchetMem.assign((size_t)rN * 2 * kTaps, 0.f);
        for (int b = 0; b < 2; ++b)
            for (int i = 0; i < kTaps; ++i)
                bank[b][i].rb = &ratchetMem[(size_t)(b * kTaps + i) * (size_t)rN], bank[b][i].rpos = 0, bank[b][i].rn = rN;
        if (sinc.c.empty())
            sinc.build();
        (void)filterCatalogue();
        combMem.assign(combN * (2 * (kTaps / 4) * 4 + 4), 0.f);
        maxCutoff = std::min(70.f, (float)(12.0 * std::log2(sr * 0.45 / 440.0)));
        fModelCur = fShapeCur = fPlaceCur = -1;
        for (int b = 0; b < 2; ++b)
            for (int i = 0; i < kTaps; ++i)
                bank[b][i].drop.init((uint32_t)(i * 7 + 3)); // each tap's drop starts somewhere else on the pane
        tape.prepare(sr);
        fadeSeam = std::max(64, (int)std::lround(0.012 * sr));
        fadeAttack = std::max(16, (int)std::lround(0.001 * sr));
        fadeOutOnAttack = std::max(32, (int)std::lround(0.004 * sr));
        slide = (int)std::lround(0.015 * sr);
        reset();
    }
    // the whole state, buffers zeroed (prepare, on the main thread)
    void reset()
    {
        std::fill(buf.begin(), buf.end(), 0.f);
        for (auto &l : lanes)
            std::fill(l.buf.begin(), l.buf.end(), 0.f), l.st->reset();
        for (auto &sl : spec)
            sl.resetAll();
        std::fill(ratchetMem.begin(), ratchetMem.end(), 0.f), std::fill(resMem.begin(), resMem.end(), 0.f);
        now = 1 << 16; // start well past 0, so reads behind the head never wrap below zero
        clearState(0);
    }
    // v0.4.9: Clear and the host's reset, on the audio thread. The buffers are not zeroed (at 192 kHz that was ~150 MB in
    // one block, a 20 ms stall); everything written before now reads as silence instead (bufFrom, the lanes' validFrom,
    // the ratchet rings' and resonators' counts of what was written since), which sounds exactly as zeroed buffers.
    void clearAudio() { clearState(now); }
    void clearState(int64_t from)
    {
        bufFrom = from;
        for (auto &l : lanes) // a lane resets its stretcher when it is next given a key (below, in block), so not here
            l.active = false, l.key = 1e9f, l.semi = 0, l.validFrom = from;
        for (auto &sl : spec)
            sl.clearFrom(from);
        for (auto &b : bank)
            for (auto &v : b)
                v.resetAudio();
        loopRes.reset(), room.reset();
        for (auto &w : waveShown)
            w.store(0.f, std::memory_order_relaxed);
        waveBin = -1, waveMax = 0;
        onsetCount = 0, fast = slow = 0, lastOnset = -1000000;
        fbHp = fbLp = 0, fbPrev = 0, memHold = 0, memPhase = 0, memLp1 = memLp2 = 0;
        climbPrev = 0;
        folHp = folLp = folEnv = duckEnv = 0, folHold = 0, bitLp1 = bitLp2 = 0, fzA = 0, fzBar = -1, fzRandLeft = 0;
        std::fill(std::begin(duckG), std::end(duckG), 1.f);
        tape.reset();
        gritIn.reset(), gritLoop.reset(), monoZ.reset();
        for (auto &bk : outF)
            for (auto &f : bk)
                f.reset();
        monoF.reset();
        follower = 0;
        needInit = true;
    }
    // the window / state (main thread): a pattern slot's data; the audio thread takes it at its next block
    void setPattern(int slot, const PatternData &p)
    {
        if (slot < 0 || slot >= kAllSlots)
            return;
        auto &s = pub[(size_t)slot];
        s.seq.fetch_add(1, std::memory_order_acq_rel);
        s.data = p;
        s.seq.fetch_add(1, std::memory_order_acq_rel);
    }
    void setHostTime(const HostTime &h) { host = h; }
    void requestClear() { clearReq.fetch_add(1, std::memory_order_relaxed); }

    // ----- for the window (read on the main thread; approximate is fine)
    float activity(int i) const { return act[(size_t)std::clamp(i, 0, kTaps - 1)].load(std::memory_order_relaxed); }
    // the tap's raindrop for the window: y (0..1 down the pane), x (-1..1), sliding
    void drop(int i, float &y, float &x, bool &sliding) const
    {
        const float v = dropShown[(size_t)std::clamp(i, 0, kTaps - 1)].load(std::memory_order_relaxed);
        sliding = v >= 1e6f;
        const float r = sliding ? v - 1e6f : v;
        const float xi = std::floor(r / 1000.f);
        y = (r - 1000.f * xi) / 1000.f, x = xi / 499.f - 1.f;
    }
    bool tooShort(int i) const { return shortFlag[(size_t)std::clamp(i, 0, kTaps - 1)].load(std::memory_order_relaxed); }
    float cyclePos() const { return cyclePosShown.load(std::memory_order_relaxed); }
    int slotPlaying() const { return slotShown.load(std::memory_order_relaxed); }
    int smoothLatency() const { return lanes.empty() ? 0 : lanes[0].latency; }
    float modShown(int k) const { return modOut[(size_t)std::clamp(k, 0, numModSlots - 1)].load(std::memory_order_relaxed); }
    double bpmNow() const { return shownBpm.load(std::memory_order_relaxed); } // the window's copy
    // the last cycle of what was written (kWave bins, 0..1), for the window's waveform
    float wave(int i) const { return waveShown[(size_t)std::clamp(i, 0, kWave - 1)].load(std::memory_order_relaxed); }
    // the first Spectral lane's picture (64 bands, 0..1), and its latency
    float specBand(int i) const { return specShown[(size_t)std::clamp(i, 0, 63)].load(std::memory_order_relaxed); }
    int specLatency() const { return spec[0].latency(); }
    double songBeatsNow() const { return songBeatsShown.load(std::memory_order_relaxed); } // the song's position (or a free count), quarter notes

    // ----- real time
    // scL / scR: the sidechain input (null when the host gives none)
    void process(const float *inL, const float *inR, float *outL, float *outR, int n, const Params &P, const float *scL = nullptr, const float *scR = nullptr)
    {
        int done = 0;
        while (done < n)
        {
            const int m = std::min(kCtl, n - done);
            scInL = scL ? scL + done : nullptr, scInR = scR ? scR + done : nullptr;
            block(inL + done, inR + done, outL + done, outR + done, m, P);
            done += m;
        }
        // v0.4.7: what the window reads, published once a block (it read the audio thread's own values)
        shownBpm.store(bpm, std::memory_order_relaxed), shownFol.store(folEnv, std::memory_order_relaxed), shownFolIn.store(folIn, std::memory_order_relaxed);
        shownSc.store(scSeen ? scPeak : -1.f, std::memory_order_relaxed);
    }
    std::atomic<double> shownBpm{120};
    std::atomic<float> shownFol{0}, shownFolIn{0}, shownSc{-1};

  private:
    // ----- a grain: one read head, with its own fades
    struct Grain
    {
        bool on{false}, follow{false}; // follow: reads at (now - delay), gliding with it; else from + ratio * age
        double from{0};
        int64_t t0{0};
        double ratio{1};
        int table{0};
        int fadeIn{1};
        int64_t outStart{std::numeric_limits<int64_t>::max()};
        int outLen{1};
    };
    struct Voice
    {
        TapData td{};
        bool live{false};       // has a tap (on) in its bank's pattern
        float tapGain{0};       // follows live / on, so taps come and go without clicks
        Grain g[3];
        int cur{-1};
        double d{0}, dLast{-1}; // delay in samples
        double wantRatio{1};
        int64_t lastTick{std::numeric_limits<int64_t>::min()}, lastSeam{-1000000}, lastAttack{-1000000};
        uint32_t onsetSeen{0};
        // gate (length, chance, condition)
        int64_t window{std::numeric_limits<int64_t>::min()};
        bool pass{true};
        float gate{0};
        uint32_t windows{0};
        // smooth
        int line{-1}, linePrev{-1}; // -1 the main buffer, else a lane
        float lineXf{1};
        // filter (TPT state variable)
        float ic1{0}, ic2{0};
        float fg{0}, fk{1}, fa1{0}, fa2{0}, fa3{0};
        // gains, per block ramps
        float gl{0}, gr{0}, gl0{0}, gr0{0};
        // sway, space, character, the filter (per tap)
        Raindrop drop;
        double dBase{0}, mPh{0};
        float spWidth{0};
        long dStep{-1};
        float dHold[numDrops]{}, dOut[numDrops]{};
        Space sp;
        Grit grit;
        ZPlane zp;
        float eff[numLocks]{};      // this block's value of each lockable setting (its lock, or the knob)
        float tone{0};              // Sway's tone offset, semitones
        bool ran{false};            // read this block
        float yb[kCtl]{};           // this block's samples
        Oversampler osd;            // Drive, 2x or 4x
        float dtLp{0};              // v0.4.3: Drive Tone's split
        float dcLp{0};              // the offset a lopsided drive leaves, followed below 5 Hz and taken out
        float *rb{nullptr};         // ratchets: this tap's recent output
        int rpos{0}, rNow{1}, rn{0};
        int rWritten{0};            // v0.4.9: samples written to the ring since a clear (older ones read as silence)
        float spaceW{0};            // how much of the 3D sound (ramps with Space Mix)
        float peak{0};
        Resonator res;              // tuned to the tap's note
        float stNow{0};             // the pitch it plays now (Glide moves it to the target)
        bool stSet{false};
        float specKey{0};           // the pitch it asks a Spectral lane for
        void resetAudio()
        {
            for (auto &x : g)
                x.on = false;
            cur = -1, dLast = -1, lastTick = std::numeric_limits<int64_t>::min(), lastSeam = lastAttack = -1000000;
            window = std::numeric_limits<int64_t>::min(), gate = 0, windows = 0, pass = true;
            line = linePrev = -1, lineXf = 1, ic1 = ic2 = 0, peak = 0, stSet = false;
            sp.reset(), grit.reset(), zp.reset(), res.reset(), osd.s1.reset(), osd.s2.reset(), rNow = 1, dtLp = 0, dcLp = 0;
            rWritten = 0; // v0.4.9: the ring is not zeroed; what it held reads as silence
        }
    };
    struct Lane
    {
        std::vector<float> buf;
        std::unique_ptr<signalsmith::stretch::SignalsmithStretch<float>> st;
        int latency{0};
        bool active{false};
        float key{1e9f}; // the taps' own pitch it serves (semitones + cents / 100), before Transpose and Depth
        float dLock{-1}, tLock{1e9f}; // the Depth and Transpose its taps lock (-1 / 1e9: they follow the knobs)
        float semi{0};   // what it is set to now
        int64_t validFrom{0}; // what is older than this in its buffer was pitched for another key: read as silence
        std::vector<float> in, out;
    };
    struct Pub
    {
        std::atomic<unsigned> seq{0};
        PatternData data{};
        unsigned taken{~0u};
    };

    // ----- buffer reads
    // v0.4.9: the main buffer reads as silence before bufFrom (what was written before a Clear)
    inline float at(const std::vector<float> &b, int64_t i) const { return (&b == &buf && i < bufFrom) ? 0.f : b[(size_t)(i & mask)]; }
    inline float hermite(const std::vector<float> &b, double pos) const
    {
        const int64_t i = (int64_t)std::floor(pos);
        const float f = (float)(pos - (double)i);
        const float xm1 = at(b, i - 1), x0 = at(b, i), x1 = at(b, i + 1), x2 = at(b, i + 2);
        return hermite4(xm1, x0, x1, x2, f);
    }
    static inline float hermite4(float xm1, float x0, float x1, float x2, float f)
    {
        const float c = 0.5f * (x1 - xm1), v = x0 - x1, w = c + v, a = w + v + 0.5f * (x2 - x0), bn = w + a;
        return (((a * f) - bn) * f + c) * f + x0;
    }
    // A plain echo in full flow: Crisp, not pitched, one grain with its fade in over, no jump, and no new window in this
    // block. The same sums as the sample loop in block(), in loops the compiler can run several samples at a time; the
    // same result to the bit (v049_same_sound). False: something changes in this block, the sample loop does it.
    bool steadyTap(Voice &v, int64_t T0, int n, double d0, double dStep, double bps, double Lc, double len, float wantGain, float bankG, float bankStep, float *y) const
    {
        if (v.cur < 0)
            return false;
        const Grain &g = v.g[v.cur];
        if (!g.on || !g.follow || g.outStart != std::numeric_limits<int64_t>::max() || T0 - g.t0 < g.fadeIn)
            return false;
        for (int k = 0; k < 3; ++k)
            if (k != v.cur && v.g[k].on)
                return false;
        double pos[kCtl], at0[kCtl], cyc[kCtl];
        for (int j = 0; j < n; ++j)
        {
            const double d = d0 + dStep * (j + 1);
            const double srcBeat = beatPos + (double)j * bps - d * bps;
            pos[j] = (double)(T0 + j) - d, at0[j] = std::floor(pos[j]);
            cyc[j] = srcBeat / Lc;
        }
        const double win = (double)v.window;
        bool same = true, inRow = true;
        for (int j = 0; j < n; ++j)
            same = same && std::floor(cyc[j]) == win, inRow = inRow && at0[j] == at0[0] + (double)j;
        if (!same)
            return false;
        float s[kCtl], gate[kCtl], gain[kCtl], bank[kCtl];
        const int64_t i0 = (int64_t)at0[0] - 1; // the first sample read; the last is i0 + n + 2
        if (inRow && i0 >= bufFrom && (i0 & mask) + n + 3 <= (int64_t)buf.size())
        {
            const float *x = &buf[(size_t)(i0 & mask)];
            for (int j = 0; j < n; ++j)
                s[j] = 0.f + hermite4(x[j], x[j + 1], x[j + 2], x[j + 3], (float)(pos[j] - at0[j]));
        }
        else
            for (int j = 0; j < n; ++j)
                s[j] = 0.f + hermite(buf, pos[j]);
        // the gate, and the tap switched on or off
        const bool whole = v.pass && len >= 0.999;
        if ((whole || !v.pass) && v.gate + ((whole ? 1.f : 0.f) - v.gate) * gateA == v.gate) // arrived: it stays
            std::fill(gate, gate + n, v.gate);
        else
            for (int j = 0; j < n; ++j)
            {
                const bool open = v.pass && (len >= 0.999 || cyc[j] - win < len);
                v.gate += ((open ? 1.f : 0.f) - v.gate) * gateA;
                gate[j] = v.gate;
            }
        if (wantGain != 0.f && v.tapGain + (wantGain - v.tapGain) * gateA == v.tapGain)
            std::fill(gain, gain + n, v.tapGain);
        else
            for (int j = 0; j < n; ++j)
            {
                v.tapGain += (wantGain - v.tapGain) * gateA;
                if (wantGain == 0.f && v.tapGain < 1e-4f)
                    v.tapGain = 0.f;
                gain[j] = v.tapGain;
            }
        for (int j = 0; j < n; ++j)
            bankG = std::clamp(bankG + bankStep, 0.f, 1.f), bank[j] = bankG;
        for (int j = 0; j < n; ++j)
            y[j] = s[j] * gain[j] * gate[j] * bank[j];
        return true;
    }
    inline float sincRead(double pos, int table) const
    {
        const int64_t i0 = (int64_t)std::floor(pos);
        const double fr = pos - (double)i0;
        const double pp = fr * SincBank::P;
        const int p = std::min(SincBank::P - 1, (int)pp);
        const float f = (float)(pp - p);
        const float *c = &sinc.c[((size_t)table * (SincBank::P + 1) + (size_t)p) * SincBank::W];
        const float *dc = &sinc.dc[((size_t)table * (SincBank::P + 1) + (size_t)p) * SincBank::W];
        const int64_t base = i0 - SincBank::H + 1;
        float acc = 0;
        if (base >= bufFrom && ((base & mask) + SincBank::W) <= (int64_t)buf.size()) // no wrap, nothing cleared, inside the window: straight loop
        {
            const float *x = &buf[(size_t)(base & mask)];
            float h[SincBank::W]; // the kernel between two table rows, several at a time; then the sum in its old order (the same bits)
            for (int k = 0; k < SincBank::W; ++k)
                h[k] = c[k] + f * dc[k];
            for (int k = 0; k < SincBank::W; ++k)
                acc += h[k] * x[k];
        }
        else
            for (int k = 0; k < SincBank::W; ++k)
                acc += (c[k] + f * dc[k]) * at(buf, base + k);
        return acc;
    }

    // ----- WSOLA: the offset (within +-slide) that lines a new grain up with the old one's continuation
    double alignSeam(double oldPos, double rOld, double newBase, double rNew, int64_t written, bool upOnly) const
    {
        int lo = -slide, hi = upOnly ? 0 : slide;
        // how much can be compared: both reads must stay in what is written (sinc looks 12 ahead)
        double room = std::min(((double)written - 14.0 - oldPos) / std::max(1e-6, rOld), ((double)written - 14.0 - (newBase + hi)) / std::max(1e-6, rNew));
        const int K = std::min(fadeSeam, (int)room);
        if (K < 48)
            return 0;
        auto lin = [&](double p) {
            const int64_t i = (int64_t)std::floor(p);
            const float f = (float)(p - (double)i), x0 = at(buf, i);
            return x0 + f * (at(buf, i + 1) - x0);
        };
        // v0.4.8: the search steps in time, not samples: at 96 or 192 kHz it looks at the same moments as at 48 kHz
        // (both the window and the grain grow with the rate, so a sample-step search cost 16x as much at 192 kHz)
        const int q = std::max(1, (int)std::lround(sampleRate / 48000.0));
        // v0.4.9: the old grain's samples are the same for every offset tried: read them once (they were read again for
        // each of up to 361 offsets; a long Grain on a pattern with many taps cost 2x a 128-sample block). Same values,
        // same order of sums: the same result. If the old grain is silent every offset scores 0 and the first one wins.
        const int s2 = 2 * q, nA = (K + s2 - 1) / s2;
        const bool cached = nA <= kSeamMax;
        if (cached)
        {
            bool any = false;
            for (int m = 0; m < nA; ++m)
                seamA[(size_t)m] = lin(oldPos + rOld * (m * s2)), any = any || seamA[(size_t)m] != 0.f;
            if (!any)
                return (double)lo;
        }
        auto score = [&](int dl, int stride) {
            double c = 0, e = 1e-9;
            const int step = stride / s2;
            for (int k = 0, m = 0; k < K; k += stride, m += step)
            {
                const float a = cached ? seamA[(size_t)m] : lin(oldPos + rOld * k), b = lin(newBase + dl + rNew * k); // between samples: the old grain sits on a fraction
                c += (double)a * b, e += (double)b * b;
            }
            return c / std::sqrt(e);
        };
        // Four offsets at once, straight from the buffer, when all the search can read is in one piece of it (nearly always).
        // Each offset's sums run in the same order as in score(): the same bits. Many taps seam on the same grid step, so
        // this search is what makes a busy pattern's worst block.
        const int64_t first = (int64_t)std::floor(newBase + lo) - 1, last = (int64_t)std::floor(newBase + hi + rNew * K) + 2;
        const bool direct = cached && first >= bufFrom && (first & mask) + (last - first) < (int64_t)buf.size();
        const float *xs = direct ? &buf[(size_t)(first & mask)] : nullptr;
        auto score4 = [&](const int *dl, int stride, double *out) {
            double c[4]{}, e[4] = {1e-9, 1e-9, 1e-9, 1e-9};
            const double from[4] = {newBase + dl[0], newBase + dl[1], newBase + dl[2], newBase + dl[3]};
            const int step = stride / s2;
            for (int k = 0, m = 0; k < K; k += stride, m += step)
            {
                const double a = (double)seamA[(size_t)m];
                float x0[4], x1[4], f[4];
                for (int w = 0; w < 4; ++w)
                {
                    const double p = from[w] + rNew * k;
                    const int64_t i = (int64_t)std::floor(p);
                    f[w] = (float)(p - (double)i), x0[w] = xs[i - first], x1[w] = xs[i - first + 1];
                }
                for (int w = 0; w < 4; ++w)
                {
                    const float b = x0[w] + f[w] * (x1[w] - x0[w]);
                    c[w] += a * b, e[w] += (double)b * b;
                }
            }
            for (int w = 0; w < 4; ++w)
                out[w] = c[w] / std::sqrt(e[w]);
        };
        int best = 0;
        double bs = -1e30;
        auto search = [&](int from, int to, int by, int stride) {
            int dl = from;
            if (direct)
                for (; dl + 3 * by <= to; dl += 4 * by)
                {
                    const int d4[4] = {dl, dl + by, dl + 2 * by, dl + 3 * by};
                    double s4[4];
                    score4(d4, stride, s4);
                    for (int w = 0; w < 4; ++w)
                        if (s4[w] > bs)
                            bs = s4[w], best = d4[w];
                }
            for (; dl <= to; dl += by)
                if (double s = score(dl, stride); s > bs)
                    bs = s, best = dl;
        };
        search(lo, hi, 4 * q, 8 * q);
        const int c0 = best;
        search(std::max(lo, c0 - 4 * q), std::min(hi, c0 + 4 * q), 1, 2 * q);
        // to a fraction of a sample: a parabola through the best and its neighbours
        if (best - 1 >= lo && best + 1 <= hi)
        {
            const double sm = score(best - 1, 2 * q), s0 = score(best, 2 * q), sp = score(best + 1, 2 * q), den = sm - 2.0 * s0 + sp;
            if (den < 0.0)
                return (double)best + std::clamp(0.5 * (sm - sp) / den, -0.5, 0.5);
        }
        return (double)best;
    }
    // a new grain; the one playing fades out
    void startGrain(Voice &v, int64_t T, double from, bool follow, double ratio, int fadeIn, int fadeOutOld)
    {
        if (v.cur >= 0 && v.g[v.cur].on && v.g[v.cur].outStart > T)
            v.g[v.cur].outStart = T, v.g[v.cur].outLen = std::max(1, fadeOutOld);
        int slot = -1;
        for (int k = 0; k < 3 && slot < 0; ++k)
            if (!v.g[k].on)
                slot = k;
        if (slot < 0) // all three sounding: the one that began fading first gives way
        {
            int64_t first = std::numeric_limits<int64_t>::max();
            for (int k = 0; k < 3; ++k)
                if (k != v.cur && v.g[k].outStart < first)
                    first = v.g[k].outStart, slot = k;
            if (slot < 0)
                slot = (v.cur + 1) % 3;
        }
        Grain &g = v.g[slot];
        g.on = true, g.follow = follow, g.from = from, g.t0 = T, g.ratio = ratio, g.table = SincBank::tableFor(ratio);
        g.fadeIn = std::max(1, fadeIn), g.outStart = std::numeric_limits<int64_t>::max(), g.outLen = 1;
        v.cur = slot;
        v.lastSeam = T;
    }
    static inline float env(const Grain &g, int64_t T)
    {
        float e = 1.f;
        const int64_t age = T - g.t0;
        if (age < g.fadeIn)
        {
            const float s = std::sin(0.5f * (float)kPi * (float)age / (float)g.fadeIn); // the same curve as the fade out: they sum to 1 exactly
            e = s * s;
        }
        if (T >= g.outStart)
        {
            const float u = (float)(T - g.outStart) / (float)g.outLen;
            if (u >= 1.f)
                return -1.f; // done
            const float c = std::cos(0.5f * (float)kPi * u);
            e *= c * c;
        }
        return e;
    }

    // ----- one control block (at most kCtl samples)
    void block(const float *inL, const float *inR, float *outL, float *outR, int n, const Params &P0)
    {
        // a clear (Kill): empty everything
        if (const unsigned c = clearReq.load(std::memory_order_relaxed); c != clearSeen)
        {
            clearSeen = c;
            clearAudio();
        }
        // patterns from the main thread
        for (int s = 0; s < kAllSlots; ++s)
        {
            auto &p = pub[(size_t)s];
            const unsigned sq = p.seq.load(std::memory_order_acquire);
            if ((sq & 1u) == 0 && sq != p.taken)
            {
                PatternData copy = p.data;
                // v0.4.9: the copy's reads must finish before the second look at seq (an acquire load does not stop
                // earlier reads moving after it: on ARM, Apple Silicon, a half-written pattern could pass the check)
                std::atomic_thread_fence(std::memory_order_acquire);
                if (p.seq.load(std::memory_order_relaxed) == sq)
                {
                    p.taken = sq;
                    pats[(size_t)s] = copy;
                    if (s == playing)
                        patternEdited = true;
                }
            }
        }
        // the modulation (sources, then targets), on a copy of the settings
        Params P = P0;
        modulate(P, n);
        // Grain: how long Crisp's seams are
        fadeSeam = std::clamp((int)std::lround(std::clamp(P.grainMs, 4.f, 80.f) * 0.001f * (float)sampleRate), 64, (int)(0.09 * sampleRate));
        // the velocity of the notes played in: soft notes quieter, darker, further, with less drive and feedback
        float velLvl = 1.f, velFar = 0.f;
        {
            const float v0 = std::clamp(P.noteVel, 0.f, 1.f);
            const float vv = P.velCurve == 0 ? std::sqrt(v0) : P.velCurve == 2 ? v0 * v0 : v0, soft = 1.f - vv;
            velLvl = 1.f - std::clamp(P.velLevel, 0.f, 1.f) * soft;
            velFar = std::clamp(P.velDist, 0.f, 1.f) * soft;
            P.fCutoff = std::clamp(P.fCutoff - 48.f * std::clamp(P.velCutoff, 0.f, 1.f) * soft, -60.f, 70.f);
            P.driveAmt = std::clamp(P.driveAmt + std::clamp(P.velDrive, 0.f, 1.f) * vv * 0.6f, 0.f, 1.f);
            P.feedback *= 1.f - std::clamp(P.velFb, 0.f, 1.f) * soft;
        }

        // ----- time: the pattern's beats, at the host's tempo (or Free: the length in ms sets the tempo)
        const PatternData *pd = &pats[(size_t)playing];
        const double speed = speedFactor[std::clamp(P.speed, 0, numSpeeds - 1)];
        double hostBpm = std::clamp(host.bpm, 20.0, 400.0);
        bpm = hostBpm;
        // (Free: the cycle lasts Free Length at 1x; Speed scales it either way)
        double effBpm = P.sync ? hostBpm * speed : speed * 60000.0 * std::max(0.25, (double)pd->lengthBeats) / std::clamp((double)P.freeMs, 50.0, 30000.0);
        effBpm = std::clamp(effBpm, 2.0, 2000.0);
        const double spb = sampleRate * 60.0 / effBpm; // samples per (pattern) beat
        if (P.sync && host.playing && host.beatsValid)
        {
            const double hb = host.beats * speed;
            if (!hostWasPlaying || std::fabs(hb - beatPos) > 0.05) // a start or a jump: follow the host
            {
                if (!hostWasPlaying)
                    restartCounts();
                beatPos = hb;
            }
        }
        if (host.playing && host.beatsValid)
            songBeat = host.beats;
        hostWasPlaying = host.playing;
        const double bps = 1.0 / spb; // beats per sample

        // ----- a new slot: morph to it (the new pattern comes in on the other bank)
        const int wantSlot = std::clamp(P.slot, 0, kAllSlots - 1);
        if (needInit)
        {
            playing = wantSlot, cur = 0, morph = 1.f, loadBank(cur, pats[(size_t)playing], true);
            needInit = false;
        }
        else if (wantSlot != playing)
        {
            playing = wantSlot;
            cur ^= 1;
            loadBank(cur, pats[(size_t)playing], true);
            morph = 0.f;
            morphStep = 1.f / std::max(1.f, P.morphMs * 0.001f * (float)sampleRate);
            restartCounts();
        }
        else if (patternEdited)
            loadBank(cur, pats[(size_t)playing], false);
        patternEdited = false;
        pd = &pats[(size_t)playing];
        slotShown.store(playing, std::memory_order_relaxed);
        const double Lb = std::max(0.25, (double)pd->lengthBeats);
        const double grid = std::clamp((double)pd->grid, 0.5, 16.0);

        // ----- the lanes: which pitches the Smooth and Spectral taps want
        assignLanes(P);
        assignSpecLanes(P);

        // ----- per tap, this block's targets
        const float spread = std::clamp(P.spread, 0.f, 1.f);
        const float levelMul = std::clamp(1.f + tapLevelMod, 0.f, 2.f);
        const float dtBlock = (float)n / (float)sampleRate;
        if (P.orbitSync) // one turn every so many bars, in Orbit's direction (the song's position)
        {
            if (std::fabs(P.orbit) > 0.001f)
            {
                const double turns = songBeat / (4.0 * std::max(0.25, (double)P.orbitBars));
                orbitPh = (P.orbit > 0 ? 1.0 : -1.0) * (turns - std::floor(turns));
                orbitPh -= std::floor(orbitPh);
            }
        }
        else
            orbitPh += (double)(P.orbit * std::fabs(P.orbit) * 1.5f) * dtBlock; // up to 1.5 turns a second, either way
        orbitPh -= std::floor(orbitPh);
        // Droplet (v0.4.1, as Gullay's Sway): per tap, seven slow movements at rates that never line up; each to its
        // own destination. Speed spread: each tap a little faster or slower. Share: 0 each tap its own, 1 all together.
        static constexpr double dRatio[4] = {1.0, 1.6180339887, 1.4142135624, 0.7853981634};
        static constexpr float swayBars[7] = {0.25f, 0.5f, 1.f, 2.f, 4.f, 8.f, 16.f};
        const double dHz = 0.02 * std::exp2(std::clamp((double)P.swayRate, 0.0, 1.0) * 7.0); // 0.02 .. 2.56 Hz
        const double dCycBeats = swayBars[std::clamp(P.dropSyncIdx, 0, 6)] * 4.0;
        const float dFollow = std::clamp(P.dropFollow, 0.f, 1.f);
        const float dScale = std::clamp(P.dropDepth, 0.f, 1.f) * ((1.f - dFollow) + dFollow * std::clamp(folEnv * 4.f, 0.f, 1.5f));
        const float dShare = std::clamp(P.gravity, 0.f, 1.f), dSpread = std::clamp(P.swayWander, 0.f, 1.f);
        auto swayVal = [&](double base, int d, double off) {
            const double pa = base * dRatio[d & 3] + off, pb = base * dRatio[(d + 1) & 3] + off * 1.7 + 0.31;
            return (float)(0.6 * std::sin(6.283185307 * (pa - std::floor(pa))) + 0.4 * std::sin(6.283185307 * (pb - std::floor(pb))));
        };
        {   // the shared movement (and what the LFOs' Droplet knob follows)
            dropBase += P.dropSync ? 0.0 : dHz * dtBlock;
            if (dropBase > 1.0e6)
                dropBase = std::fmod(dropBase, 1.0);
            const double base = P.dropSync ? songBeat / dCycBeats : dropBase;
            for (int d = 0; d < numDrops; ++d)
                dropShared[d] = swayVal(base, d, 0.13 * d);
            dropCommon = dropShared[0];
        }
        static const float detunePat[8] = {1.f, -1.f, 0.5f, -0.5f, 0.75f, -0.75f, 0.25f, -0.25f};
        const float base[numLocks] = {P.transpose, P.depth, P.driveAmt, P.bits, P.gritRate, P.gritMix, P.fCutoff, P.fReso, P.fMorph, P.fSend, P.fMix, P.sway};
        float sumLevelSq = 0;
        for (int b = 0; b < 2; ++b)
            for (int i = 0; i < kTaps; ++i)
            {
                Voice &v = bank[b][i];
                const TapData &t = v.td;
                const float want = (v.live && t.on) ? 1.f : 0.f;
                if (want == 0.f && v.tapGain <= 0.f && v.cur < 0)
                    continue;
                // its locks, or the knobs
                for (int k = 0; k < numLocks; ++k)
                    v.eff[k] = t.locked(k) ? t.lockVal[k] : base[k];
                // a cutoff lock is where that tap sits with the knob at its default (24): the knob still moves every tap
                if (t.locked(LkCutoff))
                    v.eff[LkCutoff] += base[LkCutoff] - 24.f;
                // Droplet: this tap's seven movements, each to its destination
                const float sw = std::clamp(v.eff[LkSway], 0.f, 1.f);
                float sT = 0, sPitch = 0, sPan = 0, sLvl = 0, dHeight = 0, dDist = 0;
                const float dPan = 0, dLvl = 0;
                v.tone = 0;
                if (sw > 0.f)
                {
                    const double mul = std::exp2((double)dSpread * (2.0 * tapHash(i * 3 + 1) - 1.0));
                    v.dBase += P.dropSync ? 0.0 : dHz * mul * dtBlock;
                    if (v.dBase > 1.0e6)
                        v.dBase = std::fmod(v.dBase, 1.0);
                    const double base = P.dropSync ? songBeat / dCycBeats * mul : v.dBase;
                    const long stp = (long)std::floor(base * 8.0);
                    const double cycS = P.dropSync ? dCycBeats * 60.0 / std::max(20.0, bpm) / mul : 1.0 / (dHz * mul);
                    const float slewA = (float)(1.0 - std::exp(-(double)dtBlock / std::max(0.001, std::clamp((double)P.swayHold, 0.0, 1.0) * cycS / 16.0)));
                    for (int dd = 0; dd < numDrops; ++dd)
                    {
                        float raw = swayVal(base, dd, 0.29 * dd + 0.71 * tapHash(i * 7 + dd));
                        raw += dShare * (dropShared[dd] - raw);
                        if (P.dropStepped)
                        {
                            if (stp != v.dStep)
                                v.dHold[dd] = raw;
                            v.dOut[dd] += slewA * (v.dHold[dd] - v.dOut[dd]);
                        }
                        else
                            v.dOut[dd] = raw;
                        const float dv = P.dropDir[dd] == 1 ? 0.5f * (v.dOut[dd] + 1.f) : P.dropDir[dd] == 2 ? -0.5f * (v.dOut[dd] + 1.f) : v.dOut[dd];
                        const float o = sw * dScale * std::clamp(P.dropAmt[dd], -1.f, 1.f) * dv;
                        if (b == cur)
                            dropVals[(size_t)(i * numDrops + dd)].store(v.dOut[dd], std::memory_order_relaxed);
                        switch (P.dropDest[dd])
                        {
                        case 1: sT += o; break;                                   // Time: up to 30 ms either way
                        case 2: sPitch += o; break;                               // Pitch: up to a semitone
                        case 3: sPan += 0.5f * o; break;                          // Pan
                        case 4: sLvl += 0.6f * o; break;                          // Level
                        case 5: v.tone += 24.f * o; break;                        // Tone (its own filter, brighter or darker)
                        case 6: v.eff[LkCutoff] += 36.f * o; break;               // Filter Cutoff (semitones)
                        case 7: v.eff[LkReso] += o; break;
                        case 8: v.eff[LkMorph] += o; break;
                        case 9: v.eff[LkDrive] += o; break;
                        case 10: v.eff[LkGritMix] += o; break;
                        case 11: dHeight += o; break;
                        case 12: dDist += 0.5f * o; break;
                        case 13: v.eff[LkTranspose] += 12.f * o; break;          // Transpose: up to an octave
                        default: break;
                        }
                    }
                    if (P.dropStepped && stp != v.dStep)
                        v.dStep = stp;
                    sPitch = std::round(sPitch * 20.f) / 20.f; // in 5-cent steps (Crisp re-reads only on a change)
                }
                // Space (v0.4.2): this tap's own place, and its move
                float spAz = 0, spHt = 0, spDist = 0;
                if (P.spaceOn)
                {
                    const double mhz = 0.05 * std::exp2(std::clamp((double)t.mSpeed, 0.0, 1.0) * 5.32);
                    v.mPh += mhz * dtBlock;
                    if (v.mPh > 1.0e6)
                        v.mPh = std::fmod(v.mPh, 1.0);
                    const float s1 = (float)std::sin(2.0 * kPi * v.mPh), rg = std::clamp(t.mRange, 0.f, 1.f);
                    float angDeg = t.angle, ht = t.height, ds = t.distance;
                    switch (t.move)
                    {
                    case 1: angDeg += 360.f * (float)(v.mPh - std::floor(v.mPh)); break; // Orbit
                    case 2: angDeg += 90.f * rg * s1; break;                             // Swing
                    case 3: ht += rg * s1; break;                                        // Rise
                    case 4: ds *= 1.f - rg * (0.5f + 0.5f * s1); break;                 // Approach
                    default: break;
                    }
                    spAz = std::remainder(angDeg * (float)kPi / 180.f + (float)(orbitPh * 2.0 * kPi), 2.f * (float)kPi);
                    spHt = std::clamp(ht + P.heightOff + dHeight, -1.f, 1.f);
                    spDist = std::clamp(ds + velFar + dDist, 0.f, 1.f);
                    v.spWidth = std::clamp(t.width, 0.f, 1.f);
                }
                double d = ((double)t.beats + 0.25 * std::clamp((double)t.nudge, -0.5, 0.5)) * spb + (double)sT * 0.03 * sampleRate;
                if (P.spaceOn && P.doppler) // the sound's travel time: a moving tap bends its pitch
                    d += 0.5 * std::pow(40.0, (double)(spDist * std::clamp(P.spaceSize, 0.f, 2.f))) / 343.0 * sampleRate;
                (void)dPan, (void)dLvl;
                d = std::clamp(d, 64.0, (double)buf.size() - 8192.0);
                v.d = d;
                // pitch
                float st = tapPitch(t.semi, t.cents, std::clamp(v.eff[LkDepth], 0.f, 2.f), v.eff[LkTranspose], P.scale, t.chroma);
                st += 0.01f * (P.fine + P.detune * detunePat[i & 7]);
                v.specKey = std::round(st * 20.f) / 20.f;
                st = std::clamp(st + sPitch, -36.f, 36.f);
                if (P.pitchOff)
                    st = 0.f, v.specKey = 0.f;
                if (!v.stSet || P.glideMs < 1.f)
                    v.stNow = st, v.stSet = true;
                else
                {
                    v.stNow += (st - v.stNow) * std::min(1.f, dtBlock * 3000.f / P.glideMs);
                    if (std::fabs(st - v.stNow) < 0.02f)
                        v.stNow = st;
                }
                const float stUse = v.stNow == st ? st : std::round(v.stNow * 20.f) / 20.f; // gliding: in 5-cent steps
                v.wantRatio = std::fabs(stUse) < 0.005f ? 1.0 : std::exp2((double)stUse / 12.0);
                // level and pan
                const float lvl = std::clamp(t.level * levelMul * velLvl * (1.f + sLvl + dLvl), 0.f, 2.f);
                const float g = lvl * lvl; // a tap's level as the editor shows it, squared (as loud as it looks)
                const float specW = t.mode == ModeSpectral ? 0.5f * std::clamp(P.specWidth, 0.f, 1.f) * ((i & 1) ? 1.f : -1.f) : 0.f;
                const float pan = std::clamp(0.5f + (t.pan - 0.5f) * spread + 0.5f * P.pan + sPan + dPan + specW, 0.f, 1.f);
                v.gl0 = v.gl, v.gr0 = v.gr;
                v.gl = g * std::cos(0.5f * (float)kPi * pan) * 1.41421f, v.gr = g * std::sin(0.5f * (float)kPi * pan) * 1.41421f;
                if (b == cur && want > 0)
                    sumLevelSq += g * g;
                // Space: the pan becomes a direction around your head (orbit turns them all), with the tap's height and distance
                if (P.spaceOn)
                {
                    v.sp.set(spAz, spHt, spDist * std::clamp(P.spaceSize, 0.f, 2.f), sampleRate, P.headSize, P.shadow, P.air, P.distLaw, P.frontBack);
                }
                // the tap's own filter
                if (t.filt != FiltOff && P.tapFilt != 2)
                {
                    const float follow = P.tapFilt == 1 ? std::clamp(v.eff[LkCutoff], -60.f, 70.f) - 24.f : 0.f; // Follow: the Filter's Cutoff moves it too (24 = as made)
                    const float fc = std::clamp(t.cutoff * std::exp2((v.tone + follow) / 12.f), 20.f, 0.45f * (float)sampleRate);
                    v.fg = std::tan((float)kPi * fc / (float)sampleRate);
                    v.fk = 2.f - 1.9f * std::clamp(t.reso, 0.f, 1.f);
                    v.fa1 = 1.f / (1.f + v.fg * (v.fg + v.fk)), v.fa2 = v.fg * v.fa1, v.fa3 = v.fg * v.fa2;
                }
                // grit, per tap (Out / Both): its locks, and Chip ("rate follows time": a longer delay, a lower rate)
                {
                    const float follow = P.gritFollow ? (float)std::clamp(0.25 / std::max(0.01, d / sampleRate), 0.12, 1.0) : 1.f;
                    v.grit.sr = sampleRate, v.grit.bits = v.eff[LkBits], v.grit.rateHz = std::max(200.f, v.eff[LkGritRate] * follow);
                    v.grit.mix = (P.gritPlace == 1 || P.gritPlace == 3) ? std::clamp(v.eff[LkGritMix], 0.f, 1.f) : 0.f;
                    v.grit.tilt = P.gritTilt, v.grit.noise = (P.gritPlace == 1 || P.gritPlace == 3) ? P.gritNoise : 0.f, v.grit.smooth = P.gritSmooth;
                }
                // the Resonator, tuned to the tap's note (above the Root), or to a fixed note
                if (P.resOn && P.resPlace == 0)
                {
                    const float spreadC = 0.25f * std::clamp(P.resSpread, 0.f, 1.f) * detunePat[(i * 3 + 1) & 7];
                    const float note = (float)P.root + P.resTune + spreadC + (P.resFollow ? st : 0.f);
                    v.res.set(P.resModel, 440.f * std::exp2((note - 69.f) / 12.f), P.resDecay, P.resBright, P.resDrive, sampleRate);
                }
                // spectral: the lane nearest its pitch
                if (t.mode == ModeSpectral)
                {
                    int ln = -1;
                    float bd = 1e9f;
                    for (int k = 0; k < kSpecLanes; ++k)
                        if (spec[(size_t)k].active && std::fabs(spec[(size_t)k].key - v.specKey) < bd)
                            bd = std::fabs(spec[(size_t)k].key - v.specKey), ln = 100 + k;
                    if (ln != v.line)
                        v.linePrev = v.line, v.line = ln, v.lineXf = 0.f;
                }
                // smooth: which line it reads (its lane: its own pitch, with its locked Depth and Transpose)
                if (t.mode == ModeSmooth)
                {
                    int ln = -1;
                    if (v.wantRatio != 1.0)
                    {
                        const float key = t.semi + 0.01f * t.cents;
                        const float dl = t.locked(LkDepth) ? t.lockVal[LkDepth] : -1.f, tl = t.locked(LkTranspose) ? t.lockVal[LkTranspose] : 1e9f;
                        float bd = 1e9f;
                        for (int k = 0; k < kLanes; ++k)
                        {
                            const Lane &L = lanes[(size_t)k];
                            if (!L.active || std::fabs(L.dLock - dl) > 1e-4f || std::fabs(L.tLock - tl) > 1e-3f)
                                continue;
                            if (std::fabs(L.key - key) < bd)
                                bd = std::fabs(L.key - key), ln = k;
                        }
                    }
                    if (ln != v.line)
                        v.linePrev = v.line, v.line = ln, v.lineXf = 0.f;
                }
            }
        const float climbComp = sumLevelSq > 1.f ? 1.f / std::sqrt(sumLevelSq) : 1.f;

        // ----- the input (mono), the gains
        const float mix = std::clamp(P.mix, 0.f, 1.f), outG = std::pow(10.f, std::clamp(P.outDb, -60.f, 24.f) / 20.f);
        const float fb = std::clamp(P.feedback, 0.f, 1.1f);
        // the dry sound stays whole up to 50 %, the echoes reach full level at 50 %
        const float dryG = std::min(1.f, 2.f * (1.f - mix)), wetG = std::min(1.f, 2.f * mix) * outG;
        const float hpA = 1.f - std::exp(-2.f * (float)kPi * std::clamp(P.lowCut, 10.f, 5000.f) / (float)sampleRate);
        const float lpA = 1.f - std::exp(-2.f * (float)kPi * std::clamp(P.highCut, 200.f, 0.49f * (float)sampleRate) / (float)sampleRate);
        if (P.tape)
            tape.set(P.tapeDrive, P.tapeSat, P.tapeBias), tape.setOversampling(P.oversample);
        const bool memOn = P.memRate < 44000.f;
        const float memStep = std::clamp(P.memRate, 500.f, 48000.f) / (float)sampleRate;
        const float memA = 1.f - std::exp(-2.f * (float)kPi * std::min(0.42f * P.memRate, 0.45f * (float)sampleRate) / (float)sampleRate);
        const double repeatD = std::clamp(Lb * spb, 64.0, (double)buf.size() - 8192.0);

        float wetL[kCtl]{}, wetR[kCtl]{}, climb[kCtl]{};
        const int64_t T0 = now;
        const int64_t written = T0; // buffer holds samples before T0

        // ----- 1. the taps (read only what was written before this block)
        bool anyShort[kTaps]{};
        for (int b = 0; b < 2; ++b)
        {
            const float bankFrom = b == cur ? morph : 1.f - morph;
            const float bankStep = (b == cur ? 1.f : -1.f) * (morph < 1.f ? morphStep : 0.f);
            for (int i = 0; i < kTaps; ++i)
            {
                Voice &v = bank[b][i];
                const TapData &t = v.td;
                const float wantGain = (v.live && t.on) ? 1.f : 0.f;
                if (wantGain == 0.f && v.tapGain <= 0.f)
                {
                    if (v.cur >= 0)
                        for (auto &g : v.g)
                            g.on = false;
                    v.cur = -1, v.dLast = -1;
                    continue;
                }
                if (bankFrom <= 0.f && bankStep <= 0.f)
                {
                    v.tapGain = 0;
                    continue;
                }
                const double d0 = v.dLast < 0 ? v.d : v.dLast, d1 = v.d;
                const bool bigJump = v.dLast >= 0 && std::fabs(d1 - d0) > 2.0 + 0.002 * d0; // a jump, not a glide
                const double dStep = bigJump ? 0.0 : (d1 - d0) / (double)n;
                const bool smooth = t.mode != ModeCrisp; // Smooth and Spectral read their lanes
                const double r = smooth ? 1.0 : v.wantRatio;
                const bool pitched = r != 1.0;
                const double Lc = Lb, len = std::clamp((double)t.length, 0.02, 1.0);
                float bankG = bankFrom;
                float y[kCtl];
                const bool steady = !smooth && !pitched && !bigJump && steadyTap(v, T0, n, d0, dStep, bps, Lc, len, wantGain, bankFrom, bankStep, y);
                for (int j = steady ? n : 0; j < n; ++j)
                {
                    const int64_t T = T0 + j;
                    const double d = bigJump ? d1 : d0 + dStep * (j + 1);
                    const double src = (double)T - d;
                    const double srcBeat = beatPos + (double)j * bps - d * bps;
                    // the gate: a window per pattern cycle, starting at the tap's step
                    const double cyc = srcBeat / Lc;
                    const int64_t win = (int64_t)std::floor(cyc);
                    bool fresh = false;
                    if (win != v.window)
                    {
                        const bool wasOpen = v.pass && len >= 0.999 && v.window != std::numeric_limits<int64_t>::min();
                        const float wch = P.wChance > 0.f ? t.chance * (1.f - P.wChance * (0.35f + 0.65f * tapHash(i))) : t.chance;
                        v.pass = condPasses(t, v.windows) && (wch >= 1.f || rand01() < wch);
                        v.rNow = std::clamp(t.ratchet, 1, 8);
                        if (P.ratchetLive && rand01() < P.ratchetAmt) // new ratchets every cycle
                            v.rNow = 2 + (int)(rand01() * (float)(std::clamp(P.ratchetMax, 2, 8) - 1) * 0.999f);
                        ++v.windows;
                        fresh = v.pass && !wasOpen; // the gate opens from silence: a new note, its attack whole
                        v.window = win;
                    }
                    const double frac = cyc - (double)win;
                    const bool open = v.pass && (len >= 0.999 || frac < len);
                    v.gate += ((open ? 1.f : 0.f) - v.gate) * gateA;
                    // a seam when the delay jumps (tempo, a moved tap): the old head stays where it was and fades
                    if (!smooth && j == 0 && bigJump && v.cur >= 0)
                    {
                        if (v.g[v.cur].follow) // freeze it where it is (ratio 1 from the old delay), and let it fade
                            v.g[v.cur].follow = false, v.g[v.cur].from = (double)v.g[v.cur].t0 - d0, v.g[v.cur].ratio = 1.0, v.g[v.cur].table = 0;
                        if (!pitched)
                            startGrain(v, T, 0, true, 1.0, fadeSeam, fadeSeam);
                        else
                            startGrain(v, T, src, false, r, fadeSeam, fadeSeam);
                    }
                    // ----- crisp grains
                    if (smooth)
                        ;
                    else if (!pitched)
                    {
                        if (v.cur < 0 || !v.g[v.cur].follow)
                            startGrain(v, T, 0, true, 1.0, v.cur < 0 ? fadeAttack : fadeSeam, fadeSeam);
                    }
                    else
                    {
                        Grain *cg = v.cur >= 0 ? &v.g[v.cur] : nullptr;
                        const double curPos = cg ? (cg->follow ? src : cg->from + cg->ratio * (double)(T - cg->t0)) : src;
                        bool attack = false;
                        double attackAt = src;
                        // attacks: the onsets the read head has reached
                        if (v.onsetSeen + onsetRing < onsetCount)
                            v.onsetSeen = onsetCount - onsetRing;
                        while (v.onsetSeen < onsetCount)
                        {
                            const int64_t op = onsets[v.onsetSeen % onsetRing];
                            if ((double)op > src)
                                break;
                            ++v.onsetSeen;
                            if ((double)op > src - 64.0)
                                attack = true, attackAt = (double)op;
                        }
                        if (cg == nullptr || fresh)
                        {
                            startGrain(v, T, src, false, r, fresh ? fadeAttack : fadeSeam, fadeOutOnAttack);
                            v.lastAttack = T;
                        }
                        else if (attack)
                        {
                            startGrain(v, T, attackAt, false, r, fadeAttack, fadeOutOnAttack);
                            v.lastAttack = T;
                        }
                        else
                        {
                            const int64_t tick = (int64_t)std::floor(srcBeat * grid);
                            const bool tickNew = tick != v.lastTick;
                            v.lastTick = tick;
                            const bool ratioNew = std::fabs(cg->ratio - r) > 1e-5 || cg->follow;
                            const double headroom = (double)written - 14.0 - curPos - (double)j * 0.0;
                            // v0.4.7: pitched up with a long Grain on a short tap, even a fresh grain lacks the room for a
                            // whole seam: the seam shortens to what fits (it used to start a new grain every sample: ~45x the CPU)
                            // (worked out only when it can matter: with room for the longest seam it is not too close)
                            auto seamFits = [&] { return cg->ratio > 1.0 ? std::clamp((int)(((double)written - 14.0 - src - 96.0) / (cg->ratio - 1.0)), 64, fadeSeam) : fadeSeam; };
                            bool tooClose = false;
                            if (cg->ratio > 1.0 && headroom < (cg->ratio - 1.0) * fadeSeam + 96.0)
                            {
                                const int fs = seamFits();
                                tooClose = headroom < (cg->ratio - 1.0) * fs + 96.0 && T - v.lastSeam > fs / 2;
                            }
                            const bool spaced = T - v.lastSeam > fadeSeam + 8;
                            const bool afterAttack = T - v.lastAttack > (int64_t)(0.04 * sampleRate);
                            if (tooClose || (spaced && (ratioNew || (tickNew && afterAttack))))
                            {
                                const int fs = seamFits();
                                const double dl = alignSeam(curPos, cg->ratio, src, r, written, r > 1.0);
                                startGrain(v, T, src + dl, false, r, fs, fs);
                            }
                        }
                    }
                    // ----- read
                    float s = 0;
                    if (!smooth)
                        for (auto &g : v.g)
                        {
                            if (!g.on)
                                continue;
                            const float e = env(g, T);
                            if (e < 0.f)
                            {
                                g.on = false;
                                continue;
                            }
                            double pos = g.follow ? src : g.from + g.ratio * (double)(T - g.t0);
                            if (pos > (double)written - 14.0) // never past the head (a grain cut short)
                            {
                                g.outStart = std::min(g.outStart, T), g.outLen = 32;
                                pos = (double)written - 14.0;
                            }
                            const double fpos = pos - std::floor(pos);
                            float x;
                            if (g.follow || (g.ratio == 1.0))
                                x = fpos == 0.0 ? at(buf, (int64_t)pos) : hermite(buf, pos);
                            else
                                x = sincRead(pos, g.table);
                            s += e * x;
                        }
                    else // smooth: the lane (its latency off the delay), crossfaded when the tap changes lane
                    {
                        auto readLine = [&](int ln) -> float {
                            if (ln < 0)
                                return hermite(buf, src);
                            if (ln >= 100)
                            {
                                const SpecLane &SL = spec[(size_t)(ln - 100)];
                                double dd = d - (double)SL.latency();
                                if (dd < 64.0)
                                    dd = 64.0, anyShort[i] = true;
                                const double since = (double)T - dd - (double)SL.validFrom;
                                if (since < 2.0)
                                    return 0.f;
                                const float fade = since < 960.0 ? (float)(since / 960.0) : 1.f; // a new lane fades in (no click at its first sample)
                                return fade * hermite(SL.buf, (double)T - dd);
                            }
                            const Lane &L = lanes[(size_t)ln];
                            double dd = d - (double)L.latency;
                            if (dd < 64.0)
                                dd = 64.0, anyShort[i] = true;
                            const double since = (double)T - dd - (double)L.validFrom;
                            if (since < 2.0)
                                return 0.f;
                            const float fade = since < 960.0 ? (float)(since / 960.0) : 1.f;
                            return fade * hermite(L.buf, (double)T - dd);
                        };
                        s = readLine(v.line);
                        if (v.lineXf < 1.f)
                        {
                            const float w = v.lineXf;
                            s = w * s + (1.f - w) * readLine(v.linePrev);
                            v.lineXf = std::min(1.f, v.lineXf + lineXfStep);
                        }
                    }
                    // tap gain (on/off), bank morph, gate
                    v.tapGain += (wantGain - v.tapGain) * gateA;
                    if (wantGain == 0.f && v.tapGain < 1e-4f)
                        v.tapGain = 0.f;
                    bankG = std::clamp(bankG + bankStep, 0.f, 1.f);
                    y[j] = s * v.tapGain * v.gate * bankG;
                }
                v.dLast = v.d;
                // ratchets (v0.4): the echo again, 2-8 times inside its step
                if (v.rb)
                {
                    const int R = v.rNow;
                    const double stepS = std::min(spb / grid, (double)(v.rn - 4));
                    float offs[8], gains[8];
                    for (int k = 1; k < R; ++k)
                    {
                        const double u = (double)k / (double)R;
                        const double pu = t.rShape == 1 ? std::sqrt(u) : t.rShape == 2 ? u * u : u;
                        offs[k] = (float)(pu * stepS), gains[k] = std::pow(1.f - 0.85f * std::clamp(t.rFade, 0.f, 1.f), (float)k);
                    }
                    for (int j = 0; j < n; ++j)
                    {
                        v.rb[v.rpos] = y[j];
                        if (v.rWritten < v.rn)
                            ++v.rWritten;
                        float o = y[j];
                        for (int k = 1; k < R; ++k)
                        {
                            float rp = (float)v.rpos - offs[k];
                            if (rp < 0.f)
                                rp += (float)v.rn;
                            const int i0 = (int)rp, i1 = i0 + 1 >= v.rn ? 0 : i0 + 1;
                            const float fr = rp - (float)i0;
                            // ages (0: just written); what was written before a clear is silence
                            const int a0 = v.rpos - i0 < 0 ? v.rpos - i0 + v.rn : v.rpos - i0, a1 = a0 == 0 ? v.rn - 1 : a0 - 1;
                            const float x0 = a0 < v.rWritten ? v.rb[i0] : 0.f, x1 = a1 < v.rWritten ? v.rb[i1] : 0.f;
                            o += gains[k] * (x0 + fr * (x1 - x0));
                        }
                        y[j] = o;
                        if (++v.rpos >= v.rn)
                            v.rpos = 0;
                    }
                }
                // filter
                if (t.filt != FiltOff && P.tapFilt != 2)
                    for (int j = 0; j < n; ++j)
                    {
                        const float v3 = y[j] - v.ic2, v1 = v.fa1 * v.ic1 + v.fa2 * v3, v2 = v.ic2 + v.fa2 * v.ic1 + v.fa3 * v3;
                        v.ic1 = 2.f * v1 - v.ic1, v.ic2 = 2.f * v2 - v.ic2;
                        y[j] = t.filt == FiltLow ? v2 : t.filt == FiltBand ? v1 * v.fk : y[j] - v.fk * v1 - v2;
                    }
                if (P.resOn && P.resPlace == 0)
                {
                    const float rm = std::clamp(P.resMix, 0.f, 1.f);
                    for (int j = 0; j < n; ++j)
                        y[j] += rm * (v.res.tick(y[j]) - y[j]);
                }
                std::memcpy(v.yb, y, sizeof(float) * (size_t)n);
                v.ran = true;
            }
        }
        // ----- 1b. after reading: the filter (Out: one per tap, four at a time), drive, grit, then pan or Space
        setupFilter(P);
        const bool fOut = fActive && fPlaceCur == 0;
        for (int b = 0; b < 2; ++b)
            for (int gq = 0; gq < kTaps / 4; ++gq)
            {
                Voice *vq[4] = {&bank[b][gq * 4], &bank[b][gq * 4 + 1], &bank[b][gq * 4 + 2], &bank[b][gq * 4 + 3]};
                if (!vq[0]->ran && !vq[1]->ran && !vq[2]->ran && !vq[3]->ran)
                    continue;
                for (Voice *vp : vq)
                    if (!vp->ran)
                        std::fill(vp->yb, vp->yb + n, 0.f);
                if (fOut)
                {
                    float snd[4], mx[4];
                    for (int q = 0; q < 4; ++q)
                    {
                        const Voice &v = *vq[q];
                        const float cutS = std::clamp(v.eff[LkCutoff] + v.tone, -60.f, maxCutoff), res = std::clamp(v.eff[LkReso], 0.f, 1.f), mo = std::clamp(v.eff[LkMorph], 0.f, 1.f);
                        snd[q] = std::clamp(v.eff[LkFSend], 0.f, 1.f), mx[q] = std::clamp(v.eff[LkFMix], 0.f, 1.f);
                        if (fZ)
                            vq[q]->zp.set(fShapeCur, cutS, res, mo, sampleRate);
                        else
                            outF[b][gq].makeCoefficients(q, cutS, res, fBipolar ? mo * 2.f - 1.f : mo);
                    }
                    if (!fZ)
                        outF[b][gq].prepareBlock();
                    for (int j = 0; j < n; ++j)
                    {
                        float in4[4], o4[4];
                        for (int q = 0; q < 4; ++q)
                            in4[q] = vq[q]->yb[j] * snd[q];
                        if (fZ)
                            for (int q = 0; q < 4; ++q)
                                o4[q] = vq[q]->zp.tick(in4[q]);
                        else
                        {
                            outF[b][gq].processQuadSample(in4, o4);
                            for (int q = 0; q < 4; ++q)
                                if (!std::isfinite(o4[q])) // a model that blew up: start it again rather than pass it on
                                    outF[b][gq].reset(), o4[0] = o4[1] = o4[2] = o4[3] = 0.f;
                        }
                        for (int q = 0; q < 4; ++q)
                        {
                            const float x = vq[q]->yb[j], f = std::clamp(o4[q], -8.f, 8.f) + (1.f - snd[q]) * x;
                            vq[q]->yb[j] = x + mx[q] * (f - x);
                        }
                    }
                    if (!fZ)
                        outF[b][gq].concludeBlock();
                }
                for (Voice *vp : vq)
                {
                    Voice &v = *vp;
                    if (!v.ran)
                        continue;
                    v.ran = false;
                    const float da = std::clamp(v.eff[LkDrive], 0.f, 1.f);
                    v.osd.setFactor(da > 0.0005f ? P.oversample : 1);
                    const float spaceT = P.spaceOn ? std::clamp(P.spaceMix, 0.f, 1.f) : 0.f;
                    float pk = 0;
                    const bool driven = da > 0.0005f;
                    if (!driven && v.dcLp == 0.f && v.grit.mix <= 0.f && v.grit.noise <= 0.f && spaceT == 0.f && v.spaceW == 0.f)
                    {
                        // no drive, grit or Space on this tap: only its gain and pan (the sums below, without what does nothing)
                        float pk4[4]{};
                        const float gl0 = v.gl0, gr0 = v.gr0, gl1 = v.gl, gr1 = v.gr;
                        const float *yb = v.yb;
                        for (int j = 0; j < n; ++j)
                        {
                            const float x = yb[j];
                            const float u = (float)(j + 1) / (float)n, gl = gl0 + (gl1 - gl0) * u, gr = gr0 + (gr1 - gr0) * u;
                            const float l = gl * x, r = gr * x;
                            wetL[j] += l, wetR[j] += r;
                            climb[j] += 0.5f * (gl + gr) * 0.7071f * x;
                        }
                        int j = 0;
                        for (; j + 4 <= n; j += 4)
                            for (int q = 0; q < 4; ++q)
                            {
                                const float a = std::fabs(yb[j + q]);
                                pk4[q] = pk4[q] < a ? a : pk4[q];
                            }
                        for (; j < n; ++j)
                            pk4[0] = std::max(pk4[0], std::fabs(yb[j]));
                        pk = std::max(std::max(pk4[0], pk4[1]), std::max(pk4[2], pk4[3]));
                        if (b == cur)
                            v.peak = std::max(pk * (0.5f * (v.gl + v.gr)), v.peak * 0.97f);
                        continue;
                    }
                    const DriveSet ds(P.driveType, da);
                    const bool blockDc = driven && driveMakesDc(P.driveType, P.dx);
                    if (!blockDc && std::fabs(v.dcLp) < 1e-6f)
                        v.dcLp = 0.f;
                    for (int j = 0; j < n; ++j)
                    {
                        float x = !driven ? v.yb[j] : v.osd.run(v.yb[j], [&](float u) { return ds.run(u, P.dx); });
                        // the DC blocker (5 Hz), before Tone, Space and the Climb feedback; with another drive, or none, what it
                        // holds fades away without a click, and then it is exactly out of the way
                        if (blockDc)
                            v.dcLp += driveDcA * (x - v.dcLp), x -= v.dcLp;
                        else if (v.dcLp != 0.f)
                            v.dcLp -= driveDcA * v.dcLp, x -= v.dcLp;
                        if (da > 0.0005f && std::fabs(P.driveTone) > 0.001f) // Tone: a tilt around ~1.2 kHz after the drive
                        {
                            v.dtLp += driveToneA * (x - v.dtLp);
                            const float lo = v.dtLp, hi = x - lo, t = std::clamp(P.driveTone, -1.f, 1.f) * std::min(1.f, da * 8.f);
                            x = t > 0 ? lo * (1.f - 0.4f * t) + hi * (1.f + 1.2f * t) : lo + hi * (1.f + t);
                        }
                        x = v.grit.tick(x);
                        const float u = (float)(j + 1) / (float)n, gl = v.gl0 + (v.gl - v.gl0) * u, gr = v.gr0 + (v.gr - v.gr0) * u;
                        float l = gl * x, r = gr * x;
                        v.spaceW += (spaceT - v.spaceW) * 0.002f;
                        if (v.spaceW > 1e-4f) // the 3D sound, at the tap's level
                        {
                            float sl, sr2;
                            v.sp.tick(x, sl, sr2);
                            if (v.spWidth > 0.001f) // wider: the sides pushed out
                            {
                                const float mm = 0.5f * (sl + sr2), ss = 0.5f * (sl - sr2) * (1.f + 2.f * v.spWidth);
                                sl = mm + ss, sr2 = mm - ss;
                            }
                            const float gm = 0.5f * (gl + gr) * 0.7071f;
                            l += v.spaceW * (gm * sl - l), r += v.spaceW * (gm * sr2 - r);
                        }
                        wetL[j] += l, wetR[j] += r;
                        climb[j] += 0.5f * (gl + gr) * 0.7071f * x;
                        pk = std::max(pk, std::fabs(x));
                    }
                    if (b == cur)
                        v.peak = std::max(pk * (0.5f * (v.gl + v.gr)), v.peak * 0.97f);
                }
            }
        for (int i = 0; i < kTaps; ++i)
        {
            const Raindrop &dr = bank[cur][i].drop;
            dropShown[(size_t)i].store((float)std::lround(dr.y * 1000.f) + 1000.f * (float)std::lround((dr.x + 1.f) * 499.f) + (dr.stuck ? 0.f : 1e6f), std::memory_order_relaxed);
            act[(size_t)i].store(bank[cur][i].peak, std::memory_order_relaxed);
            shortFlag[(size_t)i].store(anyShort[i], std::memory_order_relaxed);
        }
        if (morph < 1.f)
            morph = std::min(1.f, morph + morphStep * (float)n);
        // Room (Space): a few close walls around the echoes
        if (P.spaceOn && P.room > 0.001f)
        {
            const float ra = std::clamp(P.room, 0.f, 1.f) * std::clamp(P.spaceMix, 0.f, 1.f);
            for (int j = 0; j < n; ++j)
                room.tick(wetL[j], wetR[j], ra, P.roomSize, P.roomDamp);
        }
        // the Resonator in the repeats: one, on the Root (and Transpose)
        const bool resLoop = P.resOn && P.resPlace == 1;
        if (resLoop)
            loopRes.set(P.resModel, 440.f * std::exp2(((float)P.root + P.resTune + P.transpose - 69.f) / 12.f), P.resDecay, P.resBright, P.resDrive, sampleRate);
        const float resLoopMix = std::clamp(P.resMix, 0.f, 1.f);

        // ----- 2. what is written: the input and the feedback (Repeat: the pattern's length ago; Climb: the taps)
        float wr[kCtl];
        // grit In / Loop (Gullay's places): one each, on what goes into the memory
        {
            const float follow = P.gritFollow ? (float)std::clamp(0.25 / std::max(0.01, repeatD / sampleRate), 0.12, 1.0) : 1.f;
            for (Grit *gp : {&gritIn, &gritLoop})
                gp->sr = sampleRate, gp->bits = P.bits, gp->rateHz = std::max(200.f, P.gritRate * follow), gp->tilt = P.gritTilt, gp->smooth = P.gritSmooth;
            gritIn.mix = (P.gritPlace == 2 || P.gritPlace == 3) ? P.gritMix : 0.f, gritIn.noise = (P.gritPlace == 2 || P.gritPlace == 3) ? P.gritNoise : 0.f;
            gritLoop.mix = P.gritPlace == 0 ? P.gritMix : 0.f, gritLoop.noise = P.gritPlace == 0 ? P.gritNoise * 0.35f : 0.f;
        }
        const bool fIn = fActive && fPlaceCur == 1, fLoop = fActive && fPlaceCur == 2;
        if (fIn || fLoop)
        {
            const float cutS = std::clamp(P.fCutoff, -60.f, maxCutoff), res = std::clamp(P.fReso, 0.f, 1.f), mo = std::clamp(P.fMorph, 0.f, 1.f);
            if (fZ)
                monoZ.set(fShapeCur, cutS, res, mo, sampleRate);
            else
                monoF.makeCoefficients(0, cutS, res, fBipolar ? mo * 2.f - 1.f : mo), monoF.prepareBlock();
        }
        auto monoFilter = [&](float x) {
            const float sd = std::clamp(P.fSend, 0.f, 1.f), mx = std::clamp(P.fMix, 0.f, 1.f);
            float f = fZ ? monoZ.tick(x * sd) : monoF.processMonoSample(x * sd);
            if (!std::isfinite(f))
                monoF.reset(), monoZ.reset(), f = 0.f;
            f = std::clamp(f, -8.f, 8.f) + (1.f - sd) * x;
            return x + mx * (f - x);
        };
        // the Follower (v0.4): the input, the sidechain or the louder; a band of it; Smooth, Gate or Peak hold
        const float fsr = (float)sampleRate;
        clickBps = std::max(20.0, bpm) / 60.0 / sampleRate;
        const float folHpA = 1.f - std::exp(-2.f * (float)kPi * std::clamp(P.folLo, 10.f, 0.45f * fsr) / fsr);
        const float folLpA = 1.f - std::exp(-2.f * (float)kPi * std::clamp(P.folHi, 20.f, 0.45f * fsr) / fsr);
        const float folAt = 1.f - std::exp(-1.f / (std::max(0.1f, P.folAtt) * 0.001f * fsr));
        const float folRl = 1.f - std::exp(-1.f / (std::max(1.f, P.folRel) * 0.001f * fsr));
        const float folG = std::pow(10.f, std::clamp(P.folGain, -24.f, 24.f) / 20.f), folThrDb = std::clamp(P.folThr, -72.f, -1.f);
        static constexpr float duckRelMs[4] = {60.f, 200.f, 500.f, 1200.f};
        const float duckAt = 1.f - std::exp(-1.f / (0.005f * fsr)), duckRl = 1.f - std::exp(-1.f / (duckRelMs[std::clamp(P.duckRel, 0, 3)] * 0.001f * fsr));
        const float duckAmt = P.duckOn ? std::clamp(P.duckAmt, 0.f, 1.f) : 0.f;
        scSeen = scInL != nullptr || scInR != nullptr;
        // Freeze (v0.4): stop writing; what is written is the frozen loop, so every tap keeps playing it
        if (P.freezeRand && !P.freeze)
        {
            const int64_t bar = (int64_t)std::floor(beatPos / 4.0);
            if (bar != fzBar)
            {
                fzBar = bar;
                if (fzRandLeft > 0)
                    --fzRandLeft;
                else if (rand01() < std::clamp(P.freezeChance, 0.f, 1.f))
                {
                    static constexpr int holdMax[3] = {1, 2, 4};
                    fzRandLeft = 1 + (int)(rand01() * (float)holdMax[std::clamp(P.freezeHold, 0, 2)] * 0.999f);
                    int lens[4], nl = 0;
                    for (int k = 0; k < 4; ++k)
                        if ((P.freezeLens >> k) & 1)
                            lens[nl++] = k;
                    fzRandLen = nl ? lens[(int)(rand01() * (float)nl * 0.999f)] : 1;
                }
            }
        }
        else
            fzRandLeft = 0;
        const bool frozen = P.freeze || fzRandLeft > 0;
        if (frozen && fzA <= 0.f) // the loop's length is fixed when it freezes
        {
            static constexpr double lenBeats[4] = {0, 4, 1, 0.5};
            const int li = P.freeze ? std::clamp(P.freezeLen, 0, 3) : fzRandLen;
            const double beats = li == 0 ? Lb : lenBeats[li];
            fzLen = (int64_t)std::clamp(beats * spb, 64.0, (double)buf.size() - 16384.0);
        }
        const float fzStep = 1.f / (0.02f * fsr);
        frozenShown.store(frozen, std::memory_order_relaxed);
        for (int j = 0; j < n; ++j)
        {
            const float inLj = inL ? inL[j] : 0.f, inRj = inR ? inR[j] : 0.f;
            float x = 0.5f * (inLj + inRj);
            {
                auto pick = [&](float l, float r) { return P.folChan == 1 ? l : P.folChan == 2 ? r : P.folChan == 3 ? 0.5f * (l - r) : 0.5f * (l + r); };
                const float a = pick(inLj, inRj), sc = scSeen ? pick(scInL ? scInL[j] : 0.f, scInR ? scInR[j] : 0.f) : 0.f;
                scPeak = std::max(scPeak * 0.99995f, std::fabs(sc));
                float d = P.folSrc == 1 ? sc : P.folSrc == 2 ? (std::fabs(sc) > std::fabs(a) ? sc : a) : a;
                folHp += folHpA * (d - folHp), d -= folHp;
                folLp += folLpA * (d - folLp), d = folLp;
                const float lv = std::fabs(d) * folG;
                const float lvDb = 20.f * std::log10(lv + 1e-9f);
                folIn = std::max(folIn * 0.9995f, std::clamp((lvDb + 72.f) / 72.f, 0.f, 1.f));
                float target;
                if (P.folMode == 1)
                    target = lvDb > folThrDb ? 1.f : 0.f;
                else
                    target = std::clamp((lvDb - folThrDb) / -folThrDb, 0.f, 1.f);
                if (P.folMode == 2) // peak hold: up at once, held 60 ms, then the release
                {
                    if (target >= folEnv)
                        folEnv = target, folHold = (int)(0.06f * fsr);
                    else if (folHold > 0)
                        --folHold;
                    else
                        folEnv += (target - folEnv) * folRl;
                }
                else
                    folEnv += (target - folEnv) * (target > folEnv ? folAt : folRl);
                duckEnv += (folEnv - duckEnv) * (folEnv > duckEnv ? duckAt : duckRl);
                duckG[j] = 1.f - duckAmt * std::clamp(duckEnv, 0.f, 1.f);
            }
            fzA = std::clamp(fzA + (frozen ? fzStep : -fzStep), 0.f, 1.f);
            x = gritIn.tick(x);
            if (fIn)
                x = monoFilter(x);
            float f = P.climb ? climb[j] * climbComp : at(buf, T0 + j - (int64_t)repeatD);
            f *= fb;
            fbHp += hpA * (f - fbHp), f -= fbHp;      // low cut
            fbLp += lpA * (f - fbLp), f = fbLp;       // high cut
            f = gritLoop.tick(f);
            if (fLoop)
                f = monoFilter(f);
            if (resLoop)
                f += resLoopMix * (loopRes.tick(f) - f);
            f = f / (1.f + std::fabs(f) * 0.25f);     // soft ceiling: stacked repeats can't run away
            float w = x + f;
            if (P.tape)
                w = tape.tickMono(w);
            if (memOn) // memory rate: band-limited, then held (the memory runs slower)
            {
                memLp1 += memA * (w - memLp1), memLp2 += memA * (memLp1 - memLp2);
                memPhase += memStep;
                if (memPhase >= 1.f)
                    memPhase -= 1.f, memHold = memLp2;
                w = memHold;
            }
            if (P.memBits == 1) // 16-bit memory, as the Dual Looping Delay keeps it (Headroom: where it clips)
            {
                const float L = std::exp2(std::clamp(P.headroom16, -24.f, 12.f) / 6.0206f);
                w = std::round(std::clamp(w, -L, L) * 32767.f) / 32767.f;
            }
            else if (P.memBits == 2) // 12-bit: an early digital delay (a 12 kHz roll-off, then 12 bits with a little dither)
            {
                const float a12 = 1.f - std::exp(-2.f * (float)kPi * std::min(std::clamp(P.roll12, 1000.f, 20000.f), 0.45f * fsr) / fsr);
                bitLp1 += a12 * (w - bitLp1), bitLp2 += a12 * (bitLp1 - bitLp2);
                const float dith = (rand01() - rand01()) * (4.f * std::clamp(P.grain12, 0.f, 1.f) / 2048.f);
                w = std::round(std::clamp(bitLp2 + dith, -1.f, 1.f) * 2047.f) / 2047.f;
            }
            if (fzA > 0.f) // frozen: the loop (a fade in and out of it)
                w += fzA * (at(buf, T0 + j - fzLen) - w);
            w = std::clamp(w, -8.f, 8.f);
            if (!std::isfinite(w))
                w = 0.f;
            wr[j] = w;
            buf[(size_t)((T0 + j) & mask)] = w;
            {
                const double cp = (beatPos + (double)j * bps) / Lb;
                const int wb = std::clamp((int)((cp - std::floor(cp)) * kWave), 0, kWave - 1);
                if (wb != waveBin)
                {
                    if (waveBin >= 0)
                        waveShown[(size_t)waveBin].store(waveMax, std::memory_order_relaxed);
                    waveBin = wb, waveMax = 0.f;
                }
                waveMax = std::max(waveMax, std::fabs(x));
            }
            // attacks in what is written
            const float a = std::fabs(w);
            fast += fastA * (a - fast), slow += slowA * (a - slow);
            if (fast > 0.004f && fast > 2.2f * slow + 0.002f && (T0 + j) - lastOnset > (int64_t)(0.06 * sampleRate))
            {
                lastOnset = T0 + j;
                onsets[onsetCount % onsetRing] = T0 + j - (int64_t)(0.003 * sampleRate); // a little before: the whole attack
                ++onsetCount;
            }
            const float dg = dryG * (1.f - (P.freezeMute ? fzA : 0.f)), wg = wetG * duckG[j];
            outL[j] = (inL ? inL[j] : 0.f) * dg + wetL[j] * wg;
            outR[j] = (inR ? inR[j] : 0.f) * dg + wetR[j] * wg;
            // the count-in click (v0.4.2): a short tick on every beat, higher on the bar
            if (P.metro)
            {
                const double bAt = songBeat + (double)j * clickBps;
                const int64_t bi = (int64_t)std::floor(bAt + 1e-9);
                if (bi != clickLastBeat)
                    clickLastBeat = bi, clickT = 0, clickHz = (bi % 4 == 0) ? 2200.f : 1500.f;
            }
            if (clickT < 0.04f)
            {
                const float c = 0.28f * std::exp(-clickT / 0.008f) * (float)std::sin(2.0 * kPi * clickHz * clickT);
                outL[j] += c, outR[j] += c, clickT += 1.f / fsr;
            }
            // Follow (v0.4.2): listen to the input for its key (pitch-class energy) and tempo (its attacks)
            if (listening.load(std::memory_order_relaxed))
                listenTick(0.5f * (inLj + inRj), fsr);
            if (!std::isfinite(outL[j]) || !std::isfinite(outR[j]))
                outL[j] = outR[j] = 0.f, recoverCount++;
        }
        if ((fIn || fLoop) && !fZ)
            monoF.concludeBlock();
        // ----- 3. the lanes pitch what was written, into their own buffers
        for (auto &L : lanes)
        {
            if (!L.active)
                continue;
            std::memcpy(L.in.data(), wr, sizeof(float) * (size_t)n);
            float *ip[1] = {L.in.data()}, *op[1] = {L.out.data()};
            L.st->process(ip, n, op, n);
            for (int j = 0; j < n; ++j)
                L.buf[(size_t)((T0 + j) & mask)] = L.out[(size_t)j];
        }
        {
            SpecSettings ss = P.spec;
            ss.scale = P.scale, ss.root = P.root;
            const int64_t cyc = (int64_t)std::floor(beatPos / Lb);
            bool shownSet = false;
            for (auto &SL : spec)
            {
                if (!SL.active)
                    continue;
                SL.process(wr, n, T0, mask, SL.key, ss, cyc);
                if (!shownSet)
                {
                    for (int b = 0; b < 64; ++b)
                        specShown[(size_t)b].store(SL.band(b), std::memory_order_relaxed);
                    shownSet = true;
                }
            }
        }
        now += n;
        beatPos += (double)n * bps;
        songBeat += (double)n * hostBpm / 60.0 / sampleRate;
        songBeatsShown.store(songBeat, std::memory_order_relaxed);
        cyclePosShown.store((float)(beatPos / Lb - std::floor(beatPos / Lb)), std::memory_order_relaxed);
    }

    // a pattern into a bank's voices; fresh: the bank starts over (a morph), else edits in place
    void loadBank(int b, const PatternData &p, bool fresh)
    {
        for (int i = 0; i < kTaps; ++i)
        {
            Voice &v = bank[b][i];
            const bool live = i < p.n;
            if (fresh)
                v.resetAudio(), v.tapGain = live && p.tap[(size_t)i].on ? 1.f : 0.f;
            v.live = live;
            if (live)
            {
                const TapData &t = p.tap[(size_t)i];
                if (!fresh && (t.cond != v.td.cond || std::fabs(t.length - v.td.length) > 1e-6f))
                    v.window = std::numeric_limits<int64_t>::min();
                v.td = t;
                v.td.beats = std::clamp(v.td.beats, 0.01f, 64.f);
            }
        }
    }
    void restartCounts()
    {
        for (auto &b : bank)
            for (auto &v : b)
                v.windows = 0, v.window = std::numeric_limits<int64_t>::min();
    }
    bool condPasses(const TapData &t, uint32_t count) const
    {
        const auto &l = condList();
        if (t.cond <= 0 || t.cond >= (int)l.size())
            return true;
        const Cond &c = l[(size_t)t.cond];
        if (c.special == 1)
            return count == 0;
        if (c.special == 2)
            return count != 0;
        const bool on = (int)(count % (uint32_t)c.b) == c.a - 1;
        return c.neg ? !on : on;
    }
    static float tapHash(int i) { uint32_t x = (uint32_t)(i + 1) * 2654435761u; x ^= x >> 15; x *= 0x2c1b3c6du; x ^= x >> 12; return (float)(x & 0xffff) / 65535.f; }
    float rand01()
    {
        rng = rng * 1664525u + 1013904223u;
        return (float)(rng >> 8) * (1.f / 16777216.f);
    }
    // Smooth lanes: one per distinct pitch the Smooth taps use (the most used first); the rest share the nearest
    void assignLanes(const Params &P)
    {
        float keys[kTaps * 2], dLs[kTaps * 2], tLs[kTaps * 2];
        int counts[kTaps * 2], nk = 0;
        for (int b = 0; b < 2; ++b)
        {
            if (b != cur && morph >= 1.f)
                continue;
            for (int i = 0; i < kTaps; ++i)
            {
                const Voice &v = bank[b][i];
                if (!v.live || !v.td.on || v.td.mode != ModeSmooth)
                    continue;
                const float key = v.td.semi + 0.01f * v.td.cents;
                const float dl = v.td.locked(LkDepth) ? v.td.lockVal[LkDepth] : -1.f, tl = v.td.locked(LkTranspose) ? v.td.lockVal[LkTranspose] : 1e9f;
                const float eff = P.pitchOff ? 0.f : key * (dl >= 0 ? dl : P.depth) + (tl < 1e8f ? tl : P.transpose);
                if (std::fabs(eff) < 0.005f)
                    continue;
                int k = 0;
                while (k < nk && (std::fabs(keys[k] - key) > 0.005f || std::fabs(dLs[k] - dl) > 1e-4f || std::fabs(tLs[k] - tl) > 1e-3f))
                    ++k;
                if (k == nk)
                    keys[nk] = key, dLs[nk] = dl, tLs[nk] = tl, counts[nk] = 0, ++nk;
                ++counts[k];
            }
        }
        // keep lanes whose key is still wanted; give free lanes to the most used keys that have none
        bool wanted[kLanes]{};
        for (int k = 0; k < kLanes; ++k)
            for (int q = 0; q < nk; ++q)
                if (lanes[(size_t)k].active && std::fabs(lanes[(size_t)k].key - keys[q]) < 0.005f && std::fabs(lanes[(size_t)k].dLock - dLs[q]) < 1e-4f &&
                    std::fabs(lanes[(size_t)k].tLock - tLs[q]) < 1e-3f)
                    wanted[k] = true, counts[q] = -counts[q] - 1; // taken
        for (int k = 0; k < kLanes; ++k)
            if (lanes[(size_t)k].active && !wanted[k])
                lanes[(size_t)k].active = false, lanes[(size_t)k].key = 1e9f;
        for (;;)
        {
            int best = -1;
            for (int q = 0; q < nk; ++q)
                if (counts[q] >= 0 && (best < 0 || counts[q] > counts[best]))
                    best = q;
            if (best < 0)
                break;
            int free = -1;
            for (int k = 0; k < kLanes && free < 0; ++k)
                if (!lanes[(size_t)k].active)
                    free = k;
            if (free < 0)
                break;
            Lane &L = lanes[(size_t)free];
            L.active = true, L.key = keys[best], L.dLock = dLs[best], L.tLock = tLs[best];
            L.validFrom = now + L.latency; // its history starts now (older samples were another key's)
            L.st->reset();
            L.semi = 1e9f;
            counts[best] = -counts[best] - 1;
        }
        for (auto &L : lanes)
        {
            if (!L.active)
                continue;
            const float ks = std::round(L.key);
            float st = tapPitch(ks, (L.key - ks) * 100.f, L.dLock >= 0 ? L.dLock : P.depth, L.tLock < 1e8f ? L.tLock : P.transpose, P.scale);
            st = std::clamp(st, -36.f, 36.f);
            st = std::clamp(st + 0.01f * P.fine, -36.f, 36.f);
            if (P.pitchOff)
                st = 0.f;
            if (std::fabs(st - L.semi) > 0.001f)
                L.semi = st, L.st->setTransposeSemitones(st);
        }
        if (P.formant != formantNow)
        {
            formantNow = P.formant;
            for (auto &L : lanes)
                L.st->setFormantFactor(1.f, formantNow); // keep a voice's formants where they were
        }
    }
    // Spectral lanes: one per pitch the Spectral taps want (the most used first); the rest share the nearest
    void assignSpecLanes(const Params &P)
    {
        for (auto &SL : spec)
            SL.setRes(P.spec.res);
        float keys[kTaps * 2];
        int counts[kTaps * 2], nk = 0;
        static const float detunePat[8] = {1.f, -1.f, 0.5f, -0.5f, 0.75f, -0.75f, 0.25f, -0.25f};
        for (int b = 0; b < 2; ++b)
        {
            if (b != cur && morph >= 1.f)
                continue;
            for (int i = 0; i < kTaps; ++i)
            {
                const Voice &v = bank[b][i];
                if (!v.live || !v.td.on || v.td.mode != ModeSpectral)
                    continue;
                const TapData &t = v.td;
                float st = tapPitch(t.semi, t.cents, std::clamp(t.locked(LkDepth) ? t.lockVal[LkDepth] : P.depth, 0.f, 2.f),
                                    t.locked(LkTranspose) ? t.lockVal[LkTranspose] : P.transpose, P.scale, t.chroma);
                st += 0.01f * (P.fine + P.detune * detunePat[i & 7]);
                if (P.pitchOff)
                    st = 0.f;
                const float key = std::round(st * 20.f) / 20.f;
                int k = 0;
                while (k < nk && std::fabs(keys[k] - key) > 0.01f)
                    ++k;
                if (k == nk)
                    keys[nk] = key, counts[nk] = 0, ++nk;
                ++counts[k];
            }
        }
        bool wanted[kSpecLanes]{};
        for (int k = 0; k < kSpecLanes; ++k)
            for (int q = 0; q < nk; ++q)
                if (spec[(size_t)k].active && std::fabs(spec[(size_t)k].key - keys[q]) < 0.01f && counts[q] >= 0)
                    wanted[k] = true, counts[q] = -counts[q] - 1;
        for (int k = 0; k < kSpecLanes; ++k)
            if (spec[(size_t)k].active && !wanted[k])
                spec[(size_t)k].active = false, spec[(size_t)k].key = 1e9f;
        for (;;)
        {
            int best = -1;
            for (int q = 0; q < nk; ++q)
                if (counts[q] >= 0 && (best < 0 || counts[q] > counts[best]))
                    best = q;
            if (best < 0)
                break;
            int free = -1;
            for (int k = 0; k < kSpecLanes && free < 0; ++k)
                if (!spec[(size_t)k].active)
                    free = k;
            if (free < 0)
                break;
            SpecLane &SL = spec[(size_t)free];
            SL.active = true, SL.key = keys[best];
            SL.clear();
            SL.validFrom = now + SL.latency();
            counts[best] = -counts[best] - 1;
        }
    }
    // the mod matrix: sources once per block, added to the targets
    void modulate(Params &P, int n)
    {
        const double dt = (double)n / sampleRate;
        float src[numModSources]{};
        // ----- three LFOs (Gullay's): a made shape or a drawn curve; Sync or Free; Phase, Smooth, Droplet; its own target
        float lfoOff[numModTargets]{};
        for (int k = 0; k < numLfos; ++k)
        {
            double cycleSec;
            if (P.lfoSync[k])
            {
                const double cyc = lfoDivBeats[std::clamp(P.lfoDiv[k], 0, numLfoDivs - 1)];
                lfoPh[k] = songBeat / cyc, cycleSec = cyc * 60.0 / std::max(20.0, bpm);
            }
            else
            {
                const double hz = std::clamp((double)P.lfoRate[k], 0.005, 40.0);
                lfoFree[k] += hz * dt;
                if (lfoFree[k] > 1.0e6)
                    lfoFree[k] = std::fmod(lfoFree[k], 1.0);
                lfoPh[k] = lfoFree[k], cycleSec = 1.0 / hz;
            }
            double ph = lfoPh[k] + std::clamp((double)P.lfoPhase[k], 0.0, 1.0) + std::clamp((double)P.lfoDrop[k], 0.0, 1.0) * 0.25 * (double)dropCommon;
            ph -= std::floor(ph);
            lfoShownPh[k].store((float)ph, std::memory_order_relaxed);
            const int sh = std::clamp(P.lfoShape[k], 0, numLfoShapes - 1);
            float v;
            if (sh == 10) // Steps: each step a value; Glide slides into the next one; Scale snaps them to notes
            {
                const int nS = std::clamp(P.lfoSteps[k], 1, 16);
                const double pos = ph * nS;
                const int si = std::min(nS - 1, (int)pos);
                auto q = [&](float x) {
                    x = std::clamp(x, -1.f, 1.f);
                    static const int scl[5][12] = {{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}, {0, 2, 4, 5, 7, 9, 11}, {0, 2, 3, 5, 7, 8, 10}, {0, 2, 4, 7, 9}, {0}};
                    static const int cnt[5] = {12, 7, 7, 5, 1};
                    const int m = P.lfoQuant[k];
                    if (m <= 0 || m > 5)
                        return x;
                    const float st = x * 24.f;
                    float best = 0, bd = 1e9f;
                    for (int o = -3; o <= 3; ++o)
                        for (int c = 0; c < cnt[m - 1]; ++c)
                        {
                            const float cand = (float)(12 * o + scl[m - 1][c]);
                            if (std::fabs(cand - st) < bd)
                                bd = std::fabs(cand - st), best = cand;
                        }
                    return std::clamp(best / 24.f, -1.f, 1.f);
                };
                const float a = q(P.lfoStep[k][si]), bnext = q(P.lfoStep[k][(si + 1) % nS]);
                const float g = std::clamp(P.lfoGlide[k], 0.f, 1.f), fr = (float)(pos - si);
                v = g > 0.f && fr > 1.f - g ? a + (bnext - a) * ((fr - (1.f - g)) / g) : a;
            }
            else
            {
                const float *tab = sh == 0 ? customTable[k][curveActive[k].load(std::memory_order_acquire)] : shapeTables()[sh];
                const double x = ph * curveN;
                const int xi = std::min((int)x, curveN - 1);
                v = tab[xi] + (float)(x - xi) * (tab[xi + 1] - tab[xi]);
            }
            const double tau = std::max(0.0005, std::clamp((double)P.lfoSmooth[k], 0.0, 1.0) * cycleSec * 0.15);
            lfoRaw[k] += (float)(1.0 - std::exp(-dt / tau)) * (v - lfoRaw[k]);
            const float out = P.lfoUni[k] ? 0.5f * (lfoRaw[k] + 1.f) : lfoRaw[k];
            src[k == 0 ? SrcLfo1 : k == 1 ? SrcLfo2 : SrcLfo3] = out;
            lfoShown[k].store(out, std::memory_order_relaxed);
            if (P.lfoTgt[k] > 0 && P.lfoTgt[k] < numModTargets)
                lfoOff[P.lfoTgt[k]] += out * std::clamp(P.lfoAmt[k], -1.f, 1.f) * std::clamp(P.srcDepth[k], 0.f, 2.f);
        }
        randPh += std::clamp((double)P.randRate, 0.01, 40.0) * dt;
        if (randPh >= 1.0)
            randPh -= std::floor(randPh), randTarget = 2.f * rand01() - 1.f;
        randVal += (randTarget - randVal) * std::min(1.f, (float)(dt * 40.0));
        src[SrcRandom] = randVal;
        src[SrcFollower] = std::clamp(P.folInv ? 1.f - folEnv : folEnv, 0.f, 1.f);
        src[SrcModWheel] = std::clamp(P.modWheel, 0.f, 1.f);
        src[SrcVelocity] = std::clamp(P.velocity, 0.f, 1.f);
        src[SrcWeather] = std::clamp(P.weather + lfoOff[TgtWeather], 0.f, 1.f); // v0.4.3: Weather sends anywhere too
        float off[numModTargets]{};
        for (int t = 0; t < numModTargets; ++t)
            off[t] = lfoOff[t];
        auto unipolarSrc = [&](int s) { return s == SrcFollower || s == SrcWeather || s == SrcModWheel || s == SrcVelocity || ((s == SrcLfo1 || s == SrcLfo2 || s == SrcLfo3) && P.lfoUni[s == SrcLfo1 ? 0 : s == SrcLfo2 ? 1 : 2]); };
        for (int k = 0; k < numModSlots; ++k)
        {
            const int s = std::clamp(P.modSrc[k], 0, numModSources - 1), t = std::clamp(P.modTgt[k], 0, numModTargets - 1);
            const float amt = std::clamp(P.modAmt[k], -1.f, 1.f);
            float x = src[s];
            if (P.modSwing[k] == 1) // both ways, around the knob
                x = unipolarSrc(s) ? 2.f * x - 1.f : x;
            else if (P.modSwing[k] == 2) // one way, up from the knob
                x = unipolarSrc(s) ? x : 0.5f * (x + 1.f);
            const int di = srcDepthIndex(s);
            const float v = (s == SrcNone || t == TgtNone) ? 0.f : x * amt * (di >= 0 ? std::clamp(P.srcDepth[di], 0.f, 2.f) : 1.f);
            modOut[(size_t)k].store(v, std::memory_order_relaxed);
            off[t] += v;
        }
        for (int t = 0; t < numModTargets; ++t)
            modOffShown[(size_t)t].store(off[t], std::memory_order_relaxed);
        auto logMod = [](float base, float o, float lo, float hi) { return std::clamp(base * std::exp2(o * std::log2(hi / lo)), lo, hi); };
        P.mix = std::clamp(P.mix + off[TgtMix], 0.f, 1.f);
        P.feedback = std::clamp(P.feedback + 1.1f * off[TgtFeedback], 0.f, 1.1f);
        P.lowCut = logMod(P.lowCut, off[TgtLowCut], 20.f, 2000.f);
        P.highCut = logMod(P.highCut, off[TgtHighCut], 500.f, 20000.f);
        P.transpose = std::clamp(P.transpose + 24.f * off[TgtTranspose], -24.f, 24.f);
        P.depth = std::clamp(P.depth + 2.f * off[TgtDepth], 0.f, 2.f);
        P.spread = std::clamp(P.spread + off[TgtSpread], 0.f, 1.f);
        P.freeMs = logMod(P.freeMs, off[TgtFreeLength], 50.f, 10000.f);
        P.morphMs = std::clamp(P.morphMs + 4000.f * off[TgtMorph], 0.f, 4000.f);
        P.tapeDrive = std::clamp(P.tapeDrive + off[TgtTapeDrive], 0.f, 1.f);
        P.memRate = logMod(P.memRate, off[TgtMemRate], 2000.f, 48000.f);
        P.sway = std::clamp(P.sway + off[TgtSway], 0.f, 1.f);
        P.outDb = std::clamp(P.outDb + 36.f * off[TgtOutput], -60.f, 12.f);
        P.pan = std::clamp(P.pan + off[TgtPan], -1.f, 1.f);
        P.fCutoff = std::clamp(P.fCutoff + 65.f * off[TgtCutoff], -60.f, 70.f);
        P.fReso = std::clamp(P.fReso + off[TgtReso], 0.f, 1.f);
        P.fMorph = std::clamp(P.fMorph + off[TgtFMorph], 0.f, 1.f);
        P.driveAmt = std::clamp(P.driveAmt + off[TgtDrive], 0.f, 1.f);
        P.bits = std::clamp(P.bits + 14.f * off[TgtBits], 2.f, 16.f);
        P.gritRate = logMod(P.gritRate, off[TgtGritRate], 500.f, 48000.f);
        P.gritMix = std::clamp(P.gritMix + off[TgtGritMix], 0.f, 1.f);
        P.orbit = std::clamp(P.orbit + off[TgtOrbit], -1.f, 1.f);
        P.spaceMix = std::clamp(P.spaceMix + off[TgtSpaceMix], 0.f, 1.f);
        tapLevelMod = off[TgtTapLevel];
        P.fine = std::clamp(P.fine + 50.f * off[TgtFine], -100.f, 100.f);
        P.resMix = std::clamp(P.resMix + off[TgtResMix], 0.f, 1.f);
        P.resDecay = logMod(P.resDecay, off[TgtResDecay], 0.05f, 8.f);
        P.resBright = std::clamp(P.resBright + off[TgtResBright], 0.f, 1.f);
        P.spec.shift = std::clamp(P.spec.shift + 24.f * off[TgtSpecShift], -24.f, 24.f);
        P.spec.harmonize = std::clamp(P.spec.harmonize + off[TgtSpecHarm], 0.f, 1.f);
        P.spec.smear = std::clamp(P.spec.smear + off[TgtSpecSmear], 0.f, 1.f);
        P.spec.freeze = std::clamp(P.spec.freeze + off[TgtSpecFreeze], 0.f, 1.f);
        P.heightOff = std::clamp(P.heightOff + off[TgtHeight], -1.f, 1.f);
        P.duckAmt = std::clamp(P.duckAmt + off[TgtDuck], 0.f, 1.f);
        // Weather: one knob moves several settings from where they are, each by its own depth
        const float w = std::clamp(P.weather + off[TgtWeather], 0.f, 1.f);
        weatherShown.store(w, std::memory_order_relaxed);
        P.wChance = 0;
        if (w > 0.f)
        {
            const float amt = P.weatherCurve == 0 ? w * w : P.weatherCurve == 2 ? std::sqrt(w) : w;
            wSwingPh += dt * 0.37; if (wSwingPh > 1.0e5) wSwingPh = std::fmod(wSwingPh, 1.0);
            auto a = [&](int k) { const float d = amt * std::clamp(P.wDepth[k], 0.f, 1.f); return P.wDir[k] == 1 ? -d : P.wDir[k] == 2 ? d * (float)std::sin(6.283185307 * (wSwingPh * (1.0 + 0.13 * k) + 0.29 * k)) : d; };
            P.feedback = std::clamp(P.feedback + 0.5f * a(0), 0.f, 0.95f);
            P.sway = std::clamp(P.sway + a(1), 0.f, 1.f);
            P.wChance = std::max(0.f, 0.6f * a(2));
            P.spread = std::clamp(P.spread + a(3), 0.f, 1.f);
            P.gritMix = std::clamp(P.gritMix + 0.6f * a(4), 0.f, 1.f);
            P.room = std::clamp(P.room + 0.7f * a(5), 0.f, 1.f);
            P.fCutoff = std::clamp(P.fCutoff - 30.f * a(6), -60.f, 70.f);
            P.detune = std::clamp(P.detune + 20.f * a(7), 0.f, 50.f);
            P.tapeDrive = std::clamp(P.tapeDrive + 0.5f * a(8), 0.f, 1.f);
        }
    }
  public:
    // ----- drawn LFO curves (main thread): the points, rendered into the table not playing, then swapped in
    static constexpr int curveN = 512;
    struct CurvePoint { float x, y, t; };
    void setCurve(int k, const CurvePoint *p, int n)
    {
        if (k < 0 || k >= numLfos)
            return;
        const int nxt = 1 - curveActive[k].load(std::memory_order_acquire);
        renderCurve(p, n, customTable[k][nxt]);
        curveActive[k].store(nxt, std::memory_order_release);
    }
    static void renderCurve(const CurvePoint *p, int n, float *table)
    {
        if (n < 2)
        {
            for (int i = 0; i <= curveN; ++i)
                table[i] = n == 1 ? p[0].y : 0.f;
            return;
        }
        int k = 0;
        for (int i = 0; i <= curveN; ++i)
        {
            const float x = (float)i / curveN;
            while (k < n - 2 && x > p[k + 1].x)
                ++k;
            const auto &a = p[k], &b = p[k + 1];
            const float wd = b.x - a.x, u = wd > 1.0e-6f ? std::clamp((x - a.x) / wd, 0.f, 1.f) : 1.f, tt = std::clamp(b.t, 0.05f, 20.f);
            table[i] = std::clamp(a.y + (b.y - a.y) * std::pow(u, tt), -1.f, 1.f);
        }
    }
    static const float (*shapeTables())[curveN + 1]
    {
        // v0.4.9: built once, thread-safely (was a plain flag, built on the audio thread at first use); prepare() builds it
        struct Tables
        {
            float t[numLfoShapes][curveN + 1]{};
            Tables()
            {
                auto pts = [&](int s, std::initializer_list<CurvePoint> l) { renderCurve(l.begin(), (int)l.size(), t[s]); };
                pts(0, {{0, 0, 1}, {0.12f, 0.9f, 0.5f}, {0.3f, 0.2f, 2}, {0.42f, 0.6f, 1}, {0.62f, -0.8f, 0.45f}, {0.8f, -0.2f, 2.2f}, {1, 0, 1}});
                for (int i = 0; i <= curveN; ++i)
                    t[1][i] = (float)std::sin(2.0 * 3.14159265358979 * i / curveN);
                pts(2, {{0, 0, 1}, {0.25f, 1, 1}, {0.75f, -1, 1}, {1, 0, 1}});
                pts(3, {{0, -1, 1}, {1, 1, 1}});
                pts(4, {{0, 1, 1}, {0.5f, 1, 1}, {0.5f, -1, 1}, {1, -1, 1}});
                pts(5, {{0, -1, 1}, {0.85f, 1, 0.35f}, {1, 1, 1}});
                pts(6, {{0, -1, 1}, {0.9f, 1, 3}, {0.9f, -1, 1}, {1, -1, 1}});
                pts(7, {{0, 1, 1}, {0.28f, -1, 2}, {0.46f, 0.35f, 0.5f}, {0.62f, -1, 2}, {0.74f, -0.35f, 0.5f}, {0.84f, -1, 2}, {0.92f, -0.75f, 0.5f}, {1, -1, 2}});
                pts(8, {{0, -1, 1}, {0.25f, -1, 1}, {0.25f, -0.33f, 1}, {0.5f, -0.33f, 1}, {0.5f, 0.33f, 1}, {0.75f, 0.33f, 1}, {0.75f, 1, 1}, {1, 1, 1}});
                static constexpr float sh[8] = {0.42f, -0.81f, 0.13f, 0.95f, -0.37f, 0.66f, -0.58f, -0.12f};
                for (int i = 0; i <= curveN; ++i)
                    t[9][i] = sh[std::min(7, i * 8 / curveN)];
            }
        };
        static const Tables tables;
        return tables.t;
    }
    float lfoValueShown(int k) const { return lfoShown[(size_t)std::clamp(k, 0, numLfos - 1)].load(std::memory_order_relaxed); }
    float lfoPhaseShown(int k) const { return lfoShownPh[(size_t)std::clamp(k, 0, numLfos - 1)].load(std::memory_order_relaxed); }
    float modOffsetShown(int t) const { return modOffShown[(size_t)std::clamp(t, 0, numModTargets - 1)].load(std::memory_order_relaxed); }
    float weatherNowShown() const { return weatherShown.load(std::memory_order_relaxed); }
    float dropValShown(int i, int d) const { return dropVals[(size_t)(std::clamp(i, 0, kTaps - 1) * numDrops + std::clamp(d, 0, numDrops - 1))].load(std::memory_order_relaxed); }
  private:
    float customTable[numLfos][2][curveN + 1]{};
    std::atomic<int> curveActive[numLfos]{};
    double lfoFree[numLfos]{};
    float lfoRaw[numLfos]{};
    float dropCommon{0};
    std::array<std::atomic<float>, numLfos> lfoShown{}, lfoShownPh{};
    std::array<std::atomic<float>, numModTargets> modOffShown{};
    std::atomic<float> weatherShown{0};
    double wSwingPh{0};
    std::array<std::atomic<float>, kTaps * numDrops> dropVals{};

    // ----- the filter (Gullay's): Out runs one per tap (four to an instance, per bank); In and Loop one, mono
    sfpp::Filter outF[2][kTaps / 4];
    sfpp::Filter monoF;
    ZPlane monoZ;
    std::vector<float> combMem; // the comb models' delay lines, for every instance (allocated in prepare)
    static constexpr size_t combN = (size_t)sst::filters::utilities::MAX_FB_COMB + (size_t)sst::filters::utilities::SincTable::FIRipol_N;
    int fModelCur{-1}, fShapeCur{-1}, fPlaceCur{-1};
    bool fActive{false}, fZ{false}, fBipolar{false};
    float maxCutoff{70};
    Grit gritIn, gritLoop;
    double orbitPh{0};
    std::array<SpecLane, kSpecLanes> spec{};
    std::vector<float> resMem;
    std::vector<float> ratchetMem;
    int rN{0};
    Resonator loopRes;
    Room room;
    bool formantNow{false};
    // Droplet as a mod source: the drops' average (last block), and each route's reach per tap
    double dropBase{0};
    float dropShared[numDrops]{};
    std::array<std::atomic<float>, kWave> waveShown{};
    std::array<std::atomic<float>, 64> specShown{};
    int waveBin{-1};
    float waveMax{0};
    // the filter's model, shape or place changed: set the instances up again (no allocation: sst prepares in place)
    void setupFilter(const Params &P)
    {
        const auto &cat = filterCatalogue();
        const int m = std::clamp(P.fModel, 0, (int)cat.size() - 1);
        const int sh = cat[(size_t)m].configs.empty() ? 0 : std::clamp(P.fShape, 0, (int)cat[(size_t)m].configs.size() - 1);
        const int pl = std::clamp(P.fPlace, 0, 2);
        if (m == fModelCur && sh == fShapeCur && pl == fPlaceCur)
            return;
        fModelCur = m, fShapeCur = sh, fPlaceCur = pl;
        const auto &mi = cat[(size_t)m];
        fZ = mi.zplane, fActive = m > 0 && !mi.configs.empty();
        fBipolar = false;
        auto model = sfpp::FilterModel::None;
        sfpp::ModelConfig cfg{};
        if (fActive && !fZ)
        {
            model = mi.model, cfg = mi.configs[(size_t)sh];
            fBipolar = sfpp::Filter::coefficientsExtraIsBipolar(model, cfg, 0);
        }
        size_t c = 0;
        auto setup = [&](sfpp::Filter &f, bool quad) {
            f.setFilterModel(fZ ? sfpp::FilterModel::None : model);
            f.setModelConfiguration(fZ ? sfpp::ModelConfig{} : cfg);
            if (quad)
                f.setQuad();
            else
                f.setMono();
            f.setSampleRateAndBlockSize(sampleRate, kCtl);
            for (int v = 0; v < 4; ++v)
                f.provideDelayLine(v, &combMem[(c++ % (combMem.size() / combN)) * combN]);
            (void)f.prepareInstance();
            f.reset();
        };
        for (auto &bk : outF)
            for (auto &f : bk)
                setup(f, true);
        setup(monoF, false);
        for (auto &bk : bank)
            for (auto &v : bk)
                v.zp.reset(), v.zp.lastD = -1;
        monoZ.reset(), monoZ.lastD = -1;
    }

    // ----- state
    double sampleRate{48000};
    std::vector<float> buf;
    int64_t mask{0}, now{0};
    std::array<Lane, kLanes> lanes{};
    SincBank sinc;
    ::GyTape tape;
    Voice bank[2][kTaps]{};
    int cur{0}, playing{0};
    float morph{1}, morphStep{0};
    bool needInit{true}, patternEdited{false};
    int64_t bufFrom{0}; // v0.4.9: the main buffer reads as silence before this (a Clear)
    static constexpr int kSeamMax = 4096;
    mutable std::array<float, kSeamMax> seamA{}; // v0.4.9: alignSeam's reading of the old grain
    std::array<Pub, kAllSlots> pub{};
    std::array<PatternData, kAllSlots> pats{};
    HostTime host{};
    bool hostWasPlaying{false};
    double beatPos{0}, bpm{120}, songBeat{0};
    std::atomic<double> songBeatsShown{0};
    int fadeSeam{576}, fadeAttack{48}, fadeOutOnAttack{192}, slide{720};
    const float gateA = 0.01f, lineXfStep = 1.f / 960.f;
    float driveDcA{0};   // the drives' DC blocker, 5 Hz (set in prepare)
    float driveToneA{0}; // Drive Tone's split, ~1.2 kHz (set in prepare)
    // attacks
    static constexpr uint32_t onsetRing = 512;
    int64_t onsets[onsetRing]{};
    uint32_t onsetCount{0};
    float fast{0}, slow{0};
    const float fastA = 0.0104f, slowA = 0.000347f; // ~2 ms and ~60 ms at 48 kHz
    int64_t lastOnset{-1000000};
    // feedback path
    float fbHp{0}, fbLp{0}, fbPrev{0}, climbPrev{0};
    float memHold{0}, memPhase{0}, memLp1{0}, memLp2{0};
    float follower{0};
    // v0.4.2: the click, and Follow's ears
    double clickBps{0};
    int64_t clickLastBeat{-1};
    float clickT{1}, clickHz{1500};
    float dec{0};
    int decN{0}, gzN{0};
    float gzS1[48]{}, gzS2[48]{}, gzC[48]{};
    float onFast{0}, onSlow{0};
    int onHold{0};
    int64_t listenSamples{0};
    void listenTick(float x, float fsr)
    {
        ++listenSamples;
        const float ax = std::fabs(x); // attacks: a fast envelope well over a slow one, at most every 100 ms
        onFast += (ax - onFast) * (1.f - std::exp(-1.f / (0.004f * fsr)));
        onSlow += (ax - onSlow) * (1.f - std::exp(-1.f / (0.15f * fsr)));
        if (onHold > 0)
            --onHold;
        else if (onFast > 1.8f * onSlow + 0.01f)
        {
            const int k = fOnsetCount.load(std::memory_order_relaxed);
            fOnsetAt[(size_t)(k & 63)].store(listenSamples, std::memory_order_relaxed);
            fOnsetCount.store(k + 1, std::memory_order_release);
            onHold = (int)(0.1f * fsr);
        }
        dec += x; // pitch: a quarter of the rate, Goertzel on C3..B6 over 4096 samples
        if (++decN < 4)
            return;
        const float xd = dec * 0.25f;
        dec = 0, decN = 0;
        if (gzC[0] == 0.f)
            for (int b = 0; b < 48; ++b)
                gzC[b] = 2.f * (float)std::cos(2.0 * kPi * 130.8128 * std::pow(2.0, b / 12.0) / (fsr * 0.25));
        for (int b = 0; b < 48; ++b)
        {
            const float s0 = xd + gzC[b] * gzS1[b] - gzS2[b];
            gzS2[b] = gzS1[b], gzS1[b] = s0;
        }
        if (++gzN < 4096)
            return;
        gzN = 0;
        for (int b = 0; b < 48; ++b)
        {
            const float pw = gzS1[b] * gzS1[b] + gzS2[b] * gzS2[b] - gzC[b] * gzS1[b] * gzS2[b];
            const int pc = b % 12;
            chroma[(size_t)pc].store(chroma[(size_t)pc].load(std::memory_order_relaxed) + std::sqrt(std::max(0.f, pw)) / 4096.f, std::memory_order_relaxed);
            gzS1[b] = gzS2[b] = 0.f;
        }
        chromaFrames.fetch_add(1, std::memory_order_relaxed);
    }
  public:
    std::atomic<bool> listening{false};
    std::array<std::atomic<float>, 12> chroma{}; // C = 0
    std::atomic<int> chromaFrames{0}, fOnsetCount{0};
    std::array<std::atomic<int64_t>, 64> fOnsetAt{};
    void listen(bool on) // main thread: start afresh, or stop
    {
        if (on)
        {
            for (auto &c : chroma)
                c.store(0.f);
            chromaFrames.store(0), fOnsetCount.store(0);
        }
        listening.store(on);
    }
    double sampleRateNow() const { return sampleRate; }
  private:
    // v0.4
    const float *scInL{nullptr}, *scInR{nullptr};
    bool scSeen{false};
    float scPeak{0};
    float folHp{0}, folLp{0}, folEnv{0}, duckEnv{0}, folIn{0};
    int folHold{0};
    float duckG[kCtl]{};
    float bitLp1{0}, bitLp2{0};
    float fzA{0};
    int64_t fzLen{48000}, fzBar{-1};
    int fzRandLeft{0}, fzRandLen{1};
  public:
    std::atomic<bool> frozenShown{false};
    float followerShown() const { return shownFol.load(std::memory_order_relaxed); }
    float followerInShown() const { return shownFolIn.load(std::memory_order_relaxed); }
    bool sidechainShown() const { return scSeen; }
    float sidechainLevel() const { return shownSc.load(std::memory_order_relaxed); }
  private:
    // modulation
    double lfoPh[3]{0, 0.25, 0.5}, randPh{0};
    float randVal{0}, randTarget{0}, tapLevelMod{0};
    uint32_t rng{0x9e3779b9u};
    std::atomic<unsigned> clearReq{0};
    unsigned clearSeen{0};
    std::array<std::atomic<float>, kTaps> act{};
    std::array<std::atomic<float>, kTaps> dropShown{};
    std::array<std::atomic<bool>, kTaps> shortFlag{};
    std::array<std::atomic<float>, numModSlots> modOut{};
    std::atomic<float> cyclePosShown{0};
    std::atomic<int> slotShown{0};

  public:
    long recoverCount{0};
};

// ----- the factory patterns: the Tapographic Delay's 18, Gullay's row D (6), and Patter's own melodies (8)
struct FactoryPattern
{
    std::string name;
    PatternData data;
};
inline PatternData tapoPattern(int k) // Tapographic preset k (0..17), as Juba plays them
{
    PatternData p;
    const int n = std::clamp(tapo::presetSizes[k], 0, kTaps);
    float last = 0;
    for (int t = 0; t < n; ++t)
    {
        const int i = k * tapo::maxTaps + t;
        TapData d;
        d.beats = tapo::presetTimes[i] / 24000.f; // samples at 48 kHz at 120 bpm -> quarter notes
        const float v = tapo::presetVelos[i];
        const int ty = tapo::presetTypes[i];
        d.pan = tapo::presetPans[i];
        if (ty == 1) // low-pass taps: velocity opens the filter
            d.level = 0.9f, d.filt = FiltLow, d.cutoff = 150.f * std::exp2(v * 7.f);
        else if (ty == 2) // band-pass: velocity picks the band
            d.level = 1.f, d.filt = FiltBand, d.cutoff = 440.f * std::exp2((30.f + v * 92.27f - 69.f) / 12.f), d.reso = 0.55f;
        else
            d.level = std::cbrt(std::max(0.f, v * v * v)) * 0.95f + 0.05f;
        p.tap[(size_t)t] = d;
        last = std::max(last, d.beats);
    }
    p.n = n;
    p.grid = 4;
    p.lengthBeats = std::max(0.25f, last);
    return p;
}
// v0.4.8: patterns written with pan (and Behind) get their Space direction from them, as older states do on load.
// Space places a tap by its angle; the factory patterns only set pan, so with Space on they all sat straight ahead.
inline void placeFromPan(PatternData &p)
{
    for (auto &t : p.tap)
        if (t.angle == 0.f && t.move == 0 && (std::fabs(t.pan - 0.5f) > 1e-4f || t.rear))
        {
            t.angle = (t.pan - 0.5f) * 180.f;
            if (t.rear)
                t.angle = (t.angle >= 0.f ? 180.f : -180.f) - t.angle;
        }
}
inline PatternData melodic(float lengthBeats, int grid, std::initializer_list<std::array<float, 5>> taps, int mode = ModeCrisp) // {beats, semi, level, pan, length}
{
    PatternData p;
    p.lengthBeats = lengthBeats, p.grid = grid;
    for (auto &a : taps)
    {
        if (p.n >= kTaps)
            break;
        TapData d;
        d.beats = a[0], d.semi = a[1], d.level = a[2], d.pan = a[3], d.length = a[4], d.mode = mode;
        p.tap[(size_t)p.n++] = d;
    }
    return p;
}
inline const std::vector<FactoryPattern> &factoryPatterns()
{
    static const std::vector<FactoryPattern> f = [] {
        std::vector<FactoryPattern> v;
        // Patter's own: melodies first (the default slots load these)
        v.push_back({"Minor cascade", melodic(4, 4, {{0.5f, 0, .85f, .35f, 1}, {1, 3, .8f, .65f, 1}, {1.5f, 7, .75f, .3f, 1}, {2, 12, .7f, .7f, 1}, {2.5f, 10, .65f, .4f, 1}, {3, 7, .6f, .6f, 1}, {3.5f, 5, .55f, .35f, 1}, {4, -5, .6f, .65f, 1}})});
        v.push_back({"Drizzle", melodic(4, 4, {{0.75f, 7, .7f, .25f, 1}, {1.5f, 12, .55f, .75f, 1}, {2.25f, 7, .5f, .4f, 1}, {3.5f, 19, .45f, .6f, 1}})});
        v.push_back({"Pentatonic shower", melodic(2, 4, {{0.25f, 2, .7f, .2f, 1}, {0.5f, 4, .65f, .8f, 1}, {0.75f, 7, .65f, .3f, 1}, {1, 9, .6f, .7f, 1}, {1.25f, 12, .55f, .25f, 1}, {1.5f, 14, .5f, .75f, 1}, {1.75f, 16, .45f, .35f, 1}, {2, 19, .4f, .65f, 1}})});
        v.push_back({"Octave drops", melodic(4, 4, {{0.5f, 12, .8f, .3f, 1}, {1, -12, .8f, .7f, 1}, {2, 24, .55f, .4f, 1}, {3, -24, .7f, .6f, 1}})});
        v.push_back({"Thunder roll", melodic(2, 8, {{0.125f, -12, .8f, .4f, 1}, {0.25f, -12, .6f, .6f, 1}, {0.375f, -24, .7f, .45f, 1}, {0.5f, -12, .55f, .55f, 1}, {1, -5, .7f, .3f, 1}, {1.5f, -7, .6f, .7f, 1}, {2, -12, .75f, .5f, 1}})});
        v.push_back({"Petrichor (Smooth)", melodic(8, 2, {{1, 7, .7f, .3f, 1}, {2, 12, .6f, .7f, 1}, {3, 19, .5f, .35f, 1}, {4, 24, .4f, .65f, 1}, {6, 12, .45f, .5f, 1}}, ModeSmooth)});
        v.push_back({"Gutter stutter", melodic(2, 4, {{0.25f, 0, .8f, .5f, .12f}, {0.5f, 5, .7f, .3f, .12f}, {0.75f, 7, .7f, .7f, .12f}, {1.25f, 12, .6f, .4f, .12f}, {1.5f, 10, .6f, .6f, .12f}})});
        v.push_back({"Window pane", melodic(3, 3, {{1.f / 3, 3, .7f, .3f, 1}, {2.f / 3, 7, .65f, .7f, 1}, {1, 12, .6f, .4f, 1}, {5.f / 3, 15, .5f, .6f, 1}, {7.f / 3, 10, .5f, .35f, 1}, {3, 7, .45f, .65f, 1}})});
        // the Tapographic Delay's factory patterns (no pitch)
        const char *rows = "ABC";
        for (int k = 0; k < 18; ++k)
        {
            char nm[24];
            std::snprintf(nm, sizeof nm, "Tapo %c%d", rows[k / 6], k % 6 + 1);
            v.push_back({std::string(nm), tapoPattern(k)});
        }
        // Gullay's row D, written for Juba
        {
            PatternData p;
            auto add = [&](double t, double vel, int type, double pan) {
                if (p.n >= kTaps)
                    return;
                TapData d;
                d.beats = (float)(t / 24000.0), d.level = (float)std::clamp(vel, 0.05, 1.0), d.pan = (float)std::clamp(pan, 0.0, 1.0);
                if (type == 1)
                    d.filt = FiltLow, d.cutoff = 150.f * std::exp2((float)vel * 7.f), d.level = 0.9f;
                if (type == 2)
                    d.filt = FiltBand, d.cutoff = 1400.f, d.reso = 0.55f;
                p.tap[(size_t)p.n++] = d;
            };
            const double L = 240000.0;
            const char *names[6] = {"Juba bouncing ball", "Juba dotted swing", "Juba clave", "Juba three on four", "Juba Fibonacci", "Juba swell"};
            for (int dd = 0; dd < 6; ++dd)
            {
                p = PatternData{};
                switch (dd)
                {
                case 0: { double gap = L * 0.22, t = 0; for (int i = 0; i < 16; ++i) t += gap, add(t, 1.0 - i * 0.055, 1, (i & 1) ? 0.75 : 0.25), gap *= 0.8; break; }
                case 1: for (int i = 0, k = 0; i < 16; ++i) k += (i & 1) ? 1 : 3, add(L * k / 32.0, (i & 1) ? 0.45 : 0.95, 0, (i & 1) ? 0.7 : 0.3); break;
                case 2: { const int hits[5] = {0, 3, 6, 10, 12}; for (int r = 0; r < 2; ++r) for (int h : hits) add(L * (r * 16 + h + 1) / 32.0, h == 0 ? 1.0 : 0.75, 2, h < 8 ? 0.35 : 0.65); break; }
                case 3: for (int i = 1; i <= 12; ++i) { const bool a = i % 4 == 0, b = i % 3 == 0; if (a || b) add(L * i / 12.0, a && b ? 1.0 : 0.6, a && b ? 1 : 0, a && b ? 0.5 : (a ? 0.15 : 0.85)); } break;
                case 4: { double a = 1, b = 1, t = 0, unit = L / 54.0; for (int i = 0; i < 8; ++i) t += a * unit, add(t, 1.0 / (1.0 + i * 0.35), 1, i & 1 ? 0.8 : 0.2), std::swap(a, b), b += a; break; }
                default: for (int i = 0; i < 16; ++i) add(L * (i + 1) / 16.0, 0.15 + 0.85 * std::sin(kPi * (i + 0.5) / 16.0), 1, i / 15.0); break;
                }
                float last = 0;
                for (int t = 0; t < p.n; ++t)
                    last = std::max(last, p.tap[(size_t)t].beats);
                if (last > 10.f) // never past 10 beats
                    for (int t = 0; t < p.n; ++t)
                        p.tap[(size_t)t].beats *= 10.f / last;
                p.lengthBeats = std::max(0.25f, std::min(last, 10.f)), p.grid = 4;
                v.push_back({names[dd], p});
            }
        }
        for (auto &fp : v)
            placeFromPan(fp.data);
        return v;
    }();
    return f;
}
} // namespace patter
