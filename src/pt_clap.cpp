/*
 * Patter - the CLAP plugin (the part a host such as Bitwig Studio talks to). Built in Gullay's shell:
 * the same parameter, state, window and MIDI Learn plumbing, around Patter's own engine (pt_engine.h).
 * clap-wrapper builds the VST3 and AU from this.
 * Copyright 2026 Otis Kanno. GPL v3, see LICENSE.
 */
#include "pt_engine.h"
#include "pt_midi.h"

#include <atomic>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

#include <clap/clap.h>
#include <chrono>

#include "pt_gui.h"
#include "pt_gui_html.h"

#if defined(__aarch64__) || defined(__arm64__)
#elif defined(__SSE2__)
#include <xmmintrin.h>
#endif

using namespace patter;

namespace
{
inline const char *pluginVersion() { return "0.5.0"; }
static constexpr int stateVersion = 10; // "PATTER 3"; every later version migrates the ones before it (see migrateState)

struct ScopedNoDenormals // very small numbers slow processors down badly; treat them as zero while processing
{
#if defined(__aarch64__) || defined(__arm64__)
    uint64_t old;
    ScopedNoDenormals()
    {
        __asm__ __volatile__("mrs %0, fpcr" : "=r"(old));
        uint64_t v = old | (1ull << 24);
        __asm__ __volatile__("msr fpcr, %0" : : "r"(v));
    }
    ~ScopedNoDenormals() { __asm__ __volatile__("msr fpcr, %0" : : "r"(old)); }
#elif defined(__SSE2__)
    unsigned old;
    ScopedNoDenormals() { old = _mm_getcsr(), _mm_setcsr(old | 0x8040); }
    ~ScopedNoDenormals() { _mm_setcsr(old); }
#endif
};

// ----- where this computer keeps Patter's own files (presets, the default MIDI mappings)
inline std::string settingsDir()
{
#if defined(_WIN32)
    const char *base = std::getenv("APPDATA");
    return base ? std::string(base) + "\\Patter" : std::string();
#elif defined(__APPLE__)
    const char *home = std::getenv("HOME");
    return home ? std::string(home) + "/Library/Application Support/Patter" : std::string();
#else
    const char *home = std::getenv("HOME");
    return home ? std::string(home) + "/.config/patter" : std::string();
#endif
}

// ---------------------------------------------------------------------------
// Parameters. Ids never change once a version is out; new ones get new ids.
// ---------------------------------------------------------------------------
enum Kind { kPercent, kDb, kHz, kMs, kSemis, kToggle, kInt, kEnum, kBipolar, kRate, kNote, kPlain, kCutoff, kBits };
enum ParamId : clap_id
{
    idMix = 1, idOutput, idFeedback, idClimb, idLowCut, idHighCut,
    idTranspose = 10, idDepth, idScale, idSpread, idPan,
    idSync = 20, idFreeLen, idSpeed, idPattern, idMorph,
    idTape = 30, idTapeDrive, idTapeSat, idTapeBias, idMemRate,
    idSway = 40, idSwayRate, idSwayHold, idSwayWander, idSwayTime, idSwayPitch, idSwayPan, idSwayLevel, idSwayTone,
    idMidiTranspose = 50, idMidiRoot, idMidiRec, idTapCount, idRecQuant,
    idClear = 60,
    idSpaceOn = 70, idSpaceMix, idSpaceSize, idOrbit,
    idFModel = 80, idFShape, idFPlace, idFCutoff, idFReso, idFMorph, idFSend, idFMix,
    idDriveType = 140, idDriveAmt, idBits, idGritRate, idGritMix, idGritTilt, idGritNoise, idGritSmooth, idGritChip, idGritPlace, idMem16,
    idLfoRate0 = 100, idLfoShape0, idLfoSync0, idLfoDiv0, // LFO 2: +10
    idRandRate = 120,
    idModSlot0 = 200, // slot k: 200 + 10 k + {0 source, 1 target, 2 amount}
    idSnapOn = 300, idSnapRate, idSnapLen, idSnapOrder, idSnapGlide, idSnapBlank, idSnapVar, // the Snapshot sequencer (from Gullay)
    idSnapStep0 = 310, idSnapChance0 = 330, // 16 each
    // v0.3
    idFine = 400, idDetune, idGlide, idGrain, idFormant,
    idResOn = 410, idResModel, idResFollow, idResTune, idResDecay, idResBright, idResSpread, idResDrive, idResMix, idResPlace,
    idSpaceHeight = 420, idHeadSize, idShadow, idRoom, idAir, idOrbitSync, idOrbitBars,
    idDropGravity = 430, idDropPerTap, idDropSync,
    idVelLevel = 440, idVelCutoff, idVelDrive, idVelDist, idVelFb, idVelCurve, idClickVel, idTapVel,
    idSpecShift = 450, idSpecHarm, idSpecSmear, idSpecFreeze, idSpecTilt, idSpecSparkle, idSpecGate, idSpecWidth, idSpecRes, idSpecFreezeMode,
    // v0.4
    idOversample = 460, idFreezeOn, idFreezeLen, idFreezeMute, idFreezeRand, idFreezeChance, idFreezeHold, idFreezeLens,
    idFolSrc = 470, idFolChan, idFolLo, idFolHi, idFolAtt, idFolRel, idFolGain, idFolThr, idFolMode, idFolInv,
    idDuckOn = 480, idDuckAmt, idDuckRel,
    idWeather = 490, idWeatherCurve, idWDepth0 = 492, idWOn0 = 501, idWDrift = 510, idWDriftRange, idWDriftRate,
    idRatchetLive = 515, idRatchetAmt, idRatchetMax,
    // v0.4.1: Droplet as Sway (Droplet 1-5 Amount are the old "Droplet to ..." ids 44-48), LFO 3, the LFOs' new
    // settings, Mod 9-16, each slot's swing (+3 on its id), the sources' depth knobs
    idDropSyncRate = 540, idDropFollow, idDropDepth, idDropTgt0 = 544, idDropAmt5 = 556,
    idLfo3Base = 700, idLfoExtra0 = 710, idModSlot8 = 600, idSrcDepth0 = 760,
    // v0.4.2: Space's room and listener; the TAP count-in; the LFOs' Steps (800 + 30 k: +0 Steps, +1 Glide, +2 Scale, +3.. the 16 steps)
    idDistLaw = 580, idDoppler, idFrontBack, idRoomSize, idRoomDamp,
    idCountIn = 590, idTapRecords, idTapSnap, idCountClick,
    idLfoSteps0 = 800,
    // v0.4.3: each droplet's and each Weather row's direction
    idDropDir0 = 900, idWDir0 = 910,
    // v0.4.3: Drive's Tone and each type's own; Clarity's own
    idDriveTone = 920, idFuzzBias, idFoldSym, idRectBlend, idCrushBits, idHeadroom16 = 926, idRoll12, idGrain12,
    idPitchOn = 930, idFcFollow, idChancePct, idTapFilt
};
inline clap_id lfoBase(int k) { return k < 2 ? (clap_id)(idLfoRate0 + 10 * k) : (clap_id)idLfo3Base; } // +0 Rate, +1 Shape, +2 Sync, +3 Division
inline clap_id lfoExtra(int k) { return (clap_id)(idLfoExtra0 + 10 * k); }                       // +0 Phase, +1 Smooth, +2 Droplet, +3 Output, +4 Target, +5 Amount
inline clap_id modBase(int k) { return k < 8 ? (clap_id)(idModSlot0 + 10 * k) : (clap_id)(idModSlot8 + 10 * (k - 8)); } // +0 source, +1 target, +2 amount, +3 swing
inline clap_id dropAmtId(int d) { return d < 5 ? (clap_id)(idSwayTime + d) : (clap_id)(idDropAmt5 + d - 5); }
static const std::vector<std::string> &dropDestNames()
{
    static const std::vector<std::string> n = {"None", "Time", "Pitch", "Pan", "Level", "Tone", "Filter Cutoff", "Filter Reso", "Filter Morph", "Drive", "Grit Mix", "Height", "Distance", "Transpose"};
    return n;
}
struct ParamDef
{
    clap_id id;
    std::string name, module;
    double min, max, def;
    Kind kind;
    std::vector<std::string> labels{};
};
static constexpr int numTapCounts = 5, numQuants = 6;
static const int tapCounts[numTapCounts] = {4, 8, 16, 32, 0}; // 0: as the pattern
static const double quantSteps[numQuants] = {0, 2, 4, 8, 3, 6}; // steps per quarter note (0: off)

const std::vector<ParamDef> &paramDefs()
{
    static const std::vector<ParamDef> &defs = *new std::vector<ParamDef>([] {
        std::vector<ParamDef> d;
        auto en = [&](clap_id id, const char *nm, const char *mod, std::vector<std::string> l, int def) {
            d.push_back({id, nm, mod, 0, (double)l.size() - 1, (double)def, kEnum, l});
        };
        d.push_back({idMix, "Mix", "Echoes", 0, 1, 0.35, kPercent});
        d.push_back({idOutput, "Output", "Echoes", -24, 12, 0, kDb});
        d.push_back({idFeedback, "Feedback", "Echoes", 0, 1.1, 0.3, kPercent});
        d.push_back({idClimb, "Climb", "Echoes", 0, 1, 0, kToggle});
        d.push_back({idLowCut, "Low Cut", "Echoes", 20, 2000, 80, kHz});
        d.push_back({idHighCut, "High Cut", "Echoes", 500, 20000, 12000, kHz});
        d.push_back({idTranspose, "Transpose", "Pitch", -24, 24, 0, kSemis});
        d.push_back({idDepth, "Pitch Depth", "Pitch", 0, 2, 1, kPercent});
        {
            std::vector<std::string> l;
            for (int i = 0; i < numScales; ++i)
                l.push_back(scaleName(i));
            en(idScale, "Scale", "Pitch", l, 0);
        }
        d.push_back({idSpread, "Spread", "Pan", 0, 1, 1, kPercent});
        d.push_back({idPan, "Pan", "Pan", -1, 1, 0, kBipolar});
        d.push_back({idSpaceOn, "Space", "Pan", 0, 1, 0, kToggle});
        d.push_back({idSpaceMix, "Space Mix", "Pan", 0, 1, 1, kPercent});
        d.push_back({idSpaceSize, "Space Size", "Pan", 0, 2, 1, kPercent});
        d.push_back({idOrbit, "Orbit", "Pan", -1, 1, 0, kBipolar});
        {
            std::vector<std::string> m;
            for (const auto &mi : filterCatalogue())
                m.push_back(mi.name);
            en(idFModel, "Filter", "Filter", m, 0);
        }
        d.push_back({idFShape, "Filter Shape", "Filter", 0, maxFilterShapes - 1, 0, kInt});
        en(idFPlace, "Filter Place", "Filter", {"Out", "In", "Loop"}, 0);
        d.push_back({idFCutoff, "Filter Cutoff", "Filter", -60, 70, 24, kCutoff});
        d.push_back({idFReso, "Filter Reso", "Filter", 0, 1, 0.2, kPercent});
        d.push_back({idFMorph, "Filter Morph", "Filter", 0, 1, 0, kPercent});
        d.push_back({idFSend, "Filter Send", "Filter", 0, 1, 1, kPercent});
        d.push_back({idFMix, "Filter Mix", "Filter", 0, 1, 1, kPercent});
        {
            std::vector<std::string> dr;
            for (int i = 0; i < numDriveTypes; ++i)
                dr.push_back(driveName(i));
            en(idDriveType, "Drive Type", "Character", dr, 0);
        }
        d.push_back({idDriveAmt, "Drive", "Character", 0, 1, 0, kPercent});
        d.push_back({idBits, "Bits", "Character", 2, 16, 16, kBits});
        d.push_back({idGritRate, "Grit Rate", "Character", 500, 48000, 48000, kHz});
        d.push_back({idGritMix, "Grit Mix", "Character", 0, 1, 0, kPercent});
        d.push_back({idGritTilt, "Grit Tilt", "Character", -1, 1, 0, kBipolar});
        d.push_back({idGritNoise, "Grit Noise", "Character", 0, 1, 0, kPercent});
        d.push_back({idGritSmooth, "Grit Smooth", "Character", 0, 1, 0, kToggle});
        d.push_back({idGritChip, "Rate Follows Time", "Character", 0, 1, 0, kToggle});
        en(idGritPlace, "Grit Place", "Character", {"Loop", "Out", "In", "Both"}, 1);
        en(idMem16, "Clarity Bits", "Character", {"Clean", "16-bit", "12-bit"}, 0); // v0.4: was "16-bit Memory" (0/1 keep their meaning)
        d.push_back({idSync, "Sync", "Time", 0, 1, 1, kToggle});
        d.push_back({idFreeLen, "Free Length", "Time", 50, 10000, 2000, kMs});
        {
            std::vector<std::string> l;
            for (int i = 0; i < numSpeeds; ++i)
                l.push_back(speedName(i));
            en(idSpeed, "Speed", "Time", l, 2);
        }
        d.push_back({idPattern, "Chance Of", "Time", 0, 4, 0, kInt}); // v0.4.5: as made, Sleet, Ice, Hail, Snow (8 slots kept inside, so older projects lose nothing)
        d.push_back({idMorph, "Switch Glide", "Time", 0, 4000, 250, kMs});
        d.push_back({idTape, "Tape", "Character", 0, 1, 0, kToggle});
        d.push_back({idTapeDrive, "Tape Drive", "Character", 0, 1, 0.4, kPercent});
        d.push_back({idTapeSat, "Tape Saturation", "Character", 0, 1, 0.5, kPercent});
        d.push_back({idTapeBias, "Tape Bias", "Character", 0, 1, 0.5, kPercent});
        d.push_back({idMemRate, "Memory Rate", "Character", 2000, 48000, 48000, kHz});
        d.push_back({idSway, "Droplet", "Droplet", 0, 1, 0, kPercent});
        d.push_back({idSwayRate, "Droplet Rate", "Droplet", 0, 1, 0.4, kPercent});
        d.push_back({idSwayHold, "Droplet Slew", "Droplet", 0, 1, 0.4, kPercent});            // v0.4.1 (was Cling)
        d.push_back({idSwayWander, "Droplet Speed Spread", "Droplet", 0, 1, 0.4, kPercent});  // v0.4.1 (was Wander)
        {
            static const double dd[5] = {0, 0, 0, 0, 0}; // v0.4.3: Init routes nothing (was 0.6, 0.3, 0.3, 0.2, 0.2)
            for (int k = 0; k < 5; ++k) // v0.4.1: were Droplet to Time, Pitch, Pan, Level, Tone (now any destination, either way)
                d.push_back({(clap_id)(idSwayTime + k), "Droplet " + std::to_string(k + 1) + " Amount", "Droplet", -1, 1, dd[k], kBipolar});
        }
        d.push_back({idMidiTranspose, "MIDI Transpose", "MIDI", 0, 1, 0, kToggle});
        d.push_back({idMidiRoot, "MIDI Root", "MIDI", 24, 96, 60, kNote});
        d.push_back({idMidiRec, "MIDI Record", "MIDI", 0, 1, 0, kToggle});
        en(idTapCount, "Tap Count", "MIDI", {"4", "8", "16", "32", "As the pattern"}, 4); // v0.4.3: as many taps as the pattern you are on (the default)
        en(idRecQuant, "Record Quantize", "MIDI", {"Off", "1/8", "1/16", "1/32", "1/8T", "1/16T"}, 0);
        d.push_back({idClear, "Clear", "Echoes", 0, 1, 0, kToggle});
        // v0.3: finer pitch
        d.push_back({idFine, "Fine Tune", "Pitch", -50, 50, 0, kPlain});
        d.push_back({idDetune, "Detune", "Pitch", 0, 50, 0, kPlain});
        d.push_back({idGlide, "Glide", "Pitch", 0, 2000, 0, kMs});
        d.push_back({idGrain, "Grain", "Pitch", 4, 80, 12, kMs});
        d.push_back({idFormant, "Keep Formants", "Pitch", 0, 1, 0, kToggle});
        // the Resonator (after Gullay's Tune)
        d.push_back({idResOn, "Resonator", "Resonator", 0, 1, 0, kToggle});
        en(idResModel, "Resonator Model", "Resonator", {"String", "Modal", "Comb"}, 0);
        en(idResFollow, "Resonator Tuning", "Resonator", {"Fixed", "Tap's note"}, 1);
        d.push_back({idResTune, "Resonator Tune", "Resonator", -24, 24, 0, kSemis});
        d.push_back({idResDecay, "Resonator Decay", "Resonator", 50, 8000, 1200, kMs});
        d.push_back({idResBright, "Resonator Bright", "Resonator", 0, 1, 0.55, kPercent});
        d.push_back({idResSpread, "Resonator Spread", "Resonator", 0, 1, 0.2, kPercent});
        d.push_back({idResDrive, "Resonator Drive", "Resonator", 0, 1, 0.1, kPercent});
        d.push_back({idResMix, "Resonator Mix", "Resonator", 0, 1, 0.3, kPercent});
        en(idResPlace, "Resonator Place", "Resonator", {"Taps", "Loop"}, 0);
        // Space, finer
        d.push_back({idSpaceHeight, "Space Height", "Pan", -1, 1, 0, kBipolar});
        d.push_back({idHeadSize, "Head Size", "Pan", 0.5, 1.5, 1, kPercent});
        d.push_back({idShadow, "Head Shadow", "Pan", 0, 1, 1, kPercent});
        d.push_back({idRoom, "Room", "Pan", 0, 1, 0, kPercent});
        d.push_back({idAir, "Air", "Pan", 0, 1, 1, kPercent});
        d.push_back({idOrbitSync, "Orbit Sync", "Pan", 0, 1, 0, kToggle});
        en(idOrbitBars, "Orbit Bars", "Pan", {"1 bar", "2 bars", "4 bars", "8 bars", "16 bars"}, 2);
        // Droplet, finer
        d.push_back({idDropGravity, "Droplet Share", "Droplet", 0, 1, 0, kPercent});             // v0.4.1 (was Gravity)
        en(idDropPerTap, "Droplet Motion", "Droplet", {"Smooth", "Stepped"}, 0);                  // v0.4.1 (was Sources)
        d.push_back({idDropSync, "Droplet Sync", "Droplet", 0, 1, 0, kToggle});
        // velocity
        d.push_back({idVelLevel, "Velocity to Level", "Velocity", 0, 1, 0, kPercent});
        d.push_back({idVelCutoff, "Velocity to Cutoff", "Velocity", 0, 1, 0, kPercent});
        d.push_back({idVelDrive, "Velocity to Drive", "Velocity", 0, 1, 0, kPercent});
        d.push_back({idVelDist, "Velocity to Distance", "Velocity", 0, 1, 0, kPercent});
        d.push_back({idVelFb, "Velocity to Feedback", "Velocity", 0, 1, 0, kPercent});
        en(idVelCurve, "Velocity Curve", "Velocity", {"Soft", "Linear", "Hard"}, 1);
        en(idClickVel, "Click Velocity", "Velocity", {"Height of the click", "Fixed"}, 0);
        en(idTapVel, "TAP Velocity", "Velocity", {"Hold length", "Fixed"}, 0);
        // Spectral
        d.push_back({idSpecShift, "Spectral Shift", "Spectral", -24, 24, 0, kSemis});
        d.push_back({idSpecHarm, "Harmonize", "Spectral", 0, 1, 0, kPercent});
        d.push_back({idSpecSmear, "Smear", "Spectral", 0, 1, 0, kPercent});
        d.push_back({idSpecFreeze, "Freeze", "Spectral", 0, 1, 0, kPercent});
        d.push_back({idSpecTilt, "Spectral Tilt", "Spectral", -6, 6, 0, kDb});
        d.push_back({idSpecSparkle, "Sparkle", "Spectral", 0, 1, 0, kPercent});
        d.push_back({idSpecGate, "Spectral Gate", "Spectral", -90, 0, -90, kDb});
        d.push_back({idSpecWidth, "Spectral Width", "Spectral", 0, 1, 0, kPercent});
        en(idSpecRes, "Spectral Resolution", "Spectral", {"Fast", "Balanced", "Lush"}, 1);
        en(idSpecFreezeMode, "Freeze Mode", "Spectral", {"Hold", "Each cycle"}, 0);
        // v0.4
        en(idOversample, "Oversampling", "Options", {"Off", "2x", "4x"}, 0);
        en(idFreezeOn, "Freeze Memory", "Freeze", {"Off", "On"}, 0);
        en(idFreezeLen, "Freeze Length", "Freeze", {"The cycle", "1 bar", "1 beat", "1/8"}, 0);
        en(idFreezeMute, "Freeze Dry", "Freeze", {"Dry passes", "Dry muted"}, 0);
        en(idFreezeRand, "Random Freeze", "Freeze", {"Off", "On"}, 0);
        d.push_back({idFreezeChance, "Random Freeze Chance", "Freeze", 0, 1, 0.25, kPercent});
        en(idFreezeHold, "Random Freeze Holds", "Freeze", {"1 bar", "1-2 bars", "1-4 bars"}, 0);
        d.push_back({idFreezeLens, "Random Freeze Lengths", "Freeze", 1, 15, 5, kInt});
        en(idFolSrc, "Follower Listens To", "Follower", {"Input", "Sidechain", "Both"}, 0);
        en(idFolChan, "Follower Channel", "Follower", {"L+R", "Left", "Right", "Side"}, 0);
        d.push_back({idFolLo, "Follower Low Cut", "Follower", 20, 20000, 20, kHz});
        d.push_back({idFolHi, "Follower High Cut", "Follower", 20, 20000, 20000, kHz});
        d.push_back({idFolAtt, "Follower Attack", "Follower", 0.1, 200, 5, kMs});
        d.push_back({idFolRel, "Follower Release", "Follower", 5, 2000, 150, kMs});
        d.push_back({idFolGain, "Follower Gain", "Follower", -24, 24, 0, kDb});
        d.push_back({idFolThr, "Follower Threshold", "Follower", -72, -1, -48, kDb});
        en(idFolMode, "Follower Mode", "Follower", {"Smooth", "Gate", "Peak hold"}, 0);
        en(idFolInv, "Follower Output", "Follower", {"Rises when loud", "Falls when loud"}, 0);
        en(idDuckOn, "Duck", "Follower", {"Off", "On"}, 0);
        d.push_back({idDuckAmt, "Duck Amount", "Follower", 0, 1, 0.45, kPercent});
        en(idDuckRel, "Duck Release", "Follower", {"Fast", "Medium", "Slow", "Very slow"}, 1);
        d.push_back({idWeather, "Weather", "Weather", 0, 1, 0, kPercent});
        en(idWeatherCurve, "Weather Curve", "Weather", {"Gentle", "Even", "Quick"}, 1);
        {
            static const char *wn[9] = {"Feedback", "Droplet", "Chance spread", "Taps spread", "Grit Mix", "Room", "Cutoff", "Detune", "Tape drive"};
            static const double wd[9] = {0.45, 0.7, 0.5, 0.6, 0.25, 0.4, 0.55, 0.3, 0.35};
            for (int k = 0; k < 9; ++k)
            {
                d.push_back({(clap_id)(idWDepth0 + k), std::string("Weather Depth ") + wn[k], "Weather", 0, 1, wd[k], kPercent});
                en((clap_id)(idWOn0 + k), (std::string("Weather Moves ") + wn[k]).c_str(), "Weather", {"Off", "On"}, 1);
            }
        }
        // v0.4.3 (added at the end of the list below): the Weather rows' and the droplets' directions
        en(idWDrift, "Weather Drift", "Weather", {"Off", "On"}, 0);
        d.push_back({idWDriftRange, "Weather Drift Range", "Weather", 0, 1, 0.2, kPercent});
        en(idWDriftRate, "Weather Drift Every", "Weather", {"1 bar", "4 bars", "8 bars", "16 bars"}, 1);
        en(idRatchetLive, "Ratchets Each Cycle", "Ratchets", {"Fixed", "New every cycle"}, 0);
        d.push_back({idRatchetAmt, "Ratchets How Many", "Ratchets", 0, 1, 0.4, kPercent});
        en(idRatchetMax, "Ratchets Up To", "Ratchets", {"2x", "4x", "8x"}, 1);
        // v0.4.1: Droplet's other settings
        en(idDropSyncRate, "Droplet Sync Rate", "Droplet", {"1/4 bar", "1/2 bar", "1 bar", "2 bars", "4 bars", "8 bars", "16 bars"}, 4);
        d.push_back({idDropFollow, "Droplet Follow", "Droplet", 0, 1, 0, kPercent});
        d.push_back({idDropDepth, "Droplet Depth", "Droplet", 0, 1, 1, kPercent});
        for (int k = 0; k < numDrops; ++k)
            en((clap_id)(idDropTgt0 + k), ("Droplet " + std::to_string(k + 1) + " Target").c_str(), "Droplet", dropDestNames(), 0); // v0.4.3: none at Init
        for (int k = 5; k < numDrops; ++k)
            d.push_back({dropAmtId(k), "Droplet " + std::to_string(k + 1) + " Amount", "Droplet", -1, 1, 0, kBipolar});
        for (int k = 0; k < numLfos; ++k)
        {
            const clap_id b = lfoBase(k);
            const std::string n = "LFO " + std::to_string(k + 1);
            d.push_back({b, n + " Rate", "Modulation", 0.01, 20, k == 0 ? 1.0 : k == 1 ? 0.2 : 0.5, kRate});
            std::vector<std::string> sh, dv;
            for (int i = 0; i < numLfoShapes; ++i)
                sh.push_back(lfoShapeName(i));
            for (int i = 0; i < numLfoDivs; ++i)
                dv.push_back(lfoDivName(i));
            en(b + 1, (n + " Shape").c_str(), "Modulation", sh, k == 1 ? 2 : 1);
            d.push_back({b + 2, n + " Sync", "Modulation", 0, 1, 0, kToggle});
            en(b + 3, (n + " Division").c_str(), "Modulation", dv, k == 0 ? 4 : k == 1 ? 6 : 4);
            const clap_id x = lfoExtra(k);
            d.push_back({x, n + " Phase", "Modulation", 0, 1, 0, kPercent});
            d.push_back({x + 1, n + " Smooth", "Modulation", 0, 1, 0, kPercent});
            d.push_back({x + 2, n + " Droplet", "Modulation", 0, 1, 0, kPercent});
            en(x + 3, (n + " Output").c_str(), "Modulation", {"Bipolar", "Unipolar"}, 0);
            std::vector<std::string> tg;
            for (int i = 0; i < numModTargets; ++i)
                tg.push_back(modTargetName(i));
            en(x + 4, (n + " Target").c_str(), "Modulation", tg, 0);
            d.push_back({x + 5, n + " Amount", "Modulation", -1, 1, 0, kBipolar});
        }
        for (int k = 0; k < numLfos; ++k) // v0.4.2: the Steps shape
        {
            const clap_id b = (clap_id)(idLfoSteps0 + 30 * k);
            const std::string n = "LFO " + std::to_string(k + 1);
            d.push_back({b, n + " Steps", "Modulation", 1, 16, 8, kInt});
            d.push_back({b + 1, n + " Step Glide", "Modulation", 0, 1, 0, kPercent});
            en(b + 2, (n + " Step Scale").c_str(), "Modulation", {"Off", "Semitones", "Major", "Minor", "Pentatonic", "Octaves"}, 0);
            for (int i = 0; i < 16; ++i)
                d.push_back({(clap_id)(b + 3 + i), n + " Step " + std::to_string(i + 1), "Modulation", -1, 1, 0, kBipolar});
        }
        en(idDistLaw, "Distance Law", "Space", {"Real", "Gentle", "Flat"}, 1);
        en(idDoppler, "Doppler", "Space", {"Off", "On"}, 0);
        d.push_back({idFrontBack, "Front/Back", "Space", 0, 1.8, 1, kPercent});
        d.push_back({idRoomSize, "Room Size", "Space", 0.5, 2, 1, kPercent});
        d.push_back({idRoomDamp, "Room Damping", "Space", 0, 1, 0.5, kPercent});
        en(idCountIn, "Count In", "Time", {"Off", "1 bar", "2 bars"}, 0);
        en(idTapRecords, "TAP Records", "Time", {"The pattern", "Until the tap count"}, 0);
        en(idTapSnap, "TAP Snap", "Time", {"Off", "To the step"}, 1);
        en(idCountClick, "Count Click", "Time", {"Off", "On"}, 1);
        {   // v0.4.3: which way each droplet and each Weather row moves
            static const char *wn[9] = {"Feedback", "Droplet", "Chance spread", "Taps spread", "Grit Mix", "Room", "Cutoff", "Detune", "Tape drive"};
            for (int k = 0; k < numDrops; ++k)
                en((clap_id)(idDropDir0 + k), ("Droplet " + std::to_string(k + 1) + " Direction").c_str(), "Droplet", {"Both ways", "Only up", "Only down"}, 0);
            for (int k = 0; k < 9; ++k)
                en((clap_id)(idWDir0 + k), (std::string("Weather Way ") + wn[k]).c_str(), "Weather", {"The usual way", "The other way", "Both ways"}, 0);
        }
        d.push_back({idDriveTone, "Drive Tone", "Character", -1, 1, 0, kBipolar});
        d.push_back({idFuzzBias, "Fuzz Bias", "Character", 0, 1, 0, kPercent});
        d.push_back({idFoldSym, "Fold Symmetry", "Character", 0, 1, 0, kPercent});
        d.push_back({idRectBlend, "Rectify Half/Full", "Character", 0, 1, 1, kPercent});
        d.push_back({idCrushBits, "Crush Bits", "Character", 1, 16, 16, kInt});
        d.push_back({idHeadroom16, "16-bit Headroom", "Character", -24, 12, 0, kDb});
        d.push_back({idRoll12, "12-bit Roll-off", "Character", 2000, 16000, 12000, kHz});
        d.push_back({idGrain12, "12-bit Grain", "Character", 0, 1, 0.25, kPercent});
        en(idPitchOn, "Pitch On", "Pitch", {"Off", "On"}, 1); // v0.4.3: Off plays every tap unshifted
        en(idFcFollow, "Follow the Forecast", "Time", {"Off", "Every 4 bars", "Every 8 bars", "Every 16 bars", "With the Weather"}, 0);
        d.push_back({idChancePct, "Chance", "Time", 0, 1, 0.7, kPercent});
        en(idTapFilt, "Tap Filters", "Filter", {"As made", "Follow the Filter", "Off"}, 1); // v0.4.6: the taps' own filters (Tapographic, Juba, Sleet) // how right the forecast is: each pass, the chance the option plays
        {
            static const char *sn[7] = {"LFO 1", "LFO 2", "LFO 3", "Random", "Follower", "Wheel", "Velocity"};
            for (int k = 0; k < 7; ++k)
                d.push_back({(clap_id)(idSrcDepth0 + k), std::string(sn[k]) + " Depth", "Modulation", 0, 2, 1, kPercent});
        }
        d.push_back({idRandRate, "Random Rate", "Modulation", 0.01, 20, 2, kRate});
        std::vector<std::string> srcs, tgts;
        for (int i = 0; i < numModSources; ++i)
            srcs.push_back(modSourceName(i));
        for (int i = 0; i < numModTargets; ++i)
            tgts.push_back(modTargetName(i));
        for (int k = 0; k < numModSlots; ++k)
        {
            const clap_id b = modBase(k);
            const std::string n = "Mod " + std::to_string(k + 1);
            en(b, (n + " Source").c_str(), "Modulation", srcs, 0);
            en(b + 1, (n + " Target").c_str(), "Modulation", tgts, 0);
            d.push_back({b + 2, n + " Amount", "Modulation", -1, 1, 0, kBipolar});
            en(b + 3, (n + " Swing").c_str(), "Modulation", {"As the source", "Both ways", "One way"}, 0);
        }
        // the Snapshot sequencer (Gullay's): 16 steps, each a stored snapshot (S1-S8) or "-" (blank)
        d.push_back({idSnapOn, "Snap Seq On", "Snapshots", 0, 1, 0, kToggle});
        en(idSnapRate, "Snap Seq Rate", "Snapshots", {"1/32", "1/16T", "1/16", "1/8T", "1/8", "1/4T", "1/4", "1/2", "1 bar", "1/64", "1/32T", "1/16D", "1/8D", "1/4D", "1/2D", "1/1T", "1/32D", "2 bars", "4 bars", "8 bars"}, 8);
        d.push_back({idSnapLen, "Snap Seq Length", "Snapshots", 1, 16, 8, kInt});
        en(idSnapOrder, "Snap Seq Order", "Snapshots", {"Forward", "Backward", "Ping-pong", "Random", "Drunk"}, 0);
        d.push_back({idSnapGlide, "Snap Seq Glide", "Snapshots", 0, 1, 0, kPercent});
        en(idSnapBlank, "Snap Seq Blank Steps", "Snapshots", {"Hold last snapshot", "Revert to preset"}, 0);
        d.push_back({idSnapVar, "Snap Seq Variation", "Snapshots", 0, 1, 1, kPercent});
        for (int i = 0; i < 16; ++i)
        {
            en(idSnapStep0 + (clap_id)i, ("Snap Step " + std::to_string(i + 1)).c_str(), "Snapshots", {"-", "S1", "S2", "S3", "S4", "S5", "S6", "S7", "S8"}, 0);
            d.push_back({idSnapChance0 + (clap_id)i, "Snap Step " + std::to_string(i + 1) + " Chance", "Snapshots", 0.01, 1, 1, kPercent});
        }
        return d;
    }());
    return defs;
}
const std::unordered_map<clap_id, int> &paramIndex()
{
    static const std::unordered_map<clap_id, int> &m = *new std::unordered_map<clap_id, int>([] {
        std::unordered_map<clap_id, int> r;
        for (size_t i = 0; i < paramDefs().size(); ++i)
            r[paramDefs()[i].id] = (int)i;
        return r;
    }());
    return m;
}
bool isStepped(Kind k) { return k == kToggle || k == kInt || k == kEnum || k == kNote; }
// v0.4.9: a value as stored: in range, and a whole step for a stepped setting. clap-wrapper turns a VST3 host's value for
// a stepped setting into, say, 5.5 (unrounded) but reports 5.5 back to the host as 5 (floor); Patter played and showed 6
// (it rounds), so after a reload the host showed, and sent back, the step below. Stored whole, all three agree.
inline double storedValue(const ParamDef &d, double v)
{
    v = std::clamp(v, d.min, d.max);
    return isStepped(d.kind) ? std::round(v) : v;
}
// the parameters a tap can lock, in LockId order
static const clap_id lockParam[numLocks] = {idTranspose, idDepth, idDriveAmt, idBits, idGritRate, idGritMix, idFCutoff, idFReso, idFMorph, idFSend, idFMix, idSway};
bool isLog(Kind k) { return k == kHz || k == kRate || k == kMs; }

std::string noteName(int n)
{
    static const char *nm[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    return std::string(nm[((n % 12) + 12) % 12]) + std::to_string(n / 12 - 2); // 60 = C3 (Bitwig, Ableton)
}
std::string valueText(const ParamDef &d, double v)
{
    char b[64];
    switch (d.kind)
    {
    case kPercent: std::snprintf(b, sizeof b, "%.0f %%", v * 100.0); break;
    case kBipolar: std::snprintf(b, sizeof b, "%+.0f %%", v * 100.0); break;
    case kDb:
        if (d.id == idSpecGate && v <= -89.5)
            return "Off";
        std::snprintf(b, sizeof b, d.id == idSpecTilt ? "%+.1f dB/oct" : "%+.1f dB", v);
        break;
    case kHz: v >= 1000 ? std::snprintf(b, sizeof b, "%.2f kHz", v / 1000.0) : std::snprintf(b, sizeof b, "%.0f Hz", v); break;
    case kRate: std::snprintf(b, sizeof b, v < 1 ? "%.2f Hz" : "%.1f Hz", v); break;
    case kMs: v >= 1000 ? std::snprintf(b, sizeof b, "%.2f s", v / 1000.0) : std::snprintf(b, sizeof b, "%.0f ms", v); break;
    case kSemis: std::snprintf(b, sizeof b, "%+.2f st", v); break;
    case kToggle: return v >= 0.5 ? "On" : "Off";
    case kInt:
        if (d.id == idPattern) { static const char *fc[5] = {"As made", "Sleet", "Ice", "Hail", "Snow"}; std::snprintf(b, sizeof b, "%s", fc[std::clamp((int)std::lround(v), 0, 4)]); break; }
        std::snprintf(b, sizeof b, "%d", (int)std::lround(v)); break;
    case kEnum: return d.labels[(size_t)std::clamp((int)std::lround(v), 0, (int)d.labels.size() - 1)];
    case kNote: return noteName((int)std::lround(v));
    case kCutoff: { const double hz = 440.0 * std::exp2(v / 12.0); hz >= 1000 ? std::snprintf(b, sizeof b, "%.2f kHz", hz / 1000.0) : std::snprintf(b, sizeof b, "%.0f Hz", hz); break; }
    case kBits: std::snprintf(b, sizeof b, "%.1f bit", v); break;
    case kPlain:
        if (d.id == idFine || d.id == idDetune)
        {
            std::snprintf(b, sizeof b, d.id == idFine ? "%+.0f ct" : "\xc2\xb1%.0f ct", v);
            break;
        }
        std::snprintf(b, sizeof b, "%.3f", v);
        break;
    default: std::snprintf(b, sizeof b, "%.3f", v); break;
    }
    return b;
}
bool textValue(const ParamDef &d, const char *text, double &out)
{
    std::string t = text;
    if (d.kind == kEnum)
    {
        for (size_t i = 0; i < d.labels.size(); ++i)
            if (d.labels[i] == t)
                return out = (double)i, true;
    }
    if (d.kind == kToggle)
    {
        if (t == "On" || t == "on" || t == "1")
            return out = 1, true;
        if (t == "Off" || t == "off" || t == "0")
            return out = 0, true;
    }
    if (d.kind == kNote && !t.empty()) // a note name: C3, F#2, Bb4 (60 = C3)
    {
        static const int base[7] = {9, 11, 0, 2, 4, 5, 7}; // A B C D E F G
        const char c = (char)std::toupper((unsigned char)t[0]);
        if (c >= 'A' && c <= 'G')
        {
            int n = base[c - 'A'];
            size_t k = 1;
            if (k < t.size() && t[k] == '#')
                ++n, ++k;
            else if (k < t.size() && (t[k] == 'b' || t[k] == 'B'))
                --n, ++k;
            char *e = nullptr;
            const long oct = std::strtol(t.c_str() + k, &e, 10);
            if (e != t.c_str() + k)
                return out = std::clamp((double)(n + 12 * (oct + 2)), d.min, d.max), true;
        }
    }
    if (d.id == idSpecGate && (t == "Off" || t == "off"))
        return out = -90, true;
    if (d.id == idPattern) // the forecast's names
    {
        static const char *fc[5] = {"as made", "sleet", "ice", "hail", "snow"};
        std::string lo = t;
        for (auto &ch : lo)
            ch = (char)std::tolower((unsigned char)ch);
        for (int k = 0; k < 5; ++k)
            if (lo.rfind(std::string(fc[k]).substr(0, 3), 0) == 0)
                return out = k, true;
    }
    if (t.rfind("\xc2\xb1", 0) == 0) // a leading ± (Detune)
        text += 2, t = t.substr(2);
    char *e = nullptr;
    double v = std::strtod(text, &e);
    if (e == text)
        return false;
    if (d.kind == kPercent || d.kind == kBipolar)
        v /= 100.0;
    if (d.kind == kHz && std::strstr(text, "k"))
        v *= 1000.0;
    if (d.kind == kMs && std::strstr(text, " s"))
        v *= 1000.0;
    if (d.kind == kInt && d.id == idPattern)
        v -= 1;
    if (d.kind == kCutoff) // typed in Hz (or kHz)
        v = 12.0 * std::log2(std::max(1.0, (std::strstr(text, "k") ? v * 1000.0 : v)) / 440.0);
    out = std::clamp(v, d.min, d.max);
    return true;
}

// ---------------------------------------------------------------------------
// v0.4.9: true while this thread is inside process() or params flush (the audio side); push() picks its queue by it
static thread_local bool tAudioSide = false;
struct AudioSide
{
    bool was;
    AudioSide() : was(tAudioSide) { tAudioSide = true; }
    ~AudioSide() { tAudioSide = was; }
};

struct Plugin
{
    clap_plugin_t clap{};
    const clap_host_t *host{nullptr};
    const clap_host_params_t *hostParams{nullptr};
    const clap_host_state_t *hostState{nullptr};
    Engine *engine{new Engine()};
    // v0.4.1: the LFOs' drawn curves (main thread), sent to the engine
    std::vector<Engine::CurvePoint> curves[numLfos];
    static std::vector<Engine::CurvePoint> defaultCurve() { return {{0, 0, 1}, {0.12f, 0.9f, 0.5f}, {0.3f, 0.2f, 2}, {0.42f, 0.6f, 1}, {0.62f, -0.8f, 0.45f}, {0.8f, -0.2f, 2.2f}, {1, 0, 1}}; }
    // Follow (v0.4.2): the key (Krumhansl-Kessler profiles against the heard pitch-class energy) and the tempo
    // (the commonest spacing of the attacks, folded into 70-180 bpm)
    static std::string fnum(double v) { char b[32]; std::snprintf(b, sizeof b, "%.4g", v); return b; }
    std::string followJson() const
    {
        const bool on = engine->listening.load();
        const int frames = engine->chromaFrames.load();
        std::string o = std::string("{\"on\":") + (on ? "1" : "0") + ",\"frames\":" + std::to_string(frames);
        if (frames >= 3)
        {
            static const double maj[12] = {6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88};
            static const double mnr[12] = {6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17};
            double c[12], cm = 0;
            for (int i = 0; i < 12; ++i)
                c[i] = engine->chroma[(size_t)i].load(), cm += c[i] / 12.0;
            struct R { double r; int key, minor; } best{-2, 0, 0}, second{-2, 0, 0};
            for (int mode = 0; mode < 2; ++mode)
                for (int k = 0; k < 12; ++k)
                {
                    const double *pr = mode ? mnr : maj;
                    double pm = 0, sxy = 0, sxx = 0, syy = 0;
                    for (int i = 0; i < 12; ++i)
                        pm += pr[i] / 12.0;
                    for (int i = 0; i < 12; ++i)
                    {
                        const double x = c[(i + k) % 12] - cm, y = pr[i] - pm;
                        sxy += x * y, sxx += x * x, syy += y * y;
                    }
                    const double r = sxx > 0 ? sxy / std::sqrt(sxx * syy) : 0;
                    if (r > best.r)
                        second = best, best = {r, k, mode};
                    else if (r > second.r)
                        second = {r, k, mode};
                }
            char b[200];
            std::snprintf(b, sizeof b, ",\"key\":%d,\"minor\":%d,\"sure\":%.2f,\"key2\":%d,\"minor2\":%d,\"sure2\":%.2f", best.key, best.minor, std::max(0.0, best.r), second.key, second.minor, std::max(0.0, second.r));
            o += b;
            o += ",\"chroma\":[";
            double mx = 1e-12;
            for (double x : c)
                mx = std::max(mx, x);
            for (int i = 0; i < 12; ++i)
                o += (i ? "," : "") + fnum(std::round(c[i] / mx * 100.0) / 100.0);
            o += "]";
        }
        const int n = std::min(64, engine->fOnsetCount.load());
        if (n >= 6)
        {
            std::vector<double> t;
            const int k0 = engine->fOnsetCount.load();
            for (int i = 0; i < n; ++i)
                t.push_back((double)engine->fOnsetAt[(size_t)((k0 - 1 - i) & 63)].load() / engine->sampleRateNow());
            double score[111]{};
            for (size_t i = 0; i < t.size(); ++i)
                for (size_t j = i + 1; j < t.size() && j < i + 8; ++j)
                {
                    double gap = std::fabs(t[i] - t[j]);
                    if (gap < 0.12 || gap > 4.0)
                        continue;
                    double bpm = 60.0 / gap;
                    while (bpm < 70)
                        bpm *= 2;
                    while (bpm > 180)
                        bpm /= 2;
                    for (int b = 0; b <= 110; ++b) // a soft vote around it
                        score[b] += std::exp(-0.5 * std::pow(((70.0 + b) - bpm) / 1.5, 2.0)) / (double)(j - i);
                }
            int bi = 0;
            for (int b = 1; b <= 110; ++b)
                if (score[b] > score[bi])
                    bi = b;
            if (score[bi] > 0)
                o += ",\"bpm\":" + std::to_string(70 + bi);
        }
        return o + "}";
    }
    void publishCurves()
    {
        for (int k = 0; k < numLfos; ++k)
        {
            if (curves[k].size() < 2)
                curves[k] = defaultCurve();
            engine->setCurve(k, curves[k].data(), (int)curves[k].size());
        }
    }
    static bool parseCurve(std::istream &is, std::vector<Engine::CurvePoint> &out)
    {
        int n = 0;
        if (!(is >> n) || n < 2 || n > 32)
            return false;
        std::vector<Engine::CurvePoint> v;
        for (int i = 0; i < n; ++i)
        {
            Engine::CurvePoint p{};
            if (!(is >> p.x >> p.y >> p.t) || !std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.t))
                return false;
            p.x = std::clamp(p.x, 0.f, 1.f), p.y = std::clamp(p.y, -1.f, 1.f), p.t = std::clamp(p.t, 0.05f, 20.f);
            v.push_back(p);
        }
        std::sort(v.begin(), v.end(), [](const auto &a, const auto &b) { return a.x < b.x; });
        v.front().x = 0, v.back().x = 1;
        out = v;
        return true;
    }
    std::string curveText(int k) const
    {
        std::string o = std::to_string(curves[k].size());
        char b[64];
        for (const auto &p : curves[k])
            std::snprintf(b, sizeof b, " %.4f %.4f %.3f", (double)p.x, (double)p.y, (double)p.t), o += b;
        return o;
    }
    Params params;
    std::vector<std::atomic<float>> value;
    std::vector<float> mod; // host modulation on top (audio thread)
    std::atomic<bool> dirty{true};
    double sampleRate{48000};
    std::vector<float> bufL, bufR;
    GyMidiLearn learn;
    // the eight patterns (main thread owns them; the engine gets copies)
    std::array<PatternData, kAllSlots> pats{}; // 0-7 the pattern slots; 8-15 the snapshots' own patterns
    std::atomic<unsigned> patVer{1};
    // MIDI (audio thread)
    int midiTransposeNote{-1};
    float midiVelocity{0}, modWheel{0};
    bool noteSeen{false}; // a note has come in (the Velocity section uses its velocity; before, every echo at full)
    // MIDI recording: notes after the first become taps (audio thread writes, the main thread builds the pattern)
    struct RecNote { double sec; int note; float vel; };
    static constexpr int recMax = 33;
    RecNote rec[recMax]{};
    std::atomic<int> recN{0};
    std::atomic<int> recState{0}; // 0 idle, 1 armed (waiting for the first note), 2 recording, 3 done (main thread takes it)
    double recClock{0};          // seconds since the first note (audio thread)
    bool recWasArmed{false};
    double sinceLast{0};
    // Clear
    bool clearWas{false};
    // window
    void *gui{nullptr};
    uint32_t guiW{1280}, guiH{940};
    int optFlats{0}, optSkin{0}, optMode{0};
    std::atomic<bool> metroOn{false}; // v0.4.2: the count-in click, while the window counts in or records // v0.4 window options: note names, skin, Light / Dark / Follow the system
    double guiScale{1.0};
    struct GuiBridge;
    GuiBridge *bridge{nullptr};
    std::string presetName;
    // changes on their way to the host. v0.4.9: one queue per writer, so each has one writer and one reader: the window
    // (main thread) and the audio side (process and flush: Clear springing back, MIDI Learn). One shared queue could lose
    // or tear an event when both wrote at once (a lost gesture end leaves a host's automation recording stuck).
    struct GuiEvent { uint16_t type; clap_id id; double value; };
    struct Ring
    {
        static constexpr size_t size = 1024;
        GuiEvent q[size];
        std::atomic<size_t> head{0}, tail{0};
    };
    Ring qMain, qAudio;

    Plugin()
    {
        const auto &d = paramDefs();
        value = std::vector<std::atomic<float>>(d.size());
        mod.assign(d.size(), 0.f);
        for (size_t i = 0; i < d.size(); ++i)
            value[i].store((float)d[i].def);
        snapOv.assign(d.size(), std::numeric_limits<float>::quiet_NaN());
        snapHeld.reset(new std::atomic<bool>[d.size()]);
        for (size_t i = 0; i < d.size(); ++i)
            snapHeld[i].store(false);
        for (auto id : snapIds())
            snapIdx.push_back(indexOf(id));
        snapFrom.assign(snapN(), 0.f), snapTo.assign(snapN(), 0.f);
        defaultPatterns();
        // v0.4.9: the drawn LFO curves start as the default (they were empty until activate, so a state saved before
        // activation said "no points", which loads as the default: saved again, a different state)
        for (auto &c : curves)
            c = defaultCurve();
    }
    ~Plugin() { delete engine; }
    void defaultPatterns()
    {
        const auto &f = factoryPatterns();
        for (int s = 0; s < kSlots; ++s) // v0.4.3: Today is the first rain pattern; the forecast fills 2-4 (5-8 stay empty)
            pats[(size_t)s] = s == 0 ? f[0].data : PatternData{4, 4, 0, {}};
    }
    std::array<std::atomic<int>, kAllSlots> patN{}; // each slot's tap count, for the audio thread (MIDI Record's "as the pattern")
    void publishPatterns()
    {
        for (int s = 0; s < kAllSlots; ++s)
            engine->setPattern(s, pats[(size_t)s]), patN[(size_t)s].store(pats[(size_t)s].n ? pats[(size_t)s].n : 8);
        patVer.fetch_add(1);
    }
    void publishPattern(int s)
    {
        if (s < 0 || s >= kAllSlots)
            return;
        engine->setPattern(s, pats[(size_t)s]), patN[(size_t)s].store(pats[(size_t)s].n ? pats[(size_t)s].n : 8);
        patVer.fetch_add(1);
    }
    int indexOf(clap_id id) const
    {
        auto it = paramIndex().find(id);
        return it == paramIndex().end() ? -1 : it->second;
    }
    // a parameter as the sound uses it: the Snapshot sequencer's value while it plays one, else the knob
    float cur(int i) const
    {
        const float o = snapOv[(size_t)i];
        return std::isfinite(o) ? o : value[(size_t)i].load(std::memory_order_relaxed);
    }
    float val(clap_id id) const { const int i = indexOf(id); return i < 0 ? 0.f : cur(i); }
    float valMod(clap_id id) const
    {
        const int i = indexOf(id);
        if (i < 0)
            return 0.f;
        const auto &d = paramDefs()[(size_t)i];
        return (float)std::clamp((double)cur(i) + (double)mod[(size_t)i], d.min, d.max);
    }
    int step(clap_id id) const { return (int)std::lround(val(id)); }

    // ----- the Snapshot sequencer (Gullay's): 8 stored sounds, stepped through in time (the audio thread plays them).
    // A snapshot is the whole sound: every setting except the sequencer itself, MIDI, Clear and Sync. Knobs glide
    // between snapshots; switches (patterns, modes, toggles) change on the step. Slot 8 is the preset last loaded,
    // for "Revert to preset" on blank steps.
    static constexpr int numSnaps = 8, numSnapSteps = 16, presetSlot = numSnaps;
    static const std::vector<clap_id> &snapIds()
    {
        static const std::vector<clap_id> ids = [] {
            std::vector<clap_id> v;
            for (auto &d : paramDefs())
            {
                const std::string &n = d.name;
                if (n.rfind("Snap ", 0) == 0 || n.rfind("MIDI", 0) == 0 || n == "Clear" || n == "Sync" || n == "Tap Count" || n == "Record Quantize" ||
                    n == "Click Velocity" || n == "TAP Velocity")
                    continue;
                v.push_back(d.id);
            }
            return v;
        }();
        return ids;
    }
    static size_t snapN() { return snapIds().size(); }
    std::unique_ptr<std::atomic<float>[]> snapVal{new std::atomic<float>[(numSnaps + 1) * snapN()]};
    std::atomic<bool> snapValid[numSnaps + 1]{};
    std::atomic<bool> snapHasPat[numSnaps]{};  // the snapshot keeps its own pattern (slot 8 + k)
    std::atomic<int> snapLoaded{-1};           // the snapshot last put on the knobs (recall / store), -1 none
    std::atomic<int> snapPosShown{-1}, snapCurShown{-1};
    std::vector<float> snapOv;                  // per parameter: the value the sequencer plays, or NaN
    // per parameter: you (or the host) moved it while the sequencer plays: it stays yours until a preset or snapshot loads
    std::unique_ptr<std::atomic<bool>[]> snapHeld;
    void snapLetGo() { for (size_t i = 0; i < snapOv.size(); ++i) snapHeld[i].store(false, std::memory_order_relaxed); }
    void snapHold(int i) { if (i >= 0 && (size_t)i < snapOv.size()) snapHeld[(size_t)i].store(true, std::memory_order_relaxed); }
    std::vector<int> snapIdx;                   // parameter index of each snapshot entry
    std::vector<float> snapFrom, snapTo;        // sized once, never on the audio thread
    int snapCur{-1}, snapPos{-1};
    long snapLast{std::numeric_limits<long>::min()};
    double snapStart{0};
    bool snapOvOn{false};
    static float snapHash(long k, int salt)
    {
        uint32_t x = (uint32_t)(k * 2654435761u) ^ (uint32_t)(salt * 40503u + 0x9e3779b9u);
        x ^= x >> 15, x *= 0x2c1b3c6du, x ^= x >> 12, x *= 0x297a2d39u, x ^= x >> 15;
        return (float)(x & 0xffffff) / 16777216.f;
    }
    float baseOf(int pi) const { return value[(size_t)pi].load(std::memory_order_relaxed); }
    void snapStore(int k) // main thread: the knobs into snapshot k, and (k < 8) the pattern playing, as its own
    {
        for (size_t i = 0; i < snapN(); ++i)
            snapVal[(size_t)k * snapN() + i].store(baseOf(snapIdx[i]), std::memory_order_relaxed);
        snapValid[k].store(true);
        if (k < numSnaps)
        {
            const int slot = std::clamp((int)std::lround(baseOf(indexOf(idPattern))), 0, kSlots - 1);
            pats[(size_t)(kSlots + k)] = pats[(size_t)slot];
            snapHasPat[k].store(true);
            publishPattern(kSlots + k);
        }
    }
    // main thread: snapshot k onto the knobs; its pattern back into the slot it came from
    void snapRecall(int k)
    {
        const auto &ids = snapIds();
        for (size_t i = 0; i < ids.size(); ++i)
            setValue(ids[i], snapVal[(size_t)k * snapN() + i].load(), true);
        if (snapHasPat[k].load())
        {
            const int slot = std::clamp((int)std::lround(baseOf(indexOf(idPattern))), 0, kSlots - 1);
            pats[(size_t)slot] = pats[(size_t)(kSlots + k)];
            publishPattern(slot);
        }
        snapLoaded.store(k);
        snapLetGo();
    }
    void snapTakePreset() // the preset just loaded becomes "Revert to preset"'s target
    {
        snapLetGo();
        snapStore(presetSlot);
        snapLoaded.store(-1);
    }
    // audio thread, before the settings are read. Each step: a snapshot that passes its chance plays (gliding from
    // what's playing). A blank step, a step that misses its chance, or one naming an empty slot is a blank: "Hold
    // last" keeps what's playing (before any snapshot has played, the knobs); "Revert to preset" goes back to it.
    void runSnapSeq()
    {
        bool any = false;
        for (int k = 0; k < numSnaps; ++k)
            any = any || snapValid[k].load(std::memory_order_relaxed);
        if (!any || value[(size_t)indexOf(idSnapOn)].load(std::memory_order_relaxed) < 0.5f)
        {
            if (snapOvOn)
            {
                std::fill(snapOv.begin(), snapOv.end(), std::numeric_limits<float>::quiet_NaN());
                snapOvOn = false, dirty.store(true, std::memory_order_relaxed);
            }
            snapCur = -1, snapPos = -1, snapLast = std::numeric_limits<long>::min();
            snapPosShown.store(-1), snapCurShown.store(-1);
            return;
        }
        static constexpr float rateBeats[20] = {0.125f, 1.f / 6.f, 0.25f, 1.f / 3.f, 0.5f, 2.f / 3.f, 1.f, 2.f, 4.f, 0.0625f, 1.f / 12.f, 0.375f, 0.75f, 1.5f, 3.f, 8.f / 3.f, 0.1875f, 8.f, 16.f, 32.f};
        const double rb = rateBeats[std::clamp(step(idSnapRate), 0, 19)];
        const double beats = engine->songBeatsNow();
        const long k = (long)std::floor(beats / rb);
        const int L = std::clamp(step(idSnapLen), 1, numSnapSteps);
        const auto &ids = snapIds();
        if (k != snapLast)
        {
            auto pmod = [](long a, long m) { return (int)(((a % m) + m) % m); };
            int pos = 0;
            switch (step(idSnapOrder))
            {
            default: pos = pmod(k, L); break;
            case 1: pos = L - 1 - pmod(k, L); break;
            case 2: { const long Pp = std::max(1, 2 * L - 2); const int m = pmod(k, Pp); pos = m < L ? m : (int)Pp - m; break; }
            case 3: pos = std::min(L - 1, (int)(snapHash(k, 7) * (float)L)); break;
            case 4: pos = (k == snapLast + 1 && snapPos >= 0) ? pmod(snapPos + (snapHash(k, 11) < 0.5f ? -1 : 1), L) : pmod(k, L); break;
            }
            snapPos = pos;
            const int want = step(idSnapStep0 + (clap_id)pos) - 1;
            // Variation scales every step's chance at once: 100 % as set, 0 % every step plays
            const float ch = 1.f - std::clamp(val(idSnapVar), 0.f, 1.f) * (1.f - val(idSnapChance0 + (clap_id)pos));
            const bool pass = ch >= 0.999f || snapHash(k, 3 + pos) < ch;
            int target = snapCur; // blank, Hold last: keep what's playing
            if (want >= 0 && want < numSnaps && snapValid[want].load(std::memory_order_relaxed) && pass)
                target = want;
            else if (step(idSnapBlank) == 1) // blank, Revert to preset
                target = snapValid[presetSlot].load(std::memory_order_relaxed) ? presetSlot : -1;
            if (target != snapCur || snapLast == std::numeric_limits<long>::min())
            {
                for (size_t i = 0; i < ids.size(); ++i)
                {
                    const float o = snapOv[(size_t)snapIdx[i]];
                    snapFrom[i] = std::isfinite(o) ? o : baseOf(snapIdx[i]);
                    snapTo[i] = target >= 0 ? snapVal[(size_t)target * snapN() + i].load(std::memory_order_relaxed) : baseOf(snapIdx[i]);
                }
                snapCur = target, snapStart = (double)k * rb;
                dirty.store(true, std::memory_order_relaxed); // its own pattern may differ even where the knobs don't
            }
            snapLast = k;
            snapPosShown.store(pos), snapCurShown.store(snapCur);
        }
        if (snapCur < 0 && !snapOvOn)
            return;
        const float g = val(idSnapGlide);
        const double prog = g <= 0.001f ? 1.0 : std::clamp((beats - snapStart) / ((double)g * rb), 0.0, 1.0);
        bool changed = false;
        for (size_t i = 0; i < ids.size(); ++i)
        {
            const float to = snapCur >= 0 ? snapTo[i] : baseOf(snapIdx[i]);
            const auto &d = paramDefs()[(size_t)snapIdx[i]];
            float v = isStepped(d.kind) ? to : snapFrom[i] + (to - snapFrom[i]) * (float)prog;
            if (snapHeld[(size_t)snapIdx[i]].load(std::memory_order_relaxed)) // yours: the knob plays
                v = std::numeric_limits<float>::quiet_NaN();
            if (!(snapOv[(size_t)snapIdx[i]] == v || (std::isnan(v) && std::isnan(snapOv[(size_t)snapIdx[i]]))))
                snapOv[(size_t)snapIdx[i]] = v, changed = true;
        }
        snapOvOn = true;
        if (snapCur < 0 && prog >= 1.0) // back on the knobs: let go
        {
            std::fill(snapOv.begin(), snapOv.end(), std::numeric_limits<float>::quiet_NaN());
            snapOvOn = false, changed = true;
        }
        if (changed)
            dirty.store(true, std::memory_order_relaxed);
    }
    void setValue(clap_id id, double v, bool toHost)
    {
        const int i = indexOf(id);
        if (i < 0)
            return;
        const auto &d = paramDefs()[(size_t)i];
        v = storedValue(d, v);
        value[(size_t)i].store((float)v, std::memory_order_relaxed);
        dirty.store(true, std::memory_order_relaxed);
        if (toHost)
            push(0, id, v);
    }
    // audio thread: the parameters as the engine wants them
    void buildParams()
    {
        Params &P = params;
        P.mix = valMod(idMix), P.outDb = valMod(idOutput), P.feedback = valMod(idFeedback), P.climb = val(idClimb) >= 0.5f;
        P.lowCut = valMod(idLowCut), P.highCut = valMod(idHighCut);
        P.transpose = valMod(idTranspose), P.depth = valMod(idDepth), P.scale = (int)std::lround(val(idScale)), P.spread = valMod(idSpread);
        if (val(idMidiTranspose) >= 0.5f && midiTransposeNote >= 0)
            P.transpose = std::clamp(P.transpose + (float)(midiTransposeNote - (int)std::lround(val(idMidiRoot))), -24.f, 24.f);
        P.sync = val(idSync) >= 0.5f, P.freeMs = valMod(idFreeLen), P.speed = (int)std::lround(val(idSpeed));
        P.morphMs = valMod(idMorph);
        { // v0.4.5 Chance of: the option chosen (or followed); each pass of the pattern rolls whether it comes true
            const int sel = chanceSelected();
            if (sel != chanceSel)
                chanceSel = sel, chancePlay = chanceRoll(sel), selNow.store(sel, std::memory_order_relaxed);
            P.slot = chancePlay;
            slotNow.store(chancePlay, std::memory_order_relaxed);
        }
        P.tape = val(idTape) >= 0.5f, P.tapeDrive = valMod(idTapeDrive), P.tapeSat = valMod(idTapeSat), P.tapeBias = valMod(idTapeBias);
        P.memRate = valMod(idMemRate);
        P.sway = valMod(idSway), P.swayRate = valMod(idSwayRate), P.swayHold = valMod(idSwayHold), P.swayWander = valMod(idSwayWander);
        P.pan = valMod(idPan), P.spaceOn = val(idSpaceOn) >= 0.5f, P.spaceMix = valMod(idSpaceMix), P.spaceSize = valMod(idSpaceSize), P.orbit = valMod(idOrbit);
        P.fModel = step(idFModel), P.fShape = step(idFShape), P.fPlace = step(idFPlace);
        P.fCutoff = valMod(idFCutoff), P.fReso = valMod(idFReso), P.fMorph = valMod(idFMorph), P.fSend = valMod(idFSend), P.fMix = valMod(idFMix);
        P.driveType = step(idDriveType), P.driveAmt = valMod(idDriveAmt);
        P.bits = valMod(idBits), P.gritRate = valMod(idGritRate), P.gritMix = valMod(idGritMix), P.gritTilt = valMod(idGritTilt), P.gritNoise = valMod(idGritNoise);
        P.gritSmooth = val(idGritSmooth) >= 0.5f, P.gritFollow = val(idGritChip) >= 0.5f, P.gritPlace = step(idGritPlace), P.mem16 = val(idMem16) >= 0.5f;
        for (int k = 0; k < 2; ++k)
        {
            const clap_id b = lfoBase(k), x = lfoExtra(k);
            P.lfoRate[k] = valMod(b), P.lfoShape[k] = (int)std::lround(val(b + 1)), P.lfoSync[k] = val(b + 2) >= 0.5f, P.lfoDiv[k] = (int)std::lround(val(b + 3));
            P.lfoPhase[k] = valMod(x), P.lfoSmooth[k] = valMod(x + 1), P.lfoDrop[k] = valMod(x + 2), P.lfoUni[k] = step(x + 3) == 1, P.lfoTgt[k] = step(x + 4), P.lfoAmt[k] = valMod(x + 5);
        }
        P.randRate = valMod(idRandRate);
        for (int k = 0; k < numModSlots; ++k)
        {
            const clap_id b = modBase(k);
            P.modSrc[k] = (int)std::lround(val(b)), P.modTgt[k] = (int)std::lround(val(b + 1)), P.modAmt[k] = valMod(b + 2), P.modSwing[k] = step(b + 3);
        }
        for (int k = 0; k < 7; ++k)
            P.srcDepth[k] = valMod((clap_id)(idSrcDepth0 + k));
        for (int k = 0; k < numLfos; ++k)
        {
            const clap_id b = (clap_id)(idLfoSteps0 + 30 * k);
            P.lfoSteps[k] = step(b), P.lfoGlide[k] = val(b + 1), P.lfoQuant[k] = step(b + 2);
            for (int i = 0; i < 16; ++i)
                P.lfoStep[k][i] = val((clap_id)(b + 3 + i));
        }
        P.distLaw = step(idDistLaw), P.doppler = step(idDoppler) == 1, P.frontBack = valMod(idFrontBack), P.roomSize = valMod(idRoomSize), P.roomDamp = valMod(idRoomDamp);
        P.metro = metroOn.load(std::memory_order_relaxed);
        P.dropSyncIdx = step(idDropSyncRate), P.dropFollow = valMod(idDropFollow), P.dropDepth = valMod(idDropDepth), P.dropStepped = step(idDropPerTap) == 1;
        for (int k = 0; k < numDrops; ++k)
            P.dropDest[k] = step((clap_id)(idDropTgt0 + k)), P.dropAmt[k] = valMod(dropAmtId(k)), P.dropDir[k] = step((clap_id)(idDropDir0 + k));
        P.modWheel = modWheel, P.velocity = midiVelocity, P.noteVel = noteSeen ? midiVelocity : 1.f;
        // v0.3
        P.root = (int)std::lround(val(idMidiRoot));
        P.fine = valMod(idFine), P.detune = valMod(idDetune), P.glideMs = valMod(idGlide), P.grainMs = valMod(idGrain), P.formant = val(idFormant) >= 0.5f;
        P.resOn = val(idResOn) >= 0.5f, P.resModel = step(idResModel), P.resFollow = step(idResFollow) == 1, P.resTune = valMod(idResTune);
        P.resDecay = valMod(idResDecay) * 0.001f, P.resBright = valMod(idResBright), P.resSpread = valMod(idResSpread), P.resDrive = valMod(idResDrive);
        P.resMix = valMod(idResMix), P.resPlace = step(idResPlace);
        P.heightOff = valMod(idSpaceHeight), P.headSize = valMod(idHeadSize), P.shadow = valMod(idShadow), P.room = valMod(idRoom), P.air = valMod(idAir);
        P.orbitSync = val(idOrbitSync) >= 0.5f, P.orbitBars = (float)(1 << std::clamp(step(idOrbitBars), 0, 4));
        P.gravity = valMod(idDropGravity), P.dropSync = val(idDropSync) >= 0.5f;
        P.velLevel = valMod(idVelLevel), P.velCutoff = valMod(idVelCutoff), P.velDrive = valMod(idVelDrive), P.velDist = valMod(idVelDist), P.velFb = valMod(idVelFb);
        P.velCurve = step(idVelCurve);
        P.spec.shift = valMod(idSpecShift), P.spec.harmonize = valMod(idSpecHarm), P.spec.smear = valMod(idSpecSmear), P.spec.freeze = valMod(idSpecFreeze);
        P.spec.tilt = valMod(idSpecTilt), P.spec.sparkle = valMod(idSpecSparkle), P.spec.gateDb = valMod(idSpecGate), P.specWidth = valMod(idSpecWidth);
        P.spec.res = step(idSpecRes), P.spec.freezeMode = step(idSpecFreezeMode);
        // v0.4
        P.memBits = step(idMem16);
        P.pitchOff = step(idPitchOn) == 0, P.tapFilt = step(idTapFilt);
        P.headroom16 = valMod(idHeadroom16), P.roll12 = valMod(idRoll12), P.grain12 = valMod(idGrain12), P.driveTone = valMod(idDriveTone);
        P.dx.bias = valMod(idFuzzBias), P.dx.sym = valMod(idFoldSym), P.dx.rect = valMod(idRectBlend), P.dx.bits = valMod(idCrushBits);
        P.oversample = step(idOversample) == 2 ? 4 : step(idOversample) == 1 ? 2 : 1;
        P.freeze = step(idFreezeOn) == 1, P.freezeLen = step(idFreezeLen), P.freezeMute = step(idFreezeMute) == 1;
        P.freezeRand = step(idFreezeRand) == 1, P.freezeChance = val(idFreezeChance), P.freezeHold = step(idFreezeHold), P.freezeLens = step(idFreezeLens);
        P.folSrc = step(idFolSrc), P.folChan = step(idFolChan), P.folLo = valMod(idFolLo), P.folHi = valMod(idFolHi), P.folAtt = valMod(idFolAtt), P.folRel = valMod(idFolRel);
        P.folGain = valMod(idFolGain), P.folThr = valMod(idFolThr), P.folMode = step(idFolMode), P.folInv = step(idFolInv) == 1;
        P.duckOn = step(idDuckOn) == 1, P.duckAmt = valMod(idDuckAmt), P.duckRel = step(idDuckRel);
        P.ratchetLive = step(idRatchetLive) == 1, P.ratchetAmt = val(idRatchetAmt), P.ratchetMax = step(idRatchetMax) == 2 ? 8 : step(idRatchetMax) == 1 ? 4 : 2;
        // Weather (the engine applies it, so it can be modulated)
        P.weather = weatherNow(), P.weatherCurve = step(idWeatherCurve);
        for (int k = 0; k < 9; ++k)
            P.wDepth[k] = step((clap_id)(idWOn0 + k)) == 1 ? val((clap_id)(idWDepth0 + k)) : 0.f, P.wDir[k] = step((clap_id)(idWDir0 + k));
        // the Snapshot sequencer playing a snapshot that keeps its own pattern: that pattern plays
        if (snapCur >= 0 && snapCur < numSnaps && snapHasPat[snapCur].load(std::memory_order_relaxed))
            P.slot = kSlots + snapCur;
        else
            chanceMood(P); // an option's own sound only while its pattern is the one playing
    }

    // Weather (v0.4): one knob moves several settings from where they are, each by its own depth
    double weatherDrift{0}, weatherDriftTarget{0};
    long weatherDriftStep{-1};
    float weatherNow() const
    {
        float w = val(idWeather);
        if (step(idWDrift) == 1)
            w += val(idWDriftRange) * (float)weatherDrift;
        return std::clamp(w, 0.f, 1.f);
    }
    double songBeats{0};
    std::atomic<int> slotNow{0};
    // ----- v0.4.5 Chance of (audio thread): 0 as made, 1 Sleet, 2 Ice, 3 Hail, 4 Snow
    int chanceSel{-1}, chancePlay{0};
    std::atomic<int> selNow{0};
    uint32_t chanceRng{0x2545F491u};
    float lastCycle{0};
    int chanceSelected() const
    {
        const int ff = step(idFcFollow);
        if (ff == 4) // with the Weather: clear plays as made, then Sleet .. Snow
            return std::clamp((int)(weatherNow() * 5.f), 0, 4);
        if (ff > 0) // Sleet, Ice, Hail, Snow in turn
            return 1 + (int)(std::floor(std::max(0.0, songBeats) / (4.0 * (ff == 1 ? 4 : ff == 2 ? 8 : 16)))) % 4;
        return std::clamp((int)std::lround(val(idPattern)), 0, 4);
    }
    int chanceRoll(int sel)
    {
        if (sel <= 0)
            return 0;
        chanceRng ^= chanceRng << 13, chanceRng ^= chanceRng >> 17, chanceRng ^= chanceRng << 5;
        return (float)(chanceRng >> 8) / 16777216.f < val(idChancePct) ? sel : 0;
    }
    // each pass of the pattern: roll again; a new choice (or Follow moving on): rebuild
    void chanceTick()
    {
        const float cp = engine->cyclePos();
        const bool wrapped = cp + 0.5f < lastCycle;
        lastCycle = cp;
        const int sel = chanceSelected();
        if (sel != chanceSel || (wrapped && sel > 0))
        {
            const int was = chancePlay;
            const bool moved = sel != chanceSel;
            chanceSel = sel, chancePlay = chanceRoll(sel);
            selNow.store(sel, std::memory_order_relaxed), slotNow.store(chancePlay, std::memory_order_relaxed);
            if (moved || chancePlay != was)
                dirty.store(true, std::memory_order_relaxed);
        }
    }
    // while an option plays, the sound around the pattern moves too (and comes back when it stops)
    void chanceMood(Params &P) const
    {
        switch (chancePlay)
        {
        case 1: // Sleet: short freezes catch at the end of bars
            P.freezeRand = true, P.freezeChance = std::max(P.freezeChance, 0.3f), P.freezeLens = 8, P.freezeHold = 0;
            break;
        case 2: // Ice: LFO 1 goes wonky (an odd rate, a jumpier shape) and wobbles the tuning; notes slide
            P.lfoRate[0] *= (chanceSeedBit ? 1.5f : 1.f / 1.5f), P.lfoShape[0] = chanceSeedBit ? 7 : 9;
            if (P.lfoTgt[0] <= 0)
                P.lfoTgt[0] = TgtFine, P.lfoAmt[0] = 0.25f;
            P.glideMs = std::max(P.glideMs, 140.f);
            break;
        case 4: // Snow: a blanket: darker, more room, a little more feedback, the droplets slower
            P.highCut = std::max(500.f, P.highCut * 0.4f), P.room = std::min(1.f, P.room + 0.3f), P.feedback = std::min(0.95f, P.feedback + 0.1f);
            P.swayRate = std::max(0.f, P.swayRate - 0.2f);
            break;
        default: break; // Hail lives in its taps (their drive, bits, ratchets)
        }
    }
    std::atomic<bool> chanceSeedBit{true}; // written when a preset loads (main thread), read by Ice (audio)
    void stepWeatherDrift(double beats, double secs) // audio thread, each block
    {
        songBeats = beats;
        if (step(idWDrift) != 1)
        {
            weatherDrift = 0, weatherDriftStep = -1;
            return;
        }
        static constexpr double every[4] = {4, 16, 32, 64};
        const double span = every[std::clamp(step(idWDriftRate), 0, 3)];
        const long k = (long)std::floor(beats / span);
        if (k != weatherDriftStep)
        {
            weatherDriftStep = k;
            uint32_t x = (uint32_t)k * 2654435761u + 0x9e37u;
            x ^= x >> 13, x *= 0x5bd1e995u, x ^= x >> 15;
            weatherDriftTarget = (double)(x & 0xffff) / 32767.5 - 1.0;
        }
        const double glideS = std::max(0.2, span * 60.0 / std::max(20.0, engine->bpmNow()) * 0.5);
        weatherDrift += (weatherDriftTarget - weatherDrift) * std::min(1.0, secs / glideS);
        dirty.store(true, std::memory_order_relaxed);
    }

    void push(uint16_t type, clap_id id, double v)
    {
        Ring &r = tAudioSide ? qAudio : qMain;
        size_t h = r.head.load(std::memory_order_relaxed), n = (h + 1) % Ring::size;
        if (n == r.tail.load(std::memory_order_acquire))
            return;
        r.q[h] = {type, id, v};
        r.head.store(n, std::memory_order_release);
    }
    void sendGuiEvents(const clap_output_events_t *out)
    {
        drain(qMain, out);
        drain(qAudio, out);
    }
    static void drain(Ring &r, const clap_output_events_t *out)
    {
        size_t t = r.tail.load(std::memory_order_relaxed);
        while (t != r.head.load(std::memory_order_acquire))
        {
            const auto &e = r.q[t];
            if (out)
            {
                if (e.type == 0)
                {
                    clap_event_param_value_t ev{};
                    ev.header = {sizeof(ev), 0, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_PARAM_VALUE, 0};
                    ev.param_id = e.id, ev.note_id = -1, ev.port_index = -1, ev.channel = -1, ev.key = -1, ev.value = e.value;
                    out->try_push(out, &ev.header);
                }
                else
                {
                    clap_event_param_gesture_t ev{};
                    ev.header = {sizeof(ev), 0, CLAP_CORE_EVENT_SPACE_ID, (uint16_t)(e.type == 1 ? CLAP_EVENT_PARAM_GESTURE_BEGIN : CLAP_EVENT_PARAM_GESTURE_END), 0};
                    ev.param_id = e.id;
                    out->try_push(out, &ev.header);
                }
            }
            t = (t + 1) % Ring::size;
        }
        r.tail.store(t, std::memory_order_release);
    }
    // MIDI Learn writes a parameter as a 0..1 position
    float pos01(int i) const
    {
        const auto &d = paramDefs()[(size_t)i];
        const double v = value[(size_t)i].load(std::memory_order_relaxed);
        if (isLog(d.kind) && d.min > 0)
            return (float)(std::log(v / d.min) / std::log(d.max / d.min));
        return (float)((v - d.min) / (d.max - d.min));
    }
    void setFromMidi(int i, float p)
    {
        const auto &d = paramDefs()[(size_t)i];
        double v = isLog(d.kind) && d.min > 0 ? d.min * std::pow(d.max / d.min, (double)p) : d.min + (double)p * (d.max - d.min);
        if (isStepped(d.kind))
            v = std::round(v);
        value[(size_t)i].store((float)v, std::memory_order_relaxed);
        dirty.store(true, std::memory_order_relaxed);
        push(0, d.id, v);
    }
    void noteOn(int key, float vel, double atSec)
    {
        midiVelocity = vel, noteSeen = true;
        midiTransposeNote = key;
        dirty.store(true, std::memory_order_relaxed);
        const int st = recState.load(std::memory_order_acquire);
        if (st == 1) // the first note starts the clock
        {
            recN.store(0, std::memory_order_relaxed);
            recClock = -atSec;
            recState.store(2, std::memory_order_release);
        }
        else if (st == 2)
        {
            const int n = recN.load(std::memory_order_relaxed);
            int want = tapCounts[std::clamp((int)std::lround(val(idTapCount)), 0, numTapCounts - 1)];
            if (want == 0) // as the pattern being recorded into
                want = std::max(1, patN[(size_t)std::clamp((int)std::lround(val(idPattern)), 0, kSlots - 1)].load(std::memory_order_relaxed));
            if (n < want && n < recMax)
            {
                rec[n] = {recClock + atSec, key, vel};
                recN.store(n + 1, std::memory_order_release);
                sinceLast = 0;
                if (n + 1 >= want)
                    finishRecording();
            }
        }
    }
    void finishRecording()
    {
        recState.store(recN.load() > 0 ? 3 : 0, std::memory_order_release);
        if (host && host->request_callback)
            host->request_callback(host); // the main thread builds the pattern (on_main_thread)
    }
    void handleMidi(const uint8_t *m, double atSec)
    {
        const uint8_t s = m[0] & 0xf0;
        if (s == 0x90 && m[2] > 0)
            noteOn(m[1], (float)m[2] / 127.f, atSec);
        else if (s == 0xb0)
        {
            if (m[1] == 1)
                modWheel = (float)m[2] / 127.f, dirty.store(true, std::memory_order_relaxed);
            learn.feed(m, [this](int i) { return pos01(i); }, [this](int i, float p) { setFromMidi(i, p); });
        }
    }
    void handleEvent(const clap_event_header_t *h, double atSec)
    {
        if (h->space_id != CLAP_CORE_EVENT_SPACE_ID)
            return;
        if (h->type == CLAP_EVENT_PARAM_VALUE)
        {
            auto *e = (const clap_event_param_value_t *)h;
            const int i = indexOf(e->param_id);
            if (i < 0)
                return;
            const auto &d = paramDefs()[(size_t)i];
            value[(size_t)i].store((float)storedValue(d, e->value), std::memory_order_relaxed);
            if (snapOvOn && snapCur >= 0)
                snapHold(i);
            dirty.store(true, std::memory_order_relaxed);
            learn.unpick(i);
        }
        else if (h->type == CLAP_EVENT_PARAM_MOD)
        {
            auto *e = (const clap_event_param_mod_t *)h;
            const int i = indexOf(e->param_id);
            if (i < 0 || e->note_id >= 0)
                return;
            mod[(size_t)i] = (float)e->amount;
            dirty.store(true, std::memory_order_relaxed);
        }
        else if (h->type == CLAP_EVENT_MIDI)
            handleMidi(((const clap_event_midi_t *)h)->data, atSec);
        else if (h->type == CLAP_EVENT_NOTE_ON)
        {
            auto *e = (const clap_event_note_t *)h;
            noteOn(std::clamp<int>(e->key, 0, 127), (float)std::clamp(e->velocity, 0.0, 1.0), atSec);
        }
    }
    // main thread: a finished MIDI recording (or the tap pad) becomes the playing slot's pattern
    void takeRecording()
    {
        if (recState.load(std::memory_order_acquire) != 3)
            return;
        const int n = recN.load(std::memory_order_acquire);
        std::vector<std::array<double, 3>> taps; // seconds, semitones, level
        for (int i = 0; i < n; ++i)
            taps.push_back({rec[i].sec, (double)(rec[i].note - (int)std::lround(val(idMidiRoot))), std::sqrt((double)rec[i].vel)});
        recState.store(0, std::memory_order_release);
        setValue(idMidiRec, 0, true);
        makePattern(taps);
    }
    // taps (seconds after the start, semitones, level) as a pattern in the playing slot, at the tempo now
    void makePattern(const std::vector<std::array<double, 3>> &taps)
    {
        if (taps.empty())
            return;
        const double speed = speedFactor[std::clamp((int)std::lround(val(idSpeed)), 0, numSpeeds - 1)];
        const double beatSec = 60.0 / std::clamp(engine->bpmNow(), 20.0, 400.0) / speed;
        const double qs = quantSteps[std::clamp((int)std::lround(val(idRecQuant)), 0, numQuants - 1)];
        const int slot = std::clamp((int)std::lround(val(idPattern)), 0, kSlots - 1);
        PatternData p;
        p.grid = qs == 3 || qs == 6 ? (float)qs : 4.f;
        float last = 0;
        for (const auto &t : taps)
        {
            if (p.n >= kTaps)
                break;
            double b = std::max(0.02, t[0] / beatSec);
            if (qs > 0)
                b = std::max(1.0 / qs, std::round(b * qs) / qs);
            TapData d;
            d.beats = (float)b, d.semi = (float)std::clamp(t[1], -24.0, 24.0), d.level = (float)std::clamp(t[2], 0.05, 1.0);
            d.pan = (p.n % 2) ? 0.68f : 0.32f;
            p.tap[(size_t)p.n++] = d;
            last = std::max(last, d.beats);
        }
        // the cycle ends on the last tap, rounded up to the grid
        p.lengthBeats = std::max(0.25f, std::ceil(last * (float)p.grid - 1e-3f) / (float)p.grid);
        pats[(size_t)slot] = p;
        publishPattern(slot);
        markDirty();
    }

    void guiNeedsInit();
    void markDirty()
    {
        if (hostState && hostState->mark_dirty)
            hostState->mark_dirty(host);
    }
    GuiBridge *ensureBridge();
    void deleteBridge();
};
Plugin *self(const clap_plugin_t *p) { return (Plugin *)p->plugin_data; }

// ----- patterns as text (state, presets and the window all use the same form)
// "P <slot> <length beats> <grid> <n>" then one "T <slot> <i> <14 fields>" per tap
// 14 fields (PATTER 1), then (PATTER 2) height, distance, (PATTER 3) behind, and the locks: their count, then "index value" pairs
static std::string tapFields(const TapData &t)
{
    char b[256];
    std::snprintf(b, sizeof b, "%d %.6g %.4g %.4g %.4g %d %.4g %.4g %d %.6g %.4g %.4g %.4g %d %.4g %.4g", t.on ? 1 : 0, (double)t.beats, (double)t.nudge, (double)t.semi,
                  (double)t.cents, t.mode, (double)t.level, (double)t.pan, t.filt, (double)t.cutoff, (double)t.reso, (double)t.length, (double)t.chance, t.cond,
                  (double)t.height, (double)t.distance);
    std::string s = b;
    s += t.rear ? " 1" : " 0";
    int nl = 0;
    for (int k = 0; k < numLocks; ++k)
        nl += t.locked(k);
    s += " " + std::to_string(nl);
    for (int k = 0; k < numLocks; ++k)
        if (t.locked(k))
        {
            std::snprintf(b, sizeof b, " %d %.6g", k, (double)t.lockVal[k]);
            s += b;
        }
    std::snprintf(b, sizeof b, " %d %d %.4g %d", t.ratchet, t.rShape, (double)t.rFade, t.chroma ? 1 : 0); // v4: ratchets, by semitone
    s += b;
    std::snprintf(b, sizeof b, " %.4g %.4g %d %.4g %.4g", (double)t.angle, (double)t.width, t.move, (double)t.mSpeed, (double)t.mRange); // v6: Space
    return s + b;
}
// extended: the PATTER 2 fields follow (the window always sends them; a PATTER 1 state line has none);
// v3: and Behind, after Distance (PATTER 3 and the window)
// v4: then the ratchets (count, shape, fade)
// v6: then Space (angle, width, move, speed, range)
static bool parseTap(std::istream &is, TapData &t, bool extended = true, bool v3 = true, bool v4 = true, bool v6 = true)
{
    int on = 1;
    if (!(is >> on >> t.beats >> t.nudge >> t.semi >> t.cents >> t.mode >> t.level >> t.pan >> t.filt >> t.cutoff >> t.reso >> t.length >> t.chance >> t.cond))
        return false;
    t.height = 0, t.distance = 0, t.lockMask = 0, t.rear = false;
    int nl = 0, rear = 0;
    if (extended && (is >> t.height >> t.distance) && (!v3 || (is >> rear)) && (is >> nl))
    {
        t.rear = rear != 0;
        t.height = std::clamp(std::isfinite(t.height) ? t.height : 0.f, -1.f, 1.f), t.distance = std::clamp(std::isfinite(t.distance) ? t.distance : 0.f, 0.f, 1.f);
        for (int q = 0; q < std::clamp(nl, 0, (int)numLocks); ++q)
        {
            int k = -1;
            float v = 0;
            if (!(is >> k >> v))
                break;
            if (k >= 0 && k < numLocks && std::isfinite(v))
            {
                const auto &pd = paramDefs()[(size_t)paramIndex().at(lockParam[k])];
                t.lockMask |= 1u << k, t.lockVal[k] = (float)std::clamp((double)v, pd.min, pd.max);
            }
        }
        t.ratchet = 1, t.rShape = 0, t.rFade = 0.3f, t.chroma = false;
        int chroma = 0;
        if (v4 && (is >> t.ratchet >> t.rShape >> t.rFade >> chroma))
            t.ratchet = std::clamp(t.ratchet, 1, 8), t.rShape = std::clamp(t.rShape, 0, 2), t.rFade = std::clamp(std::isfinite(t.rFade) ? t.rFade : 0.3f, 0.f, 1.f), t.chroma = chroma != 0;
        // Space: before v6 a tap's direction came from its pan (and Behind)
        t.angle = (t.pan - 0.5f) * 180.f, t.width = 0, t.move = 0, t.mSpeed = 0.3f, t.mRange = 0.5f;
        if (t.rear)
            t.angle = (t.angle >= 0.f ? 180.f : -180.f) - t.angle;
        float an = 0, wd = 0, ms = 0.3f, mr = 0.5f;
        int mv = 0;
        if (v6 && (is >> an >> wd >> mv >> ms >> mr))
            t.angle = std::isfinite(an) ? std::clamp(an, -180.f, 180.f) : 0.f, t.width = std::clamp(std::isfinite(wd) ? wd : 0.f, 0.f, 1.f), t.move = std::clamp(mv, 0, 4),
            t.mSpeed = std::clamp(std::isfinite(ms) ? ms : 0.3f, 0.f, 1.f), t.mRange = std::clamp(std::isfinite(mr) ? mr : 0.5f, 0.f, 1.f);
    }
    t.on = on != 0;
    t.beats = std::clamp(std::isfinite(t.beats) ? t.beats : 0.5f, 0.01f, 64.f), t.nudge = std::clamp(t.nudge, -0.5f, 0.5f);
    t.semi = std::clamp(t.semi, -24.f, 24.f), t.cents = std::clamp(t.cents, -50.f, 50.f), t.mode = std::clamp(t.mode, 0, 2);
    t.level = std::clamp(t.level, 0.f, 1.f), t.pan = std::clamp(t.pan, 0.f, 1.f), t.filt = std::clamp(t.filt, 0, 3);
    t.cutoff = std::clamp(t.cutoff, 20.f, 20000.f), t.reso = std::clamp(t.reso, 0.f, 1.f), t.length = std::clamp(t.length, 0.02f, 1.f);
    t.chance = std::clamp(t.chance, 0.f, 1.f), t.cond = std::clamp(t.cond, 0, (int)condList().size() - 1);
    return true;
}
static std::string patternText(int slot, const PatternData &p)
{
    char b[96];
    std::snprintf(b, sizeof b, "P %d %.6g %.6g %d\n", slot, (double)p.lengthBeats, (double)p.grid, p.n);
    std::string s = b;
    for (int i = 0; i < p.n; ++i)
        s += "T " + std::to_string(slot) + " " + std::to_string(i) + " " + tapFields(p.tap[(size_t)i]) + "\n";
    return s;
}

// ----- state: plain text, so old projects keep loading
static std::string stateText(Plugin *pl, bool withView)
{
    std::string s = "PATTER " + std::to_string(stateVersion) + "\n";
    const auto &d = paramDefs();
    char b[64];
    for (size_t i = 0; i < d.size(); ++i)
    {
        if (d[i].id == idClear || d[i].id == idMidiRec)
            continue; // momentary
        std::snprintf(b, sizeof b, "%u %.9g\n", (unsigned)d[i].id, (double)pl->value[i].load(std::memory_order_relaxed));
        s += b;
    }
    for (int k = 0; k < kSlots; ++k)
        s += patternText(k, pl->pats[(size_t)k]);
    for (int k = 0; k < Plugin::numSnaps; ++k) // the snapshots' own patterns (PATTER 3)
        if (pl->snapValid[k].load() && pl->snapHasPat[k].load())
            s += patternText(kSlots + k, pl->pats[(size_t)(kSlots + k)]);
    // the snapshots: "SN <1-8> <id>:<value> ..."
    for (int k = 0; k < Plugin::numSnaps; ++k)
        if (pl->snapValid[k].load())
        {
            s += "SN " + std::to_string(k + 1);
            const auto &ids = Plugin::snapIds();
            for (size_t i = 0; i < ids.size(); ++i)
            {
                std::snprintf(b, sizeof b, " %u:%.9g", (unsigned)ids[i], (double)pl->snapVal[(size_t)k * Plugin::snapN() + i].load());
                s += b;
            }
            s += "\n";
        }
    for (int k = 0; k < numLfos; ++k) // v0.4.1: the drawn LFO curves
        s += "C " + std::to_string(k) + " " + pl->curveText(k) + "\n";
    if (withView)
    {
        if (!pl->presetName.empty())
            s += "N " + pl->presetName + "\n";
        s += "W " + std::to_string(pl->guiW) + " " + std::to_string(pl->guiH) + "\n";
        s += "O " + std::to_string(pl->optFlats) + " " + std::to_string(pl->optSkin) + " " + std::to_string(pl->optMode) + "\n";
        s += "MM\n" + pl->learn.save([](int i) { return paramDefs()[(size_t)i].id; });
    }
    return s;
}
// migration: each state version's changes, applied in order to anything older
static void migrateState(Plugin *, int from)
{
    // PATTER 1 -> 2: taps gained Space (height, distance) and parameter locks. A PATTER 1 tap line has neither, and
    // reads with height 0, distance 0 and no locks (the sound it had); the new parameters take their defaults, which
    // leave the sound as it was (no filter, no drive, no grit, Space off, Sway's new settings unused while Sway is 0).
    if (from < 2)
    {
    }
    // PATTER 2 -> 3: snapshots kept only knobs (the snapshot after loadStateText takes the pattern its Pattern knob
    // named, below); taps gained Behind (off: as before). The new settings' defaults leave the sound as it was.
    // PATTER 3 -> 4: taps gained ratchets (1: none); "16-bit Memory" became Clarity Bits (0 Clean and 1 16-bit as
    // before, 2 is 12-bit); every new v0.4 setting's default leaves the sound as it was.
}
// v0.4.1 (PATTER 5): the LFO shapes gained Drawn (0) and Gullay's shapes; the raindrop mod sources went; Droplet is
// Sway-like (Smooth, nothing shared). Done on the loaded values (a fresh state's defaults are already right).
static void legacyDroplets(Plugin *pl);
static bool stateHas(const std::string &s, clap_id id);
extern std::string loadingText;
static void migrateValues(Plugin *pl, int from)
{
    if (from < 10) // before v0.4.6 the taps' own filters stayed as made (keep older projects sounding the same)
        if (const int i = pl->indexOf(idTapFilt); i >= 0 && !stateHas(loadingText, idTapFilt))
            pl->value[(size_t)i].store(0.f, std::memory_order_relaxed);
    if (from < 7) // before v0.4.3 the first five droplets were Time, Pitch, Pan, Level, Tone unless the state said otherwise
        legacyDroplets(pl);
    if (from >= 5)
        return;
    auto setv = [&](clap_id id, float v) { if (const int i = pl->indexOf(id); i >= 0) pl->value[(size_t)i].store(v, std::memory_order_relaxed); };
    auto getv = [&](clap_id id) { const int i = pl->indexOf(id); return i >= 0 ? pl->value[(size_t)i].load(std::memory_order_relaxed) : 0.f; };
    static const int shapeMap[5] = {1, 2, 3, 4, 1}; // Sine, Triangle, Saw (Ramp), Square, Drift (Sine)
    for (int k = 0; k < 2; ++k)
        setv(lfoBase(k) + 1, (float)shapeMap[std::clamp((int)std::lround(getv(lfoBase(k) + 1)), 0, 4)]);
    for (int k = 0; k < 8; ++k)
        if (std::lround(getv(modBase(k))) >= 7)
            setv(modBase(k), 0);
    setv(idDropPerTap, 0), setv(idDropGravity, 0);
}
// Droplets 1-5 as they were before v0.4.3 (Time, Pitch, Pan, Level, Tone at 60/30/30/20/20 %), for a state saved
// before targets existed (PATTER <5) or with the old defaults (PATTER 5-6 saved them all, so only fill what is unset)
static bool stateHas(const std::string &s, clap_id id) { char b[24]; std::snprintf(b, sizeof b, "\n%u ", (unsigned)id); return s.find(b) != std::string::npos; }
std::string loadingText;
static void legacyDroplets(Plugin *pl)
{
    static const float amt[5] = {0.6f, 0.3f, 0.3f, 0.2f, 0.2f};
    for (int k = 0; k < 5; ++k)
    {
        if (const int i = pl->indexOf((clap_id)(idDropTgt0 + k)); i >= 0 && !stateHas(loadingText, (clap_id)(idDropTgt0 + k)))
            pl->value[(size_t)i].store((float)(k + 1), std::memory_order_relaxed);
        if (const int i = pl->indexOf(dropAmtId(k)); i >= 0 && !stateHas(loadingText, dropAmtId(k)))
            pl->value[(size_t)i].store(amt[k], std::memory_order_relaxed);
    }
}
static bool loadStateText(Plugin *pl, const std::string &s, bool params = true)
{
    if (s.rfind("PATTER ", 0) != 0)
        return false;
    const int ver = std::atoi(s.c_str() + 7);
    const auto &d = paramDefs();
    if (params)
        for (size_t i = 0; i < d.size(); ++i) // anything the state does not mention goes back to its starting value
            pl->value[i].store((float)d[i].def, std::memory_order_relaxed);
    pl->defaultPatterns();
    for (auto &c : pl->curves)
        c = Plugin::defaultCurve();
    for (int k = 0; k < Plugin::numSnaps; ++k) // a state brings its own snapshots (or none)
        pl->snapValid[k].store(false), pl->snapHasPat[k].store(false);
    bool snapPatRead[Plugin::numSnaps]{};
    pl->snapLoaded.store(-1);
    std::vector<std::string> snapLines; // read once the knobs are in (a missing entry takes the knob's value)
    std::istringstream all(s);
    std::string line;
    std::getline(all, line);
    while (std::getline(all, line))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line == "MM")
            pl->learn.clear();
        else if (line.rfind("M ", 0) == 0)
            pl->learn.loadLine(line.c_str() + 2, [](unsigned id) { auto it = paramIndex().find((clap_id)id); return it == paramIndex().end() ? -1 : it->second; });
        else if (line.rfind("P ", 0) == 0)
        {
            std::istringstream is(line.substr(2));
            int slot = 0, n = 0;
            float len = 4, grid = 4;
            if (is >> slot >> len >> grid >> n && slot >= 0 && slot < kAllSlots)
            {
                PatternData p;
                p.lengthBeats = std::clamp(std::isfinite(len) ? len : 4.f, 0.25f, 64.f), p.grid = std::clamp(std::isfinite(grid) ? grid : 4.f, 0.5f, 16.f), p.n = std::clamp(n, 0, kTaps);
                pl->pats[(size_t)slot] = p;
                if (slot >= kSlots)
                    snapPatRead[slot - kSlots] = true;
            }
        }
        else if (line.rfind("T ", 0) == 0)
        {
            std::istringstream is(line.substr(2));
            int slot = 0, i = 0;
            TapData t;
            if (is >> slot >> i && slot >= 0 && slot < kAllSlots && i >= 0 && i < pl->pats[(size_t)slot].n && parseTap(is, t, ver >= 2, ver >= 3, ver >= 4, ver >= 6))
                pl->pats[(size_t)slot].tap[(size_t)i] = t;
        }
        else if (line.rfind("SN ", 0) == 0)
            snapLines.push_back(line);
        else if (line.rfind("N ", 0) == 0)
            pl->presetName = line.substr(2, 80);
        else if (line.rfind("C ", 0) == 0)
        {
            std::istringstream is(line.substr(2));
            int k = -1;
            if (is >> k && k >= 0 && k < numLfos)
                Plugin::parseCurve(is, pl->curves[k]);
        }
        else if (line.rfind("O ", 0) == 0)
        {
            int f = 0, k = 0, m = 0;
            if (std::sscanf(line.c_str() + 2, "%d %d %d", &f, &k, &m) == 3)
                pl->optFlats = std::clamp(f, 0, 1), pl->optSkin = std::clamp(k, 0, 5), pl->optMode = std::clamp(m, 0, 2);
        }
        else if (line.rfind("W ", 0) == 0)
        {
            unsigned w = 0, h = 0;
            if (std::sscanf(line.c_str() + 2, "%u %u", &w, &h) == 2 && w >= 590 && w <= 3600 && h >= 400 && h <= 2400)
                pl->guiW = w, pl->guiH = h;
        }
        else if (params)
        {
            unsigned id = 0;
            double v = 0;
            if (std::sscanf(line.c_str(), "%u %lf", &id, &v) == 2 && std::isfinite(v))
            {
                const int i = pl->indexOf((clap_id)id);
                if (i >= 0)
                    pl->value[(size_t)i].store((float)storedValue(d[(size_t)i], v), std::memory_order_relaxed);
            }
        }
    }
    migrateState(pl, ver);
    pl->publishCurves();
    if (params)
        loadingText = s, migrateValues(pl, ver), loadingText.clear();
    for (const auto &line : snapLines)
    {
        std::istringstream is(line.substr(3));
        int k = 0;
        is >> k;
        if (k < 1 || k > Plugin::numSnaps)
            continue;
        const auto &ids = Plugin::snapIds();
        for (size_t i = 0; i < ids.size(); ++i)
            pl->snapVal[(size_t)(k - 1) * Plugin::snapN() + i].store(pl->baseOf(pl->snapIdx[i]));
        std::string tok;
        while (is >> tok)
        {
            unsigned id = 0;
            double v = 0;
            if (std::sscanf(tok.c_str(), "%u:%lf", &id, &v) == 2 && std::isfinite(v))
                for (size_t i = 0; i < ids.size(); ++i)
                    if (ids[i] == id)
                    {
                        const auto &pd = d[(size_t)pl->snapIdx[i]];
                        pl->snapVal[(size_t)(k - 1) * Plugin::snapN() + i].store((float)std::clamp(v, pd.min, pd.max));
                    }
        }
        pl->snapValid[k - 1].store(true);
        // its own pattern: the state's (PATTER 3), else (older) the slot its Pattern knob named, as it played then
        if (!snapPatRead[k - 1])
        {
            int slot = 0;
            for (size_t i = 0; i < ids.size(); ++i)
                if (ids[i] == idPattern)
                    slot = std::clamp((int)std::lround(pl->snapVal[(size_t)(k - 1) * Plugin::snapN() + i].load()), 0, kSlots - 1);
            pl->pats[(size_t)(kSlots + k - 1)] = pl->pats[(size_t)slot];
        }
        pl->snapHasPat[k - 1].store(true);
    }
    pl->publishPatterns();
    pl->dirty.store(true, std::memory_order_relaxed);
    pl->guiNeedsInit();
    return true;
}
bool stateSave(const clap_plugin_t *p, const clap_ostream_t *stream)
{
    const std::string s = stateText(self(p), true);
    size_t done = 0;
    while (done < s.size())
    {
        const int64_t w = stream->write(stream, s.data() + done, s.size() - done);
        if (w <= 0)
            return false;
        done += (size_t)w;
    }
    return true;
}
bool stateLoad(const clap_plugin_t *p, const clap_istream_t *stream)
{
    std::string s;
    char b[4096];
    for (;;)
    {
        const int64_t r = stream->read(stream, b, sizeof b);
        if (r < 0)
            return false;
        if (r == 0)
            break;
        s.append(b, (size_t)r);
        if (s.size() > (1u << 21))
            return false;
    }
    auto *pl = self(p);
    if (!loadStateText(pl, s))
        return false;
    // v0.4.9: the host re-reads every value. Without this a VST3 host (through clap-wrapper) kept showing the values from
    // before the load, and sent them back on the next automation or parameter-list touch, undoing the project's settings.
    if (pl->hostParams && pl->hostParams->rescan)
        pl->hostParams->rescan(pl->host, CLAP_PARAM_RESCAN_VALUES | CLAP_PARAM_RESCAN_TEXT);
    return true;
}
const clap_plugin_state_t extState = {stateSave, stateLoad};


// ----- the factory presets: five plain delays, then one for each of Patter's own ideas
struct FactoryPreset
{
    const char *name, *group, *about;
};
static const FactoryPreset factoryPresetList[] = {
    {"Quarter Echo", "Simple delays", "one clean 1/4 repeat, 35 % feedback"},
    {"Dotted Eighth", "Simple delays", "the classic 3/16 bounce"},
    {"Ping Pong", "Simple delays", "1/8 taps alternating left and right"},
    {"Slapback", "Simple delays", "one short 90 ms tap, no feedback"},
    {"Warm Tape Echo", "Simple delays", "1/4 with Tape on, darker each repeat"},
    {"Rain on the Pane", "Features", "Droplet: every drop slides its tap's pitch and time"},
    {"Dorian Steps", "Features", "Crisp pitch: a rising D Dorian melody"},
    {"Glass Choir", "Features", "Smooth pitch: soft fifths and octaves, formants kept"},
    {"Climbing Stairs", "Features", "Climb feedback: each pass a step higher"},
    {"Around Your Head", "Features", "3D Space with Orbit and Room (headphones)"},
    {"Locked Steps", "Features", "parameter locks: a different filter per tap"},
    {"Broken Radio", "Features", "Grit and Rate on the loop, Fold drive"},
    {"Maybe Rain", "Features", "chance and conditions: a pattern that never repeats"},
    {"Morphing Weather", "Features", "two patterns, and the snapshot sequencer between them"},
    {"Vowel Drops", "Features", "Z-Plane on each tap, Droplet Slide on its Morph"},
    {"Ringing Gutters", "Features", "the Resonator: each echo rings at its own note"},
    {"Frozen Puddle", "Features", "Spectral: harmonized, smeared and held"},
};
static constexpr int numFactoryPresets = (int)(sizeof factoryPresetList / sizeof factoryPresetList[0]);
static int filterModelNamed(const char *n)
{
    const auto &c = filterCatalogue();
    for (size_t i = 0; i < c.size(); ++i)
        if (c[i].name == n)
            return (int)i;
    return 0;
}
// ----- v0.4.5: Chance of. Slot 1 is the preset as made; slots 2-5 are its four options, each working on its own
// part of the sound: Sleet (pellet pairs on the grid, each tap its own filter in a zig-zag), Ice (skids and slips;
// its LFO goes wonky while it plays), Hail (bouncing ratchets, short hard hits, off-beat fills, each tap's drive
// and bits), Snow (thinner, an octave down, soft and long, far and above). The seed is the preset's name, so a
// preset always gives the same four; "forecast new" rolls another. The length stays the preset's.
static constexpr int kChance = 5;
static uint32_t fcHash(const std::string &s) { uint32_t h = 2166136261u; for (unsigned char c : s) h = (h ^ c) * 16777619u; return h ? h : 1u; }
struct FcRng
{
    uint32_t s;
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float u() { return (float)(next() >> 8) / 16777216.f; }
    int i(int n) { return n <= 1 ? 0 : (int)(next() % (uint32_t)n); }
};
static std::vector<int> fcEuclid(int k, int n, int rot)
{
    std::vector<int> v;
    for (int i = 0; i < n; ++i)
        if (((i * k) % n) < k)
            v.push_back(((i + rot) % n + n) % n);
    std::sort(v.begin(), v.end());
    return v;
}
static void makeChance(const PatternData &base, uint32_t seed, int scale, PatternData out[4])
{
    FcRng r{seed * 2654435761u + 12345u};
    for (int k = 0; k < 4; ++k)
        out[k] = base;
    std::vector<TapData> src;
    for (int i = 0; i < base.n; ++i)
        src.push_back(base.tap[(size_t)i]);
    if (src.empty())
        return;
    std::sort(src.begin(), src.end(), [](const TapData &a, const TapData &b) { return a.beats < b.beats; });
    const float grid = std::max(0.5f, base.grid), len = std::max(0.25f, base.lengthBeats), step = 1.f / grid;
    const int N = std::clamp((int)std::lround(len * grid), 1, 128), k = (int)src.size();
    auto snapSt = [&](float st, const TapData &t) { st = std::clamp(st, -24.f, 24.f); return (scale > 0 && !t.chroma) ? snapToScale(std::round(st), scale) : std::round(st); };
    auto onGrid = [&](float b) { return std::clamp(std::round(b * grid) / grid, step, len); };
    auto put = [](PatternData &p, std::vector<TapData> v) {
        std::sort(v.begin(), v.end(), [](const TapData &a, const TapData &b) { return a.beats < b.beats; });
        p.n = std::min((int)v.size(), kTaps);
        for (int i = 0; i < p.n; ++i)
            p.tap[(size_t)i] = v[(size_t)i];
    };
    // Sleet: pellet pairs, stiff on the grid; each tap its own filter, cutoffs walking down then up (golden ratio)
    {
        std::vector<TapData> v;
        const float c0 = 600.f + 1800.f * r.u();
        for (int i = 0; i < k; ++i)
        {
            TapData t = src[(size_t)i];
            t.beats = onGrid(t.beats), t.nudge = 0;
            const float f = 0.5f + 0.45f * std::sin((float)i * 0.618f * 3.14159f * 1.3f);
            t.filt = (i & 1) ? FiltBand : FiltLow, t.cutoff = std::clamp(c0 * std::exp2(3.f * (f - 0.5f)), 150.f, 12000.f), t.reso = 0.35f;
            v.push_back(t);
            if (t.beats + step <= len + 1e-4f) // its pellet, a step later and quieter
            {
                TapData q = t;
                q.beats += step, q.level *= 0.55f, q.cutoff *= 0.8f, q.ratchet = 1;
                v.push_back(q);
            }
        }
        put(out[0], v);
    }
    // Ice: skids (each tap a little later than the last, then it snaps back), slips (a scale step), shorter
    {
        std::vector<TapData> v;
        for (int i = 0; i < k; ++i)
        {
            TapData t = src[(size_t)i];
            t.nudge = std::clamp(0.12f + 0.11f * (float)(i % 4), -0.5f, 0.5f);
            if (i % 3 == 2 || (k <= 2 && i == k - 1))
                t.semi = snapSt(t.semi + (r.u() < 0.5f ? -1.f : 1.f) * (scale > 0 ? 2.f : 1.f), t);
            t.length = std::min(t.length, 0.6f), t.mode = ModeCrisp;
            v.push_back(t);
        }
        if (k <= 2) // a sparse preset: a slipped copy between, so there is something to slide to
        {
            TapData t = src[0];
            t.beats = std::clamp(onGrid(src[0].beats * 0.5f + (k > 1 ? src[1].beats * 0.5f : len * 0.5f)), step, len);
            t.semi = snapSt(t.semi + 3.f, t), t.level *= 0.7f, t.nudge = 0.3f, t.length = 0.6f;
            v.push_back(t);
        }
        put(out[1], v);
    }
    // Hail: off-beat fills (Euclidean); two or three taps bounce (ratchets slowing down); the rest short and hard;
    // hard left and right; each tap's drive up, the loudest crushed
    {
        const int kk = std::min({kTaps, N, k + std::max(2, k / 2)});
        const auto steps = fcEuclid(kk, N, r.i(N));
        std::vector<TapData> v;
        for (int i = 0; i < (int)steps.size(); ++i)
        {
            TapData t = src[(size_t)i % src.size()];
            t.beats = std::max(step, (float)(steps[(size_t)i] + 1) * step), t.nudge = 0;
            t.length = 0.25f, t.level = i < k ? 1.f : 0.65f, t.pan = (i & 1) ? 0.92f : 0.08f, t.angle = (i & 1) ? 70.f : -70.f, t.distance = 0;
            t.lockMask |= 1u << LkDrive, t.lockVal[LkDrive] = 0.3f + 0.3f * r.u();
            v.push_back(t);
        }
        for (int c = 0, n = std::min(3, (int)v.size()); c < n; ++c)
        {
            TapData &t = v[(size_t)r.i((int)v.size())];
            t.ratchet = 3 + r.i(2), t.rShape = 2, t.rFade = 0.25f;
        }
        for (int c = 0; c < std::min(2, (int)v.size()); ++c) // the loudest: crushed a little
        {
            TapData &t = v[(size_t)c];
            t.lockMask |= (1u << LkBits) | (1u << LkGritMix), t.lockVal[LkBits] = 9.f, t.lockVal[LkGritMix] = 0.5f;
        }
        put(out[2], v);
    }
    // Snow: thinner (every other tap), the lowest an octave down, Smooth and long, quieter, far and above
    {
        std::vector<TapData> v;
        int lo = 0;
        for (int i = 0; i < k; ++i)
            if (src[(size_t)i].semi < src[(size_t)lo].semi)
                lo = i;
        for (int i = 0; i < k; ++i)
        {
            if (k > 1 && i % 2 == 1 && i != lo)
                continue;
            TapData t = src[(size_t)i];
            if (i == lo)
                t.semi = std::max(-24.f, t.semi - 12.f);
            t.mode = ModeSmooth, t.length = 1.f, t.level *= 0.7f, t.distance = std::max(t.distance, 0.75f), t.height = 0.5f, t.nudge = 0;
            v.push_back(t);
        }
        put(out[3], v);
    }
}
// fills Chance of's empty options (or all four when forced) from the preset as made (slot 1)
static void fillForecast(Plugin *pl, uint32_t seed, bool force)
{
    PatternData out[4];
    makeChance(pl->pats[0], seed, (int)std::lround(pl->val(idScale)), out);
    for (int k = 1; k < kChance; ++k)
        if (force || pl->pats[(size_t)k].n == 0)
            pl->pats[(size_t)k] = out[k - 1];
    pl->chanceSeedBit = (seed >> 3) & 1u;
    pl->publishPatterns();
}
static int numPatternPresets() { return (int)factoryPatterns().size(); }
static int numAllPresets() { return numFactoryPresets + numPatternPresets(); }
static const char *patternPresetGroup(const std::string &n) { return n.rfind("Tapo", 0) == 0 ? "Tapographic" : n.rfind("Juba", 0) == 0 ? "Juba" : "Rain patterns"; }
static void applyPatternPreset(Plugin *pl, int j)
{
    loadStateText(pl, "PATTER 10\n"); // Init's sound
    const auto &f = factoryPatterns()[(size_t)std::clamp(j, 0, numPatternPresets() - 1)];
    pl->pats[0] = f.data;
    pl->presetName = f.name;
    fillForecast(pl, fcHash(f.name), false);
    pl->publishPatterns();
    pl->dirty.store(true, std::memory_order_relaxed);
}
static void applyFactory(Plugin *pl, int which)
{
    if (which >= numFactoryPresets)
        return applyPatternPreset(pl, which - numFactoryPresets);
    loadStateText(pl, "PATTER 10\n"); // from Init
    legacyDroplets(pl); // the factory sounds were made with the old five droplets
    auto set = [&](clap_id id, double v) {
        if (const int i = pl->indexOf(id); i >= 0)
        {
            const auto &d = paramDefs()[(size_t)i];
            pl->value[(size_t)i].store((float)std::clamp(v, d.min, d.max), std::memory_order_relaxed);
        }
    };
    auto tap = [](float beats, float semi, float level, float pan) {
        TapData t;
        t.beats = beats, t.semi = semi, t.level = level, t.pan = pan;
        return t;
    };
    auto pattern = [&](int slot, float len, int grid, std::initializer_list<TapData> taps) {
        PatternData p;
        p.lengthBeats = len, p.grid = grid;
        for (const auto &t : taps)
            if (p.n < kTaps)
                p.tap[(size_t)p.n++] = t;
        pl->pats[(size_t)slot] = p;
    };
    switch (which)
    {
    case 0: // Quarter Echo
        pattern(0, 1, 4, {tap(1, 0, 0.85f, 0.5f)});
        set(idMix, 0.3), set(idFeedback, 0.35);
        break;
    case 1: // Dotted Eighth
        pattern(0, 0.75f, 4, {tap(0.75f, 0, 0.85f, 0.5f)});
        set(idMix, 0.3), set(idFeedback, 0.4), set(idHighCut, 9000);
        break;
    case 2: // Ping Pong
        pattern(0, 1, 4, {tap(0.5f, 0, 0.85f, 0.f), tap(1, 0, 0.8f, 1.f)});
        set(idMix, 0.32), set(idFeedback, 0.45), set(idSpread, 1);
        break;
    case 3: // Slapback
        pattern(0, 0.25f, 4, {tap(0.25f, 0, 0.9f, 0.5f)});
        set(idSync, 0), set(idFreeLen, 90), set(idMix, 0.35), set(idFeedback, 0);
        break;
    case 4: // Warm Tape Echo
        pattern(0, 1, 4, {tap(1, 0, 0.85f, 0.5f)});
        set(idMix, 0.33), set(idFeedback, 0.5), set(idTape, 1), set(idTapeDrive, 0.5), set(idHighCut, 5000), set(idLowCut, 150);
        break;
    case 5: // Rain on the Pane
        pl->pats[0] = factoryPatterns()[0].data;
        set(idSway, 0.7), set(idSwayTime, 0.6), set(idSwayPitch, 0.4), set(idSwayRate, 0.5), set(idMix, 0.4), set(idFeedback, 0.3);
        break;
    case 6: // Dorian Steps
    {
        const float st[8] = {0, 2, 3, 5, 7, 9, 10, 12};
        PatternData p;
        p.lengthBeats = 4, p.grid = 4, p.n = 8;
        for (int i = 0; i < 8; ++i)
            p.tap[(size_t)i] = tap(0.5f * (float)(i + 1), st[i], 0.85f - 0.05f * (float)i, (i & 1) ? 0.7f : 0.3f);
        pl->pats[0] = p;
        set(idScale, 3), set(idMidiRoot, 62), set(idMix, 0.4), set(idFeedback, 0.25);
        break;
    }
    case 7: // Glass Choir
    {
        PatternData p;
        p.lengthBeats = 8, p.grid = 2, p.n = 4;
        const float st[4] = {7, 12, 19, 24};
        for (int i = 0; i < 4; ++i)
            p.tap[(size_t)i] = tap(1.5f * (float)(i + 1), st[i], 0.7f - 0.08f * (float)i, i & 1 ? 0.75f : 0.25f), p.tap[(size_t)i].mode = ModeSmooth;
        pl->pats[0] = p;
        set(idFormant, 1), set(idMix, 0.4), set(idFeedback, 0.3), set(idHighCut, 9000);
        break;
    }
    case 8: // Climbing Stairs
        pattern(0, 1, 4, {tap(1, 5, 0.85f, 0.4f)});
        set(idClimb, 1), set(idFeedback, 0.62), set(idMix, 0.38), set(idHighCut, 8000);
        break;
    case 9: // Around Your Head
    {
        PatternData p;
        p.lengthBeats = 4, p.grid = 4, p.n = 6;
        for (int i = 0; i < 6; ++i)
        {
            p.tap[(size_t)i] = tap(0.5f + 0.5f * (float)i, (float)((i * 5) % 12), 0.75f, (float)i / 5.f);
            p.tap[(size_t)i].height = (i % 3 - 1) * 0.6f, p.tap[(size_t)i].distance = 0.15f * (float)i, p.tap[(size_t)i].rear = i >= 3;
        }
        pl->pats[0] = p;
        set(idSpaceOn, 1), set(idOrbit, 0.35), set(idRoom, 0.3), set(idMix, 0.45), set(idFeedback, 0.3);
        break;
    }
    case 10: // Locked Steps
    {
        PatternData p;
        p.lengthBeats = 4, p.grid = 4, p.n = 8;
        for (int i = 0; i < 8; ++i)
        {
            p.tap[(size_t)i] = tap(0.5f * (float)(i + 1), 0, 0.8f, (i & 1) ? 0.7f : 0.3f);
            p.tap[(size_t)i].lockMask = 1u << LkCutoff, p.tap[(size_t)i].lockVal[LkCutoff] = -12.f + 7.f * (float)((i * 3) % 8);
        }
        pl->pats[0] = p;
        set(idFModel, filterModelNamed("Vintage Ladder")), set(idFPlace, 0), set(idFReso, 0.55), set(idFCutoff, 24), set(idMix, 0.4), set(idFeedback, 0.3);
        break;
    }
    case 11: // Broken Radio
        pattern(0, 2, 4, {tap(0.75f, 0, 0.85f, 0.4f), tap(1.5f, 0, 0.7f, 0.6f)});
        set(idGritPlace, 0), set(idBits, 6), set(idGritRate, 8000), set(idGritMix, 0.8), set(idDriveType, 4), set(idDriveAmt, 0.4), set(idFeedback, 0.5), set(idMix, 0.4);
        break;
    case 12: // Maybe Rain
    {
        PatternData p;
        p.lengthBeats = 4, p.grid = 4, p.n = 10;
        for (int i = 0; i < 10; ++i)
        {
            p.tap[(size_t)i] = tap(0.375f * (float)(i + 1), (float)((i * 7) % 15 - 2), 0.75f, (float)((i * 3) % 10) / 9.f);
            p.tap[(size_t)i].chance = i % 3 == 0 ? 1.f : 0.45f + 0.05f * (float)i, p.tap[(size_t)i].cond = i % 4 == 3 ? 2 : 0; // 1:2 on some
        }
        pl->pats[0] = p;
        set(idScale, 9), set(idSway, 0.25), set(idMix, 0.4), set(idFeedback, 0.2);
        break;
    }
    case 13: // Morphing Weather: snapshot 1 plays pattern 1 clean, snapshot 2 pattern 2 through a filter
    {
        pl->pats[0] = factoryPatterns()[1].data, pl->pats[1] = factoryPatterns()[2].data;
        set(idMix, 0.4), set(idFeedback, 0.3), set(idPattern, 0);
        pl->snapStore(0);
        set(idPattern, 1), set(idFModel, filterModelNamed("Vintage Ladder")), set(idFCutoff, 6), set(idFReso, 0.5), set(idSway, 0.4);
        pl->snapStore(1);
        set(idPattern, 0), set(idFModel, 0), set(idFCutoff, 24), set(idFReso, 0.2), set(idSway, 0);
        set(idSnapOn, 1), set(idSnapRate, 8), set(idSnapLen, 4), set(idSnapGlide, 0.5);
        set(idSnapStep0 + 0, 1), set(idSnapStep0 + 1, 1), set(idSnapStep0 + 2, 2), set(idSnapStep0 + 3, 2);
        pl->snapLoaded.store(-1);
        break;
    }
    case 14: // Vowel Drops
        pl->pats[0] = factoryPatterns()[2].data;
        set(idFModel, filterModelNamed("Z-Plane")), set(idFShape, 0), set(idFPlace, 0), set(idFCutoff, 12), set(idFReso, 0.5);
        set(idSway, 0.4), set(idSwayRate, 0.55);
        set(idDropTgt0 + 5, 8), set(dropAmtId(5), 0.8); // Droplet 6 moves each tap's Morph (the vowel)
        set(idMix, 0.42), set(idFeedback, 0.3);
        break;
    case 15: // Ringing Gutters
        pl->pats[0] = factoryPatterns()[0].data;
        set(idResOn, 1), set(idResModel, 0), set(idResFollow, 1), set(idResDecay, 1800), set(idResMix, 0.55), set(idResBright, 0.5), set(idMix, 0.4), set(idFeedback, 0.25);
        break;
    case 16: // Frozen Puddle
    {
        PatternData p = factoryPatterns()[5].data;
        for (int i = 0; i < p.n; ++i)
            p.tap[(size_t)i].mode = ModeSpectral;
        pl->pats[0] = p;
        set(idScale, 2), set(idSpecHarm, 0.8), set(idSpecSmear, 0.55), set(idSpecFreeze, 0.0), set(idSpecSparkle, 0.2), set(idSpecWidth, 0.6);
        set(idMix, 0.45), set(idFeedback, 0.35), set(idHighCut, 10000);
        break;
    }
    default: break;
    }
    for (auto &pt : pl->pats)
        placeFromPan(pt); // v0.4.8: Space directions from the presets' pans
    pl->presetName = factoryPresetList[std::clamp(which, 0, numFactoryPresets - 1)].name;
    fillForecast(pl, fcHash(pl->presetName), true); // all four (a factory sound's own second pattern lives on in its snapshots)
    pl->publishPatterns();
    pl->dirty.store(true, std::memory_order_relaxed);
    pl->snapTakePreset();
    pl->guiNeedsInit();
}

// ----- your presets: one text file each, in the settings folder's Presets folder
namespace fs = std::filesystem;
static fs::path upath(const std::string &u) { return fs::path(std::u8string(u.begin(), u.end())); } // UTF-8 text as a path
static fs::path presetDir() { const std::string b = settingsDir(); return b.empty() ? fs::path() : upath(b) / "Presets"; }
static std::string cleanName(const std::string &n)
{
    std::string o;
    for (char c : n)
        if (!std::strchr("/\\:*?\"<>|", c) && (unsigned char)c >= 32 && o.size() < 60)
            o += c;
    while (!o.empty() && (o.back() == ' ' || o.back() == '.'))
        o.pop_back();
    while (!o.empty() && o.front() == ' ')
        o.erase(o.begin());
    return o;
}
static std::vector<std::string> presetNames()
{
    std::vector<std::string> r;
    std::error_code ec;
    const fs::path d = presetDir();
    if (d.empty() || !fs::is_directory(d, ec))
        return r;
    for (auto &e : fs::directory_iterator(d, ec))
        if (e.is_regular_file(ec) && e.path().extension() == ".ptpreset")
        {
            const auto u = e.path().stem().u8string();
            r.push_back(std::string(u.begin(), u.end()));
        }
    std::sort(r.begin(), r.end());
    return r;
}
static std::string midiDefaultPath() { const std::string b = settingsDir(); return b.empty() ? b : b + "/MIDI Default.txt"; }
static void loadMidiDefault(Plugin *pl)
{
    std::ifstream f(midiDefaultPath());
    std::string line;
    while (std::getline(f, line))
        if (line.rfind("M ", 0) == 0)
            pl->learn.loadLine(line.c_str() + 2, [](unsigned id) { auto it = paramIndex().find((clap_id)id); return it == paramIndex().end() ? -1 : it->second; });
}

// ----- params extension
uint32_t paramsCount(const clap_plugin_t *) { return (uint32_t)paramDefs().size(); }
bool paramsInfo(const clap_plugin_t *, uint32_t index, clap_param_info_t *info)
{
    const auto &defs = paramDefs();
    if (index >= defs.size())
        return false;
    const auto &d = defs[index];
    std::memset(info, 0, sizeof(*info));
    info->id = d.id;
    info->flags = CLAP_PARAM_IS_AUTOMATABLE;
    if (isStepped(d.kind))
        info->flags |= CLAP_PARAM_IS_STEPPED | (d.kind == kEnum ? CLAP_PARAM_IS_ENUM : 0);
    else
        info->flags |= CLAP_PARAM_IS_MODULATABLE;
    // v0.4.9: MIDI Record arms a recording (the next notes become the pattern). It is not saved (a project reopened
    // armed would let the first note played overwrite the pattern), so it is not offered to the host either: hidden
    // and not automatable. The window's Rec button and Patter's MIDI Learn still work.
    if (d.id == idMidiRec)
        info->flags = CLAP_PARAM_IS_STEPPED | CLAP_PARAM_IS_HIDDEN;
    std::snprintf(info->name, sizeof(info->name), "%s", d.name.c_str());
    std::snprintf(info->module, sizeof(info->module), "%s", d.module.c_str());
    info->min_value = d.min, info->max_value = d.max, info->default_value = d.def;
    return true;
}
bool paramsValue(const clap_plugin_t *p, clap_id id, double *out)
{
    const int i = self(p)->indexOf(id);
    if (i < 0)
        return false;
    *out = self(p)->value[(size_t)i].load(std::memory_order_relaxed);
    return true;
}
bool paramsValueToText(const clap_plugin_t *p, clap_id id, double v, char *out, uint32_t cap)
{
    const int i = self(p)->indexOf(id);
    if (i < 0 || cap == 0)
        return false;
    std::snprintf(out, cap, "%s", valueText(paramDefs()[(size_t)i], v).c_str());
    return true;
}
bool paramsTextToValue(const clap_plugin_t *p, clap_id id, const char *text, double *out)
{
    const int i = self(p)->indexOf(id);
    return i >= 0 && text && textValue(paramDefs()[(size_t)i], text, *out);
}
void paramsFlush(const clap_plugin_t *p, const clap_input_events_t *in, const clap_output_events_t *out)
{
    auto *pl = self(p);
    AudioSide side;
    pl->sendGuiEvents(out);
    const uint32_t n = in ? in->size(in) : 0;
    for (uint32_t i = 0; i < n; ++i)
        pl->handleEvent(in->get(in, i), 0);
    // v0.4.9: Clear springs back here as it does in process (it empties the echoes and returns to Off), so a value the
    // host sets by flush (while not processing) ends where the same value sent through process ends
    if (pl->val(idClear) >= 0.5f)
    {
        pl->engine->requestClear();
        pl->setValue(idClear, 0, true);
        pl->clearWas = false;
    }
    pl->sendGuiEvents(out);
}
const clap_plugin_params_t extParams = {paramsCount, paramsInfo, paramsValue, paramsValueToText, paramsTextToValue, paramsFlush};

// ----- ports: stereo in and out; one note / MIDI input (taps, transposing, MIDI Learn)
// v0.4: a second input, the sidechain (the Follower can listen to it)
uint32_t portsCount(const clap_plugin_t *, bool isInput) { return isInput ? 2 : 1; }
bool portsGet(const clap_plugin_t *, uint32_t index, bool isInput, clap_audio_port_info_t *info)
{
    if (index > (isInput ? 1u : 0u))
        return false;
    std::memset(info, 0, sizeof(*info));
    if (index == 1)
    {
        info->id = 2;
        std::snprintf(info->name, sizeof(info->name), "Sidechain");
        info->flags = 0, info->channel_count = 2, info->port_type = CLAP_PORT_STEREO, info->in_place_pair = CLAP_INVALID_ID;
        return true;
    }
    info->id = isInput ? 0 : 1;
    std::snprintf(info->name, sizeof(info->name), "%s", isInput ? "In" : "Out");
    info->flags = CLAP_AUDIO_PORT_IS_MAIN, info->channel_count = 2, info->port_type = CLAP_PORT_STEREO, info->in_place_pair = CLAP_INVALID_ID;
    return true;
}
const clap_plugin_audio_ports_t extPorts = {portsCount, portsGet};
uint32_t notePortsCount(const clap_plugin_t *, bool isInput) { return isInput ? 1 : 0; }
bool notePortsGet(const clap_plugin_t *, uint32_t index, bool isInput, clap_note_port_info_t *info)
{
    if (!isInput || index != 0)
        return false;
    info->id = 0;
    info->supported_dialects = CLAP_NOTE_DIALECT_CLAP | CLAP_NOTE_DIALECT_MIDI;
    info->preferred_dialect = CLAP_NOTE_DIALECT_MIDI;
    std::snprintf(info->name, sizeof(info->name), "%s", "MIDI in");
    return true;
}
const clap_plugin_note_ports_t extNotePorts = {notePortsCount, notePortsGet};
// no latency: every tap reads at least 64 samples behind the write head (Smooth's latency is taken off its delay)
uint32_t latencyGet(const clap_plugin_t *) { return 0; }
const clap_plugin_latency_t extLatency = {latencyGet};
// v0.4.9: the tail. Echoes can last for ever (Feedback up to 110 %, Freeze, Climb, the Resonator), so it is infinite, and it
// never changes: the host is never told it changed (through clap-wrapper a VST3 host would restart the plugin, clearing the
// echoes). Without it the VST3 reported no tail at all, and hosts that pause quiet plugins could cut the echoes off.
uint32_t tailGet(const clap_plugin_t *) { return UINT32_MAX; }
const clap_plugin_tail_t extTail = {tailGet};

// ----- the plugin itself
bool plInit(const clap_plugin_t *p)
{
    auto *pl = self(p);
    if (pl->host && pl->host->get_extension)
    {
        pl->hostParams = (const clap_host_params_t *)pl->host->get_extension(pl->host, CLAP_EXT_PARAMS);
        pl->hostState = (const clap_host_state_t *)pl->host->get_extension(pl->host, CLAP_EXT_STATE);
    }
    loadMidiDefault(pl);
    fillForecast(pl, fcHash("Init"), false); // a fresh Patter starts with Init's forecast (a project's state replaces it)
    return true;
}
void plDestroy(const clap_plugin_t *p);
bool plActivate(const clap_plugin_t *p, double sr, uint32_t, uint32_t maxFrames)
{
    auto *pl = self(p);
    pl->sampleRate = sr;
    pl->engine->prepare(sr, (int)maxFrames);
    pl->publishPatterns();
    pl->publishCurves();
    const size_t n = std::max<uint32_t>(maxFrames, 64);
    pl->bufL.assign(n, 0.f), pl->bufR.assign(n, 0.f);
    pl->dirty.store(true, std::memory_order_relaxed);
    return true;
}
void plDeactivate(const clap_plugin_t *) {}
bool plStart(const clap_plugin_t *) { return true; }
void plStop(const clap_plugin_t *) {}
void plReset(const clap_plugin_t *p)
{
    auto *pl = self(p);
    pl->engine->requestClear();
    std::fill(pl->mod.begin(), pl->mod.end(), 0.f);
    pl->dirty.store(true, std::memory_order_relaxed);
}
clap_process_status plProcess(const clap_plugin_t *p, const clap_process_t *proc)
{
    auto *pl = self(p);
    ScopedNoDenormals noDenormals;
    AudioSide side;
    const uint32_t frames = proc->frames_count;
    const float *inL = nullptr, *inR = nullptr;
    if (proc->audio_inputs_count > 0 && proc->audio_inputs[0].data32 && proc->audio_inputs[0].channel_count > 0)
        inL = proc->audio_inputs[0].data32[0], inR = proc->audio_inputs[0].channel_count > 1 ? proc->audio_inputs[0].data32[1] : inL;
    const float *scL = nullptr, *scR = nullptr; // v0.4: the sidechain (the second input), for the Follower
    if (proc->audio_inputs_count > 1 && proc->audio_inputs[1].data32 && proc->audio_inputs[1].channel_count > 0)
        scL = proc->audio_inputs[1].data32[0], scR = proc->audio_inputs[1].channel_count > 1 ? proc->audio_inputs[1].data32[1] : scL;
    float *outL = nullptr, *outR = nullptr;
    if (proc->audio_outputs_count > 0 && proc->audio_outputs[0].data32 && proc->audio_outputs[0].channel_count > 0)
        outL = proc->audio_outputs[0].data32[0], outR = proc->audio_outputs[0].channel_count > 1 ? proc->audio_outputs[0].data32[1] : nullptr;
    if (const auto *t = proc->transport)
    {
        HostTime ht;
        ht.playing = (t->flags & CLAP_TRANSPORT_IS_PLAYING) != 0;
        if (t->flags & CLAP_TRANSPORT_HAS_TEMPO)
            ht.bpm = t->tempo;
        if (t->flags & CLAP_TRANSPORT_HAS_BEATS_TIMELINE)
            ht.beatsValid = true, ht.beats = (double)t->song_pos_beats / (double)CLAP_BEATTIME_FACTOR;
        pl->engine->setHostTime(ht);
    }
    pl->sendGuiEvents(proc->out_events);
    // MIDI Record: arming waits for the first note; 4 s without a note ends it
    const bool armed = pl->val(idMidiRec) >= 0.5f;
    if (armed && !pl->recWasArmed && pl->recState.load() == 0)
        pl->recState.store(1);
    if (!armed && pl->recWasArmed && pl->recState.load() == 2)
        pl->finishRecording();
    if (!armed && pl->recWasArmed && pl->recState.load() == 1)
        pl->recState.store(0);
    pl->recWasArmed = armed;
    const uint32_t nEvents = proc->in_events ? proc->in_events->size(proc->in_events) : 0;
    uint32_t ev = 0, pos = 0;
    const uint32_t cap = (uint32_t)pl->bufL.size();
    while (pos < frames)
    {
        while (ev < nEvents)
        {
            const clap_event_header_t *h = proc->in_events->get(proc->in_events, ev);
            if (h->time > pos)
                break;
            pl->handleEvent(h, (double)h->time / pl->sampleRate);
            ++ev;
        }
        uint32_t until = frames;
        if (ev < nEvents)
            until = std::min(until, proc->in_events->get(proc->in_events, ev)->time);
        uint32_t n = std::min(std::max(until, pos + 1) - pos, cap);
        n = std::min(n, frames - pos);
        // Clear: a press empties the echoes; the switch springs back
        const bool clr = pl->val(idClear) >= 0.5f;
        if (clr && !pl->clearWas)
        {
            pl->engine->requestClear();
            pl->setValue(idClear, 0, true);
        }
        pl->clearWas = clr;
        pl->runSnapSeq();
        pl->stepWeatherDrift(pl->engine->songBeatsNow(), (double)n / pl->sampleRate);
        pl->chanceTick(); // Chance of: a new pass rolls again; Follow moves on
        if (pl->dirty.exchange(false, std::memory_order_relaxed))
            pl->buildParams();
        for (uint32_t i = 0; i < n; ++i)
            pl->bufL[i] = inL ? inL[pos + i] : 0.f, pl->bufR[i] = inR ? inR[pos + i] : 0.f;
        pl->engine->process(pl->bufL.data(), pl->bufR.data(), pl->bufL.data(), pl->bufR.data(), (int)n, pl->params, scL ? scL + pos : nullptr, scR ? scR + pos : nullptr);
        if (outL && outR)
            std::memcpy(outL + pos, pl->bufL.data(), n * sizeof(float)), std::memcpy(outR + pos, pl->bufR.data(), n * sizeof(float));
        else if (outL)
            for (uint32_t i = 0; i < n; ++i)
                outL[pos + i] = 0.5f * (pl->bufL[i] + pl->bufR[i]);
        pos += n;
    }
    while (ev < nEvents)
        pl->handleEvent(proc->in_events->get(proc->in_events, ev++), (double)frames / pl->sampleRate);
    // the recording clock runs on (it is relative to the first note's time in its block)
    const double blockSec = (double)frames / pl->sampleRate;
    if (pl->recState.load() == 2)
    {
        pl->recClock += blockSec;
        pl->sinceLast += blockSec;
        if (pl->recN.load() > 0 && pl->sinceLast > 4.0)
            pl->finishRecording();
        if (pl->recN.load() == 0 && pl->recClock > 8.0)
            pl->recState.store(1), pl->recClock = 0; // nothing after the first note: start over
    }
    return CLAP_PROCESS_CONTINUE;
}

// ----- the window's bridge ---------------------------------------------------------------
std::string jsonEsc(const std::string &in)
{
    std::string o;
    for (unsigned char c : in)
    {
        if (c == '"' || c == '\\')
            o += '\\', o += (char)c;
        else if (c < 32)
        {
            char b[8];
            std::snprintf(b, sizeof b, "\\u%04x", c);
            o += b;
        }
        else
            o += (char)c;
    }
    return o;
}
std::string num(double v)
{
    if (!std::isfinite(v))
        return "0";
    char b[32];
    std::snprintf(b, sizeof b, "%.6g", v);
    return b;
}
struct Plugin::GuiBridge : tcgui::Bridge
{
    Plugin *pl;
    bool needInit{true};
    std::vector<double> lastV;
    unsigned lastPatVer{0};
    int lastLearned{-2}, lastArmed{-2}, lastRec{-1};
    unsigned pollCount{0};
    std::string out;
    explicit GuiBridge(Plugin *p) : pl(p) {}
    const char *html() override { return ptGuiHtml; }

    std::string patternsJson() const
    {
        std::string o = "[";
        for (int s = 0; s < kSlots; ++s)
        {
            const auto &p = pl->pats[(size_t)s];
            o += (s ? ",{" : "{") + std::string("\"len\":") + num(p.lengthBeats) + ",\"grid\":" + num(p.grid) + ",\"taps\":[";
            for (int i = 0; i < p.n; ++i)
            {
                const auto &t = p.tap[(size_t)i];
                o += (i ? ",[" : "[") + std::to_string(t.on ? 1 : 0) + "," + num(t.beats) + "," + num(t.nudge) + "," + num(t.semi) + "," + num(t.cents) + "," +
                     std::to_string(t.mode) + "," + num(t.level) + "," + num(t.pan) + "," + std::to_string(t.filt) + "," + num(t.cutoff) + "," + num(t.reso) + "," +
                     num(t.length) + "," + num(t.chance) + "," + std::to_string(t.cond) + "," + num(t.height) + "," + num(t.distance) + ",[";
                bool fl = true;
                for (int k = 0; k < numLocks; ++k)
                    if (t.locked(k))
                        o += (fl ? "[" : ",[") + std::to_string(k) + "," + num(t.lockVal[k]) + "]", fl = false;
                o += std::string("],") + (t.rear ? "1" : "0") + "," + std::to_string(t.ratchet) + "," + std::to_string(t.rShape) + "," + num(t.rFade) + "," + (t.chroma ? "1" : "0") + "," + num(t.angle) + "," + num(t.width) + "," + std::to_string(t.move) + "," + num(t.mSpeed) + "," + num(t.mRange) + "]";
            }
            o += "]}";
        }
        return o + "]";
    }
    std::string snapPatsJson() const
    {
        std::string o = "[";
        for (int k = 0; k < Plugin::numSnaps; ++k)
        {
            o += k ? ",[" : "[";
            if (pl->snapValid[k].load() && pl->snapHasPat[k].load())
            {
                const auto &p = pl->pats[(size_t)(kSlots + k)];
                for (int i = 0; i < p.n; ++i)
                    o += (i ? ",[" : "[") + num(std::round(p.tap[(size_t)i].beats / std::max(0.25f, p.lengthBeats) * 1000.f) / 1000.f) + "," +
                         num(p.tap[(size_t)i].semi) + "," + num(std::round(p.tap[(size_t)i].level * 100.f) / 100.f) + "]";
            }
            o += "]";
        }
        return o + "]";
    }
    std::string learnedJson() const
    {
        std::string o = "{";
        bool first = true;
        for (int i = 0; i < GyMidiLearn::kMax; ++i)
        {
            const MidiMap m = pl->learn.get(i);
            if (!m.valid)
                continue;
            o += (first ? "\"" : ",\"") + std::to_string(paramDefs()[(size_t)m.param].id) + "\":\"" + (m.kind == MkNrpn ? "NRPN " : "CC ") + std::to_string(m.num) +
                 " ch " + std::to_string(m.ch + 1) + "\"";
            first = false;
        }
        return o + "}";
    }
    std::string presetsJson() const
    {
        std::string o = "[";
        const auto n = presetNames();
        for (size_t i = 0; i < n.size(); ++i)
            o += (i ? ",\"" : "\"") + jsonEsc(n[i]) + "\"";
        return o + "]";
    }
    std::string poll() override
    {
        pl->takeRecording();
        const auto &d = paramDefs();
        std::string js;
        if (needInit)
        {
            needInit = false;
            lastV.assign(d.size(), std::numeric_limits<double>::quiet_NaN());
            std::string o = "tc.init({\"version\":\"" + std::string(pluginVersion()) + "\",\"params\":[";
            for (size_t i = 0; i < d.size(); ++i)
            {
                const auto &p = d[i];
                o += (i ? ",{" : "{") + std::string("\"id\":") + std::to_string(p.id) + ",\"name\":\"" + jsonEsc(p.name) + "\",\"module\":\"" + jsonEsc(p.module) +
                     "\",\"min\":" + num(p.min) + ",\"max\":" + num(p.max) + ",\"def\":" + num(p.def) + ",\"kind\":" + std::to_string((int)p.kind) + ",\"labels\":[";
                for (size_t k = 0; k < p.labels.size(); ++k)
                    o += (k ? ",\"" : "\"") + jsonEsc(p.labels[k]) + "\"";
                o += "]}";
            }
            o += "],\"factory\":[";
            const auto &f = factoryPatterns();
            for (size_t i = 0; i < f.size(); ++i)
                o += (i ? ",\"" : "\"") + jsonEsc(f[i].name) + "\"";
            o += "],\"conds\":[";
            for (size_t i = 0; i < condList().size(); ++i)
                o += (i ? ",\"" : "\"") + jsonEsc(condName((int)i)) + "\"";
            o += "],\"filterShapes\":[";
            const auto &fc = filterCatalogue();
            for (size_t i = 0; i < fc.size(); ++i)
            {
                o += i ? ",[" : "[";
                for (size_t k = 0; k < fc[i].labels.size() && k < (size_t)maxFilterShapes; ++k)
                    o += (k ? ",\"" : "\"") + jsonEsc(fc[i].labels[k]) + "\"";
                o += "]";
            }
            o += "],\"locks\":[";
            for (int k = 0; k < numLocks; ++k)
                o += (k ? "," : "") + std::to_string(lockParam[k]);
            o += "],\"factoryPresets\":[";
            for (int k = 0; k < numFactoryPresets; ++k)
                o += (k ? ",{" : "{") + std::string("\"name\":\"") + jsonEsc(factoryPresetList[k].name) + "\",\"group\":\"" + jsonEsc(factoryPresetList[k].group) +
                     "\",\"about\":\"" + jsonEsc(factoryPresetList[k].about) + "\"}";
            for (int j = 0; j < numPatternPresets(); ++j) // v0.4.3: the patterns as presets
                o += ",{\"name\":\"" + jsonEsc(factoryPatterns()[(size_t)j].name) + "\",\"group\":\"" + patternPresetGroup(factoryPatterns()[(size_t)j].name) + "\",\"about\":\"the pattern, Init's sound\"}";
            o += "],\"smoothLatencyMs\":" + num(1000.0 * pl->engine->smoothLatency() / std::max(1.0, pl->sampleRate));
            o += ",\"specLatencyMs\":" + num(1000.0 * pl->engine->specLatency() / std::max(1.0, pl->sampleRate));
            o += ",\"curves\":[";
            for (int k = 0; k < numLfos; ++k)
            {
                o += k ? ",[" : "[";
                for (size_t q = 0; q < pl->curves[k].size(); ++q)
                    o += (q ? ",[" : "[") + num(pl->curves[k][q].x) + "," + num(pl->curves[k][q].y) + "," + num(pl->curves[k][q].t) + "]";
                o += "]";
            }
            o += "]";
            o += ",\"opts\":[" + std::to_string(pl->optFlats) + "," + std::to_string(pl->optSkin) + "," + std::to_string(pl->optMode) + "]";
            o += ",\"presets\":" + presetsJson() + ",\"presetName\":\"" + jsonEsc(pl->presetName) + "\"});";
            js += o;
            lastPatVer = 0, lastLearned = lastArmed = -2, lastRec = -1;
        }
        // values that changed, with their text
        std::string v, t;
        for (size_t i = 0; i < d.size(); ++i)
        {
            const double x = pl->value[i].load(std::memory_order_relaxed);
            if (!(x == lastV[i]))
            {
                lastV[i] = x;
                v += (v.empty() ? "\"" : ",\"") + std::to_string(d[i].id) + "\":" + num(x);
                t += (t.empty() ? "\"" : ",\"") + std::to_string(d[i].id) + "\":\"" + jsonEsc(valueText(d[i], x)) + "\"";
            }
        }
        std::string u = "tc.upd({\"v\":{" + v + "},\"t\":{" + t + "},\"act\":[";
        for (int i = 0; i < kTaps; ++i)
            u += (i ? "," : "") + num(std::round(pl->engine->activity(i) * 1000.0) / 1000.0);
        u += "],\"short\":[";
        bool first = true;
        for (int i = 0; i < kTaps; ++i)
            if (pl->engine->tooShort(i))
                u += (first ? "" : ",") + std::to_string(i), first = false;
        u += "],\"drops\":[";
        for (int i = 0; i < kTaps; ++i)
        {
            float dy, dx;
            bool sl;
            pl->engine->drop(i, dy, dx, sl);
            u += (i ? "," : "") + num(std::round(dy * 1000.0) / 1000.0) + "," + num(std::round(dx * 1000.0) / 1000.0) + "," + (sl ? "1" : "0");
        }
        // the slot playing; a snapshot's own pattern shows as the slot it was stored from (and which snapshot)
        const int sp = pl->engine->slotPlaying();
        const int shownSlot = sp < kSlots ? sp : pl->step(idFcFollow) > 0 ? pl->selNow.load(std::memory_order_relaxed) : std::clamp((int)std::lround(pl->val(idPattern)), 0, 4);
        u += "],\"pos\":" + num(pl->engine->cyclePos()) + ",\"slot\":" + std::to_string(shownSlot) + ",\"play\":" + std::to_string(sp >= kSlots ? -1 : pl->slotNow.load(std::memory_order_relaxed)) + ",\"snapPat\":" + std::to_string(sp >= kSlots ? sp - kSlots : -1) +
             ",\"bpm\":" + num(pl->engine->bpmNow());
        u += ",\"fol\":" + num(std::round(pl->engine->followerShown() * 1000.0) / 1000.0) + ",\"folIn\":" + num(std::round(pl->engine->followerInShown() * 1000.0) / 1000.0) + ",\"sc\":" + num(std::round(pl->engine->sidechainLevel() * 10000.0) / 10000.0) +
             ",\"frozen\":" + (pl->engine->frozenShown.load() ? "1" : "0") + ",\"weather\":" + num(std::round(pl->engine->weatherNowShown() * 1000.0) / 1000.0);
        u += ",\"lfo\":[" + num(std::round(pl->engine->lfoValueShown(0) * 1000.0) / 1000.0) + "," + num(std::round(pl->engine->lfoValueShown(1) * 1000.0) / 1000.0) + "," +
             num(std::round(pl->engine->lfoValueShown(2) * 1000.0) / 1000.0) + "],\"lfoPh\":[" + num(std::round(pl->engine->lfoPhaseShown(0) * 1000.0) / 1000.0) + "," +
             num(std::round(pl->engine->lfoPhaseShown(1) * 1000.0) / 1000.0) + "," + num(std::round(pl->engine->lfoPhaseShown(2) * 1000.0) / 1000.0) + "],\"mo\":[";
        for (int t = 0; t < numModTargets; ++t)
            u += (t ? "," : "") + num(std::round(pl->engine->modOffsetShown(t) * 1000.0) / 1000.0);
        u += "],\"beats\":" + num(std::round(pl->engine->songBeatsNow() * 1000.0) / 1000.0) + ",\"follow\":" + pl->followJson();
        u += ",\"dv\":[";
        for (int i = 0; i < kTaps * numDrops; ++i)
            u += (i ? "," : "") + num(std::round(pl->engine->dropValShown(i / numDrops, i % numDrops) * 100.0) / 100.0);
        u += "]";
        u += ",\"mod\":[";
        for (int k = 0; k < numModSlots; ++k)
            u += (k ? "," : "") + num(std::round(pl->engine->modShown(k) * 1000.0) / 1000.0);
        u += "]";
        u += ",\"snap\":{\"pos\":" + std::to_string(pl->snapPosShown.load()) + ",\"cur\":" + std::to_string(pl->snapCurShown.load()) +
             ",\"loaded\":" + std::to_string(pl->snapLoaded.load()) + ",\"valid\":[";
        for (int k = 0; k < Plugin::numSnaps; ++k)
            u += (k ? "," : "") + std::string(pl->snapValid[k].load() ? "1" : "0");
        u += "]}";
        if ((++pollCount & 1) == 0) // the waveform and the Spectral picture, every other frame
        {
            u += ",\"wave\":[";
            for (int i = 0; i < kWave; ++i)
                u += (i ? "," : "") + num(std::round(pl->engine->wave(i) * 1000.0) / 1000.0);
            u += "],\"spec\":[";
            for (int i = 0; i < 64; ++i)
                u += (i ? "," : "") + num(std::round(pl->engine->specBand(i) * 1000.0) / 1000.0);
            u += "]";
        }
        const int rs = pl->recState.load();
        const int recInfo = rs * 100 + pl->recN.load();
        if (recInfo != lastRec)
            lastRec = recInfo, u += ",\"rec\":{\"state\":" + std::to_string(rs) + ",\"n\":" + std::to_string(pl->recN.load()) + "}";
        if (const unsigned pv = pl->patVer.load(); pv != lastPatVer)
            lastPatVer = pv, u += ",\"pats\":" + patternsJson() + ",\"snapPats\":" + snapPatsJson();
        const int armed = pl->learn.armed(), learned = pl->learn.lastLearned.load();
        if (armed != lastArmed || learned != lastLearned)
        {
            lastArmed = armed, lastLearned = learned;
            u += ",\"learnArmed\":" + std::to_string(armed >= 0 ? (int)paramDefs()[(size_t)armed].id : -1) + ",\"learned\":" + learnedJson();
        }
        js += u + "});";
        return js;
    }
    void onMessage(const char *msgC) override
    {
        const std::string m = msgC ? msgC : "";
        auto word = [&](size_t at) { return m.substr(at); };
        unsigned id = 0;
        double v = 0;
        if (m == "ready")
        {
            needInit = true;
            return;
        }
        if (std::sscanf(m.c_str(), "set %u %lf", &id, &v) == 2)
        {
            pl->setValue((clap_id)id, v, true);
            if (const int i = pl->indexOf((clap_id)id); i >= 0)
            {
                pl->learn.unpick(i);
                if (pl->snapCurShown.load() >= 0) // the sequencer plays a snapshot: this knob is yours now
                    pl->snapHold(i);
            }
            if (pl->hostParams && pl->hostParams->request_flush)
                pl->hostParams->request_flush(pl->host);
            pl->markDirty();
            return;
        }
        if (std::sscanf(m.c_str(), "begin %u", &id) == 1)
            return pl->push(1, (clap_id)id, 0);
        if (std::sscanf(m.c_str(), "end %u", &id) == 1)
            return pl->push(2, (clap_id)id, 0);
        if (std::sscanf(m.c_str(), "reset %u", &id) == 1)
        {
            if (const int i = pl->indexOf((clap_id)id); i >= 0)
            {
                pl->push(1, (clap_id)id, 0), pl->setValue((clap_id)id, paramDefs()[(size_t)i].def, true), pl->push(2, (clap_id)id, 0);
                if (pl->hostParams && pl->hostParams->request_flush)
                    pl->hostParams->request_flush(pl->host);
            }
            return;
        }
        if (std::sscanf(m.c_str(), "learn %u", &id) == 1)
        {
            if (const int i = pl->indexOf((clap_id)id); i >= 0)
                pl->learn.lastLearned.store(-1), pl->learn.arm(i, MkAbs7);
            return;
        }
        if (m == "learn cancel")
            return pl->learn.disarm();
        if (std::sscanf(m.c_str(), "forget %u", &id) == 1)
        {
            const int i = pl->indexOf((clap_id)id);
            for (int k = 0; k < GyMidiLearn::kMax; ++k)
                if (pl->learn.get(k).valid && pl->learn.get(k).param == i)
                    pl->learn.remove(k);
            pl->learn.lastLearned.store(-3);
            pl->markDirty();
            return;
        }
        if (m.rfind("pat ", 0) == 0) // "pat <slot> <len> <grid> <n> <14 fields per tap>"
        {
            std::istringstream is(word(4));
            int slot = 0, n = 0;
            float len = 4, grid = 4;
            if (!(is >> slot >> len >> grid >> n) || slot < 0 || slot >= kSlots)
                return;
            PatternData p;
            p.lengthBeats = std::clamp(len, 0.25f, 64.f), p.grid = std::clamp(std::isfinite(grid) ? grid : 4.f, 0.5f, 16.f);
            n = std::clamp(n, 0, kTaps);
            for (int i = 0; i < n; ++i)
            {
                TapData t;
                if (!parseTap(is, t))
                    break;
                p.tap[(size_t)p.n++] = t;
            }
            pl->pats[(size_t)slot] = p;
            pl->engine->setPattern(slot, p);
            lastPatVer = pl->patVer.fetch_add(1) + 1; // the window already shows it
            pl->markDirty();
            return;
        }
        if (m.rfind("snap ", 0) == 0) // "snap store|clear|recall <1-8>"
        {
            char what[16] = {};
            int k = 0;
            if (std::sscanf(m.c_str() + 5, "%15s %d", what, &k) == 2 && k >= 1 && k <= Plugin::numSnaps)
            {
                const std::string w = what;
                if (w == "store")
                    pl->snapStore(k - 1), pl->snapLoaded.store(k - 1), pl->patVer.fetch_add(1);
                else if (w == "clear")
                {
                    pl->snapValid[k - 1].store(false), pl->snapHasPat[k - 1].store(false), pl->patVer.fetch_add(1);
                    if (pl->snapLoaded.load() == k - 1)
                        pl->snapLoaded.store(-1);
                }
                else if (w == "recall" && pl->snapValid[k - 1].load())
                {
                    pl->snapRecall(k - 1);
                    if (pl->hostParams && pl->hostParams->request_flush)
                        pl->hostParams->request_flush(pl->host);
                }
                pl->markDirty();
            }
            return;
        }
        if (m.rfind("factory ", 0) == 0) // "factory <index> <slot>"
        {
            int fi = 0, slot = 0;
            if (std::sscanf(m.c_str() + 8, "%d %d", &fi, &slot) == 2 && fi >= 0 && fi < (int)factoryPatterns().size() && slot >= 0 && slot < kSlots)
            {
                pl->pats[(size_t)slot] = factoryPatterns()[(size_t)fi].data;
                pl->publishPattern(slot);
                pl->markDirty();
            }
            return;
        }
        if (m.rfind("copy ", 0) == 0) // "copy <from> <to>"
        {
            int a = 0, b = 0;
            if (std::sscanf(m.c_str() + 5, "%d %d", &a, &b) == 2 && a >= 0 && a < kSlots && b >= 0 && b < kSlots)
                pl->pats[(size_t)b] = pl->pats[(size_t)a], pl->publishPattern(b), pl->markDirty();
            return;
        }
        if (m.rfind("taps ", 0) == 0) // the tap pad: "taps <ms> <ms> ..." (each tap after the first click)
        {
            std::vector<std::array<double, 3>> taps;
            const char *c = m.c_str() + 5;
            char *e = nullptr;
            for (double x = std::strtod(c, &e); e != c && taps.size() < (size_t)kTaps; c = e, x = std::strtod(c, &e))
            {
                double vel = 0.85; // "<ms>:<velocity 0..1>" (how long TAP was held), or the time alone
                if (*e == ':')
                {
                    c = e + 1;
                    vel = std::clamp(std::strtod(c, &e), 0.05, 1.0);
                }
                if (x > 1.0 && x < 30000.0)
                    taps.push_back({x / 1000.0, 0.0, vel});
            }
            pl->makePattern(taps);
            return;
        }
        if (m == "clear")
            return pl->engine->requestClear();
        if (m.rfind("metro ", 0) == 0) // v0.4.2: the count-in click on or off
        {
            pl->metroOn.store(m[6] == '1'), pl->dirty.store(true);
            return;
        }
        if (m.rfind("follow ", 0) == 0) // v0.4.2: "follow 1" listens afresh, "follow 0" stops
        {
            pl->engine->listen(m[7] == '1');
            return;
        }
        if (m.rfind("curve ", 0) == 0) // v0.4.1: "curve <lfo> <n> x y t ..."

        {
            std::istringstream is(m.substr(6));
            int k = -1;
            if (is >> k && k >= 0 && k < numLfos && Plugin::parseCurve(is, pl->curves[k]))
                pl->publishCurves(), pl->markDirty();
            return;
        }
        if (m.rfind("opts ", 0) == 0) // v0.4: the window's options
        {
            int f = 0, k = 0, md = 0;
            if (std::sscanf(m.c_str() + 5, "%d %d %d", &f, &k, &md) == 3)
                pl->optFlats = std::clamp(f, 0, 1), pl->optSkin = std::clamp(k, 0, 5), pl->optMode = std::clamp(md, 0, 2), pl->markDirty();
            return;
        }
        if (m.rfind("zoom ", 0) == 0)
        {
            double z = std::clamp(std::atof(m.c_str() + 5), 0.5, 2.0);
            int rw = 0, rh = 0;
            if (tcgui::screenRoom(rw, rh)) // never larger than the screen
                z = std::min(z, std::max(0.5, std::min(rw / (1280 * pl->guiScale), rh / (940 * pl->guiScale))));
            const uint32_t w = (uint32_t)std::lround(1280 * z * pl->guiScale), h = (uint32_t)std::lround(940 * z * pl->guiScale);
            auto *hg = pl->host && pl->host->get_extension ? (const clap_host_gui_t *)pl->host->get_extension(pl->host, CLAP_EXT_GUI) : nullptr;
            if (hg && hg->request_resize && hg->request_resize(pl->host, w, h))
            {
                pl->guiW = (uint32_t)std::lround(1280 * z), pl->guiH = (uint32_t)std::lround(940 * z);
                if (pl->gui)
                    tcgui::setSize(pl->gui, (int)w, (int)h);
                pl->markDirty();
            }
            return;
        }
        if (m.rfind("preset save ", 0) == 0)
        {
            const std::string n = cleanName(word(12));
            std::error_code ec;
            const fs::path dir = presetDir();
            if (n.empty() || dir.empty())
                return;
            fs::create_directories(dir, ec);
            std::ofstream f(dir / upath(n + ".ptpreset"), std::ios::binary);
            f << stateText(pl, false);
            pl->presetName = n;
            needInit = true;
            return;
        }
        if (m.rfind("preset load ", 0) == 0)
        {
            const std::string n = cleanName(word(12)); // v0.4.7: a name, never a path (save already cleaned it)
            if (n.empty())
                return;
            std::ifstream f(presetDir() / upath(n + ".ptpreset"), std::ios::binary);
            std::stringstream ss;
            ss << f.rdbuf();
            if (f && loadStateText(pl, ss.str()))
            {
                pl->presetName = n;
                fillForecast(pl, fcHash(n), std::atoi(ss.str().c_str() + 7) < 9); // a preset from before v0.4.5: fresh options; after: your four, gaps filled
                pl->snapTakePreset();
                if (pl->hostParams && pl->hostParams->rescan)
                    pl->hostParams->rescan(pl->host, CLAP_PARAM_RESCAN_VALUES | CLAP_PARAM_RESCAN_TEXT);
                pl->markDirty();
            }
            return;
        }
        if (m.rfind("preset delete ", 0) == 0)
        {
            std::error_code ec;
            const std::string n = cleanName(word(14)); // v0.4.7: a name, never a path
            if (!n.empty())
                fs::remove(presetDir() / upath(n + ".ptpreset"), ec);
            needInit = true;
            return;
        }
        if (m.rfind("preset factory ", 0) == 0)
        {
            const int k = std::atoi(m.c_str() + 15);
            if (k >= 0 && k < numAllPresets())
            {
                applyFactory(pl, k);
                if (pl->hostParams && pl->hostParams->rescan)
                    pl->hostParams->rescan(pl->host, CLAP_PARAM_RESCAN_VALUES | CLAP_PARAM_RESCAN_TEXT);
                pl->markDirty();
            }
            return;
        }
        if (m == "forecast new") // v0.4.3: another forecast from Today (slots 2-4)
        {
            static uint32_t roll = 0x9e3779b9u;
            roll = roll * 1664525u + 1013904223u + (uint32_t)std::chrono::steady_clock::now().time_since_epoch().count();
            fillForecast(pl, roll, true);
            pl->markDirty();
            return;
        }
        if (m == "preset init")
        {
            loadStateText(pl, "PATTER 10\n");
            fillForecast(pl, fcHash("Init"), false);
            pl->presetName.clear();
            pl->snapTakePreset();
            if (pl->hostParams && pl->hostParams->rescan)
                pl->hostParams->rescan(pl->host, CLAP_PARAM_RESCAN_VALUES | CLAP_PARAM_RESCAN_TEXT);
            pl->markDirty();
            return;
        }
        if (m == "midi default save")
        {
            std::error_code ec;
            fs::create_directories(upath(settingsDir()), ec);
            std::ofstream f(midiDefaultPath());
            f << pl->learn.save([](int i) { return paramDefs()[(size_t)i].id; });
            return;
        }
        if (m.rfind("open ", 0) == 0 && m.rfind("open https://", 0) == 0)
            return tcgui::openWeb(word(5));
    }
};
void Plugin::guiNeedsInit()
{
    if (bridge)
        bridge->needInit = true;
}
Plugin::GuiBridge *Plugin::ensureBridge()
{
    if (!bridge)
        bridge = new GuiBridge(this);
    return bridge;
}
void Plugin::deleteBridge()
{
    delete bridge;
    bridge = nullptr;
}
void plDestroy(const clap_plugin_t *p)
{
    auto *pl = self(p);
    if (pl->gui)
        tcgui::destroy(pl->gui);
    pl->deleteBridge();
    delete pl;
}

// ----- window (CLAP gui extension)
static constexpr uint32_t baseW = 1280, baseH = 940;
bool guiIsApiSupported(const clap_plugin_t *, const char *api, bool floating)
{
#if defined(__APPLE__)
    return !floating && api && !std::strcmp(api, CLAP_WINDOW_API_COCOA);
#elif defined(_WIN32)
    return !floating && api && !std::strcmp(api, CLAP_WINDOW_API_WIN32);
#else
    (void)api, (void)floating;
    return false;
#endif
}
bool guiPreferredApi(const clap_plugin_t *, const char **api, bool *floating)
{
#if defined(__APPLE__)
    *api = CLAP_WINDOW_API_COCOA, *floating = false;
    return true;
#elif defined(_WIN32)
    *api = CLAP_WINDOW_API_WIN32, *floating = false;
    return true;
#else
    (void)api, (void)floating;
    return false;
#endif
}
// The window never opens taller or wider than the screen (the bottom rows were off a laptop's screen at 1280 x 940)
static void fitToScreen(Plugin *pl)
{
    int w = 0, h = 0;
    if (!tcgui::screenRoom(w, h))
        return;
    const double z = std::min((double)pl->guiW / baseW, (double)pl->guiH / baseH);
    const double room = std::max(0.5, std::min(w / (baseW * pl->guiScale), h / (baseH * pl->guiScale)));
    if (z > room)
        pl->guiW = (uint32_t)std::floor(baseW * room), pl->guiH = (uint32_t)std::floor(baseH * room);
}
bool guiCreate(const clap_plugin_t *p, const char *api, bool floating)
{
    if (!guiIsApiSupported(p, api, floating))
        return false;
    auto *pl = self(p);
    if (pl->gui)
        return true;
    auto *b = pl->ensureBridge();
    b->needInit = true;
    fitToScreen(pl);
    pl->gui = tcgui::create(b, (int)std::lround(pl->guiW * pl->guiScale), (int)std::lround(pl->guiH * pl->guiScale));
    return pl->gui != nullptr;
}
void guiDestroy(const clap_plugin_t *p)
{
    auto *pl = self(p);
    if (pl->gui)
        tcgui::destroy(pl->gui);
    pl->gui = nullptr;
}
#if defined(_WIN32)
bool guiSetScale(const clap_plugin_t *p, double scale)
{
    auto *pl = self(p);
    pl->guiScale = std::clamp(scale, 0.5, 4.0);
    if (pl->gui) // hosts set the scale after create: the window takes the size guiGetSize now gives
    {
        fitToScreen(pl);
        tcgui::setSize(pl->gui, (int)std::lround(pl->guiW * pl->guiScale), (int)std::lround(pl->guiH * pl->guiScale));
    }
    return true;
}
#else
bool guiSetScale(const clap_plugin_t *, double) { return false; }
#endif
bool guiGetSize(const clap_plugin_t *p, uint32_t *w, uint32_t *h)
{
    auto *pl = self(p);
    *w = (uint32_t)std::lround(pl->guiW * pl->guiScale), *h = (uint32_t)std::lround(pl->guiH * pl->guiScale);
    return true;
}
bool guiCanResize(const clap_plugin_t *) { return true; }
bool guiResizeHints(const clap_plugin_t *, clap_gui_resize_hints_t *h)
{
    h->can_resize_horizontally = h->can_resize_vertically = true;
    h->preserve_aspect_ratio = true;
    h->aspect_ratio_width = baseW, h->aspect_ratio_height = baseH;
    return true;
}
bool guiAdjustSize(const clap_plugin_t *p, uint32_t *w, uint32_t *h)
{
    const double s = self(p)->guiScale, z = std::clamp(std::min((double)*w / (baseW * s), (double)*h / (baseH * s)), 0.5, 2.0);
    *w = (uint32_t)std::lround(baseW * z * s), *h = (uint32_t)std::lround(baseH * z * s);
    return true;
}
bool guiSetSize(const clap_plugin_t *p, uint32_t w, uint32_t h)
{
    auto *pl = self(p);
    pl->guiW = (uint32_t)std::lround(w / pl->guiScale), pl->guiH = (uint32_t)std::lround(h / pl->guiScale);
    if (pl->gui)
        tcgui::setSize(pl->gui, (int)w, (int)h);
    return true;
}
bool guiSetParent(const clap_plugin_t *p, const clap_window_t *win)
{
    auto *pl = self(p);
#if defined(_WIN32)
    return pl->gui && win && tcgui::setParent(pl->gui, win->win32);
#else
    return pl->gui && win && tcgui::setParent(pl->gui, win->cocoa);
#endif
}
bool guiSetTransient(const clap_plugin_t *, const clap_window_t *) { return false; }
void guiSuggestTitle(const clap_plugin_t *, const char *) {}
bool guiShow(const clap_plugin_t *p)
{
    if (self(p)->gui)
        tcgui::show(self(p)->gui, true);
    return self(p)->gui != nullptr;
}
bool guiHide(const clap_plugin_t *p)
{
    if (self(p)->gui)
        tcgui::show(self(p)->gui, false);
    return self(p)->gui != nullptr;
}
const clap_plugin_gui_t extGui = {guiIsApiSupported, guiPreferredApi, guiCreate, guiDestroy, guiSetScale, guiGetSize, guiCanResize, guiResizeHints,
                                  guiAdjustSize, guiSetSize, guiSetParent, guiSetTransient, guiSuggestTitle, guiShow, guiHide};

// ----- test hook: drives the window's bridge without a window (tests/pt_host_test.cpp)
struct TestBridge
{
    void (*send)(const clap_plugin_t *, const char *);
    const char *(*poll)(const clap_plugin_t *);
};
void tbSend(const clap_plugin_t *p, const char *m) { self(p)->ensureBridge()->onMessage(m); }
const char *tbPoll(const clap_plugin_t *p)
{
    auto *b = self(p)->ensureBridge();
    b->out = b->poll();
    return b->out.c_str();
}
const TestBridge extTestBridge = {tbSend, tbPoll};

const void *plExtension(const clap_plugin_t *, const char *id)
{
    if (!std::strcmp(id, CLAP_EXT_PARAMS))
        return &extParams;
    if (!std::strcmp(id, CLAP_EXT_STATE))
        return &extState;
    if (!std::strcmp(id, CLAP_EXT_AUDIO_PORTS))
        return &extPorts;
    if (!std::strcmp(id, CLAP_EXT_LATENCY))
        return &extLatency;
    if (!std::strcmp(id, CLAP_EXT_TAIL))
        return &extTail;
    if (!std::strcmp(id, CLAP_EXT_NOTE_PORTS))
        return &extNotePorts;
    if (!std::strcmp(id, CLAP_EXT_GUI) && tcgui::available())
        return &extGui;
    if (!std::strcmp(id, "com.otiskanno.patter/test-bridge"))
        return &extTestBridge;
    return nullptr;
}
void plMainThread(const clap_plugin_t *p) { self(p)->takeRecording(); }

const char *const features[] = {CLAP_PLUGIN_FEATURE_AUDIO_EFFECT, CLAP_PLUGIN_FEATURE_DELAY, CLAP_PLUGIN_FEATURE_PITCH_SHIFTER, CLAP_PLUGIN_FEATURE_STEREO, nullptr};
const clap_plugin_descriptor_t descriptor = {
    CLAP_VERSION_INIT, "com.otiskanno.patter", "Patter", "Otis Kanno", "", "", "", "0.5.0",
    "A tap delay for melodies: up to 32 taps, each with its own pitch (Crisp, Smooth or Spectral), level, pan, filter, length, chance and condition.",
    features,
};
uint32_t factoryCount(const clap_plugin_factory_t *) { return 1; }
const clap_plugin_descriptor_t *factoryDescriptor(const clap_plugin_factory_t *, uint32_t i) { return i == 0 ? &descriptor : nullptr; }
const clap_plugin_t *factoryCreate(const clap_plugin_factory_t *, const clap_host_t *host, const char *id)
{
    if (!host || !clap_version_is_compatible(host->clap_version) || !id || std::strcmp(id, descriptor.id))
        return nullptr;
    auto *pl = new Plugin();
    pl->host = host;
    pl->clap.desc = &descriptor;
    pl->clap.plugin_data = pl;
    pl->clap.init = plInit;
    pl->clap.destroy = plDestroy;
    pl->clap.activate = plActivate;
    pl->clap.deactivate = plDeactivate;
    pl->clap.start_processing = plStart;
    pl->clap.stop_processing = plStop;
    pl->clap.reset = plReset;
    pl->clap.process = plProcess;
    pl->clap.get_extension = plExtension;
    pl->clap.on_main_thread = plMainThread;
    return &pl->clap;
}
const clap_plugin_factory_t factory = {factoryCount, factoryDescriptor, factoryCreate};
bool entryInit(const char *)
{
    (void)paramDefs(), (void)paramIndex(), (void)factoryPatterns(), (void)condList();
    return true;
}
void entryDeinit() {}
const void *entryFactory(const char *id) { return std::strcmp(id, CLAP_PLUGIN_FACTORY_ID) ? nullptr : &factory; }
} // namespace

bool tcEntryInit(const char *path) { return entryInit(path); }
void tcEntryDeinit() { entryDeinit(); }
const void *tcEntryFactory(const char *id) { return entryFactory(id); }
#ifndef PT_SEPARATE_ENTRY
extern "C" CLAP_EXPORT const clap_plugin_entry_t clap_entry = {CLAP_VERSION_INIT, entryInit, entryDeinit, entryFactory};
#endif
