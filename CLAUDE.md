# Patter: design brief

A tap delay for making melodies. Each tap is an echo with its own pitch, so a single stab or phrase comes back
as a tune. Themed around rain: taps fall like drops, patterns are the rhythm of rain on a roof.

Built in the Gullay shell (same plugin layer, build, window, state, MIDI learn and tests), with a new engine.
Gullay stays as it is; nothing here changes Gullay.

## Identity
- Name: Patter. Folder: /Volumes/Mementos/Patter (its own git repo).
- CLAP id `com.otiskanno.patter`, AU manufacturer `OtKa`, AU subtype `Patr`, type `aumf` (takes MIDI).
- Formats: CLAP, VST3, AU on Mac (Apple Silicon and Intel); CLAP and VST3 on Windows; CLAP and VST3 on Linux.
- Licence: GPL v3 (it is built from Gullay / Three's Company code). Signalsmith Stretch and Signalsmith Linear
  are MIT: their licence text goes in NOTICES.md, THIRD_PARTY_LICENSES and the About page.

## The idea
- Up to 32 taps. Each tap is one step on a grid and one echo of the input: when it sounds is its delay.
- Each tap holds: on/off, time (step + micro-timing nudge), pitch (-24..+24 semitones, plus cents),
  pitch mode (Crisp or Smooth), level, pan, filter (type, cutoff, resonance), note length, chance,
  trig condition (1:2, 2:4, not 1:2, First, not First, ...).
- Patterns: Juba's 24 patterns to start from (with pitch 0), plus your own. Morph between patterns as Juba does.
- Making patterns:
  - Mouse: the pattern editor (Length, Grid, click to add a tap, drag for level), plus a pitch lane under it.
  - Tap pad: click in the rhythm (4, 8, 16 or 32 taps).
  - MIDI: play notes. When you play sets each tap's time, the key sets its pitch (relative to a Root note,
    default C3 = 0 st), velocity sets its level. Optional scale snap (Gullay's Hymn keys and scales).
- Feedback: the whole pattern repeats. Whether pitched taps climb on each repeat (shimmer) or stay put is a
  switch: "Climb" off by default. A gain limit and Runaway-style ceiling keep stacked shifts safe.

## Pitch: two modes per tap
### Crisp (default): sampler-style
- A tap is played the way a sampler plays a sample: its read head runs at ratio r = 2^(st/12 + cents/1200)
  through the delay buffer. No phase vocoder, so attacks stay sharp and the tone is clean.
- Grains are aligned to the music, not to a fixed window: a grain starts on each grid step of the pattern and
  on detected onsets (attacks), so each note's attack is played whole. Grains crossfade (short equal-power fade).
- Anti-aliasing: windowed-sinc reading whose cutoff follows 1/r when shifting up, so high shifts don't alias.
- The limit: shifting up reads faster than the buffer fills. A tap's delay must be at least (r - 1) x grain
  length (+12 st: one grain; +24 st: three grains). If not, the grain is shortened, and the editor shows it.
  Shifting down has no limit.
- Formants move with the pitch (higher = brighter, thinner; lower = darker), like a sampler.
- Cheap: 32 crisp taps should run easily on an older Intel Mac.

### Smooth (option): Signalsmith Stretch, in lanes
- N shared mono stretchers (compile-time, default 4) each feeding its own lane buffer; a Smooth tap reads the
  lane nearest its pitch. Keeps formants (voices, sustained pads), softens attacks a little.
- Latency: presetDefault (120 ms block, 30 ms interval) gives about 120 ms before a Smooth tap can sound (150 ms since
  v0.4.9, with split computation);
  subtracted from the tap's read time, not reported to the host. Smooth taps shorter than that are flagged.
- splitComputation: try it and measure (it adds one interval, 30 ms, of latency).
- Lanes run whenever any tap uses Smooth, so their buffers always hold history.

## From Gullay
- Plugin layer (gy_clap.cpp), clap-wrapper build, Windows CI, web window, state as versioned text
  ("PATTER 1"), presets, MIDI learn, host test and engine tests (no allocation on the audio path, CPU).
- Mod matrix and its sources (LFOs, Random, River and the rest), Sway, Tape (CHOW hysteresis: Drive, Sat,
  Bias), Memory rate (down-sampling, 5..44.1 kHz), the sst filters.
- Not brought over (can come later): Echoor, the reverbs, Shadow, Ancestors, Reshape, Spectral split.
  (The crusher came in v0.2.0; a resonator after Hymn's Tune in v0.3.0.)

## Hard constraints (from the Gullay brief)
- Real-time safe: no allocation, locks, logging or file I/O on the audio thread; allocate in activate.
- Every parameter automatable and modulatable; Gullay's UI conventions (double-click resets, shift-drag fine,
  right-click MIDI learn).
- State versioned from day one, with explicit migration for every later version.
- Small commits, Gullay's code style and folder layout (libs/ for libraries).

## Status: v0.1.0 (built 2026-11-27, all phases at once, at the user's request)
Built: the shell, the engine (32 taps, Crisp and Smooth, Repeat/Climb feedback, 8 slots with morph, per-tap filter,
length, chance, condition, nudge), the window, MIDI Record and Keys Transpose, the tap pad, mod matrix, Sway, Tape,
Memory rate, presets, Gullay's Snapshot sequencer (8 snapshots, 16 steps, chance, order, glide, variation,
blank steps; snapshots include the pattern slot), tests, Mac / Windows / Linux builds. Not yet profiled on the user's machines (phase 8).

Files: src/pt_engine.h (engine), src/pt_clap.cpp (plugin layer), gui/index.html (window; tools/embed_gui.py makes
src/pt_gui_html.h), src/pt_gui_mac.mm / pt_gui_win.cpp (web views, from Gullay), src/pt_midi.h (MIDI Learn, from
Gullay), src/pt_tape.h (CHOW tape, from Gullay), src/pt_tapo_tables.h (4ms patterns), tests/, tools/soundtest/.

Decisions made while building (revisit if they don't sound right):
- The taps read a mono buffer (the input summed); each tap is panned. The dry sound stays stereo.
- No plugin latency: every read is at least 64 samples behind the write head. Smooth's latency (5760 samples at
  48 kHz = 120 ms, presetDefault, no split computation) is taken off each Smooth tap's delay; closer taps play late
  and the window marks them.
- Smooth pitch is applied as sound is written, so a Smooth tap's pitch change is heard after its delay. Crisp pitch
  is applied as it is read, so it changes at once.
- Crisp grains: start on attacks (fast/slow envelope onset detector on what is written, 3 ms early, 1 ms fade in)
  and on the pattern's grid; seams inside held sounds are aligned (WSOLA, +-15 ms, sub-sample) with 12 ms
  equal-gain fades. Measured on a held tone: within 0.1 cent, 71-81 dB clean at every shift.
- A tap's gate: one window per cycle starting at its step; Length is the share it stays open; chance and
  conditions are decided per window; condition counts restart when the transport starts or the slot changes.
- Repeat feedback reads the buffer one cycle back (no climbing); Climb feeds the taps' sum back, scaled by
  1/sqrt(sum of levels squared), soft-limited.
- Per-tap data is pattern data (saved with the pattern), not host parameters; global controls are parameters.
- Snapshots were parameters only in v0.1-0.2 (as in Gullay); since v0.3.0 each also keeps its own pattern (see below).
  The playing pattern slot is a parameter. Excluded: the sequencer's own settings, MIDI, Clear, Sync, Tap Count, Record Quantize.
- State: "PATTER 1", parameters as "id value", patterns as "P"/"T" lines, snapshots as "SN" lines; migrateState() is where later versions
  convert older states.

## v0.2.0 (2026-11-27, from the user's first notes)
- Step (the pattern's grid) now changes the sound: taps keep their steps, so the note value rescales the pattern
  (Elektron's scale). Speed also works with Sync off.
- Layout like Gullay (1280 x 940, light cards, value pills): header, pattern, the parts (Echoes, Pitch,
  Pan & Space, Tap), the Filter row, page tabs (Character, Sway, Modulation, Snapshots, Time & MIDI), footer.
- Gullay's filters: every sst-filters model plus Z-Plane, Shape, Place (Out per tap / In / Loop), Cutoff (semitones
  re 440 Hz, as Gullay), Reso, Morph, Send, Mix. Out runs a filter per tap, four taps to an sst quad instance.
- Pan and 3D Space: Pan, Spread; Space (per-tap Height and Distance; Space Mix, Size, Orbit): interaural time
  (Woodworth), far-ear head shadow and level, pinna notch for height, darker back, distance as level and air.
- Character from Gullay: Tape, 16-bit memory, the crusher (Bits, Rate, Mix, Tilt, Noise, Smooth, Rate follows time)
  in Loop / Out (per tap) / In / Both, Memory rate, Three's Company's seven drives (per tap).
- Parameter locks: 12 lockable settings (Transpose, Depth, Drive, Bits, Grit Rate, Grit Mix, the filter's five,
  Sway), stored per tap; LOCK mode in the window. Smooth lanes are keyed by a tap's pitch and its Depth/Transpose locks.
- Sway is a raindrop per tap (clings, slides with gravity, catches, wanders; a new drop at the top), to Time,
  Pitch, Pan, Level, Tone; the Sway page draws the window.
- State "PATTER 2": tap lines add height, distance and locks; PATTER 1 states load unchanged (tests check it).

## v0.3.0 (2026-11-27, from the user's second notes; mockups approved first)
- Randomize and reset everywhere: every panel and page has a die (rolls it, How wild sets how far; shift: gently)
  and a reset; the Character page has Reset (Everything, Knobs only, This pattern, All patterns, Tap locks, Mod
  routes, Snapshots, Droplet, Space) and Randomize (Rhythm, Melody, Levels, Space, Filter, Locks, Droplet,
  Character; How wild; Keep in scale; Keep tap count); Undo (12 steps, in the window). A die by the presets rolls a sound.
- The filter menu: every model with its response drawn, a description of how it works and sounds, and its shapes
  as pictures; the row's picture follows Cutoff, Reso and Morph. The response is an approximation from the shape's
  type and slope (the window draws it; the engine is not asked).
- Pitch editing: the scale's rows shaded; a click in a tap's column moves its dot; scroll and arrow keys move by
  scale steps (shift: octave); a note palette; Draw (pencil) and Line; note names or semitones; the Tap card's
  note buttons. The window snaps pitches to the scale; the engine snaps too (tapPitch: tap and Transpose each
  land on the scale, then their sum; that fixed Dorian, whose fractional Transpose used to survive).
- The waveform of the last cycle behind the level lane (kWave = 128 peak bins of what is written, per cycle).
- Pitch, finer: Fine, Detune (taps alternately up and down), Glide (Crisp: 5-cent steps, time constant Glide/3),
  Grain (Crisp's seam fade, 4-80 ms, 12 by default as before), Keep formants (Smooth lanes' formant compensation).
- The Resonator (after Gullay's Tune): per tap at the tap's note above the Root (or fixed), String (damped
  Karplus-Strong, its damping filter's delay taken off the period), Modal (three band-pass modes, 1 : 2.756 : 5.404)
  or Comb; Decay is T60; a limiter and a DC blocker in the loop; Place Taps (per tap) or Loop (one in the repeats).
- Spectral, a third pitch mode (pt_spectral.h): STFT lanes (3 by default; Hann, hop N/4, N 1024/2048/4096 at
  48 kHz), phase-vocoder shift, Harmonize (each partial's frequency pulled onto the scale above the Root), Smear,
  Freeze (Hold, or Each cycle), Tilt, Sparkle, Gate, Width (Spectral taps spread). Latency N-1, taken off the
  tap's delay like Smooth. Lanes keyed by the tap's pitch (with Fine and Detune).
- Space: the umbrella (top view: drag where and how far; side view: a person under it, drag height), Head size
  (ITD scale), Shadow, Room (four early reflections per ear, crossed, darker), Air, Height offset, Orbit Sync
  (one turn per 1-16 bars, from the song position), Behind per tap (pan mirrored to the back).
- Droplet (was Sway; ids unchanged): the page is a window with a pane per lane; Gravity; Sync (Rate picks the
  cling time in note values); mod sources Droplet Slide / Fall / Drift, from each tap's own drop (routes to a
  tap's own settings move each tap separately: cutoff, reso, morph, drive, bits, grit, transpose, depth, Droplet,
  level, pan, height) or the average.
- Velocity: a click's height (Level lane) or fixed; TAP's hold length or fixed; MIDI Rec keeps it (as before);
  notes played in move Level, Cutoff, Drive, Distance, Feedback (curve Soft / Linear / Hard). Before any note,
  every echo is at full (noteVel 1).
- Snapshots keep their own pattern: engine slots 8-15 hold them; storing copies the playing slot's pattern,
  loading copies it back into the slot it came from, the sequencer plays slot 8+k. Steps grow Length when set past it.
- Presets: 17 factory presets (5 plain delays, 12 features), built in code (applyFactory), listed in the menu by group.
- Header Morph renamed Switch Glide (the crossfade between pattern slots; id 24 unchanged).
- State "PATTER 3": tap lines add Behind (after Distance); snapshots' own patterns as "P 8..15" lines. PATTER 2
  states: taps in front; each snapshot takes the pattern its Pattern knob named. PATTER 1 and 2 load (tests).
- New parameter ids 400-459 (the old ones never change). Install Patter.command and Push to GitHub.command for Finder.

## v0.3.1 (2026-11-27, end of night: filter and noise fixes)
- Filter knobs on a preset with no filter: touching Cutoff, Reso, Morph, Send or Mix while Filter is None picks
  Vintage Ladder (lowpass) in the window, so the knob is heard. 15 of the 17 presets ship with no filter.
- Cutoff locks move with the knob: a lock is where that tap sits with Cutoff at its default (24); the knob
  shifts every tap (eff = lock + knob - 24). Locked Steps' knob is 24 now, so it sounds as before. (Before, a
  locked tap ignored the knob, so the knob did nothing on Locked Steps.)
- Snapshot sequencer: a knob you move (window or host) while it plays a snapshot stays yours (snapHeld) until a
  preset or snapshot loads. (Before, Morphing Weather overwrote the filter knobs every block.)
- Spectral and Smooth lanes fade in over 960 samples when a lane starts (the click at Frozen Puddle's start).
- The dice and random sound never raise Grit Noise (NOROLL).
- Noise hunt (30 s per preset, 5 host variants: playing, stop/start, 44.1 kHz, odd blocks, re-activate at 96 kHz):
  every preset finite, no runaway noise; small clicks only at lane start (fixed), snapshot/pattern switches
  (Morphing Weather, 2nd-diff ~0.1) and re-activation (expected).

## v0.4.0 (2026-11-27, stage 1 of the v0.4 plan, built)
- Engine: Clarity Bits (id 150, was 16-bit Memory: 0 Clean, 1 16-bit, 2 12-bit = 2-pole 12 kHz then 12 bits with
  TPDF dither, every pass); Oversampling (460: Drive per tap through a 47-tap half-band FIR, 2x per stage, and the
  tape model's sub-steps); Ratchets per tap (TapData ratchet/rShape/rFade, a 375 ms ring per voice before its
  filter; Ratchets Each Cycle/How Many/Up To re-roll per window); Freeze (461-467: writes the loop back into the
  memory, 20 ms fades, length fixed when it freezes; random freeze per bar); Follower (470-479: Input / Sidechain /
  Both, channel, band, attack, release, gain, threshold, Smooth/Gate/Peak hold, invert; it is the Follower mod
  source now) and Duck (480-482, from the follower); Weather (490-512: applied in buildParams to the knobs' values;
  Drift a slow random walk per 1/4/8/16 bars; Chance spread is per tap in the engine, wChance); By semitone per
  tap (TapData chroma: its note stays off the scale, Transpose stays on it).
- Plugin: a second audio input, "Sidechain" (port id 2, stereo, not main); state PATTER 4 (tap lines add ratchet,
  shape, fade, chroma); window options saved as "O flats skin mode".
- Window: as section 1 of the plan below (header Undo/Reset/Weather/Freeze; Length/Step/Speed dropdowns; Pan &
  Space card gone; the wide Tap card; filter knobs beside the filter; one Character section; Follower tab; Spectral
  tab only while a tap is Spectral; Options; six skins x Light/Dark, every colour a CSS variable, canvases read CV).
- Not yet (stage 2): Modulation/LFOs as Gullay's, Droplet as Sway, Space in depth, the piano roll, TAP count-in,
  Follow the input, patterns as presets, dotted steps (the engine's grid is whole steps per beat), ratchet pitch
  (Up the scale / Down), Weather as a mod target, oversampling Grit and the filter, Smooth lanes keeping a
  by-semitone note off the scale.

## v0.5.0 (2026-12-17, public release review)
- Performance, same sound to the bit (v049_same_sound and 300 more random cases): steadyTap (a plain unpitched echo's
  block in vector loops), taps with no drive, grit or Space mixed in a plain loop, DriveSet (drive gains once a block),
  alignSeam's score4 (four offsets at once), Spectral's twiddles stage by stage. M3 Pro, 48 kHz, 64-sample blocks: 49
  presets 1.42 % -> 0.95 % of a core on average; not faster: Glass Choir and Frozen Puddle's worst blocks, the heaviest layout.
- DC blocker (5 Hz, per tap, before Drive Tone, Space and Climb) after the drives that leave an offset (driveMakesDc:
  Push, Fuzz, Rectify, Fold with Symmetry); fades out when they stop. Every factory preset unchanged.
- Window layout: the header always fits (the preset name takes what is left; Clear used to stick out of it); the window
  never opens, or grows with Size, past the screen (tcgui::screenRoom, fitToScreen: a laptop's 949 points cut off the
  bottom rows of 940 plus the host's title bar); centred in a host window of another shape. Cards use their space: larger
  knobs on Character, Resonator and Time, the Tap card lists the pattern's taps while none is picked, Space's table beside
  the knobs, the filter's picture takes the spare width. v047_window_layout.js now checks the header, filter, tabs and
  footer rows too, and every page with all settings at their top and bottom (its one line about Weather's x is a scrolled list).
- The version is in CMakeLists.txt and twice in pt_clap.cpp (pluginVersion, the descriptor). "test build" labels removed.

## v0.4.9 (2026-12-01, strict test pass for Mac and Windows: vst-starter-kit's skills and validators)
Tested with Steinberg's VST3 validator (47 + 537 extensive, all pass), the kit's plugincheck (VST3), ASan/UBSan and
TSan over every test program, and a new strict host test (tools/tests-extra/v049_strict.cpp). Every factory preset,
pattern preset and 24 random settings sound identical to v0.4.8 (v049_same_sound.cpp; one random case differs by 1.2e-4
from the Smooth change below, and Clear cases by rounding noise only).
- State load calls params rescan (VALUES | TEXT): through clap-wrapper a VST3 host kept the old values and sent them
  back (plugincheck: 366 of 412 settings did not survive save and reload).
- Stepped settings are stored as whole steps (storedValue: host events, setValue, state). clap-wrapper sends a VST3
  host's value unrounded (5.5) but reports it back floored (5); Patter played and showed 6: after a reload the host
  showed, and sent back, the step below.
- Tail: CLAP tail extension, infinite (UINT32_MAX), never announced as changed (clap-wrapper's tail_changed restarts a
  VST3 plugin, from the audio thread, which clears the echoes). The VST3 had reported no tail.
- Clear and host reset (clap-wrapper resets on every setProcessing(false)): Engine::clearAudio no longer zeroes
  ~20 MB (48 kHz) to ~150 MB (192 kHz) on the audio thread (a 21 ms stall at 192 kHz). bufFrom gates the main buffer's
  reads (at(), sincRead's fast path), the lanes' validFrom, the ratchet rings' rWritten and the resonators' fresh
  count: older samples read as silence, exactly as zeroed buffers. Engine::reset (prepare) still zeroes everything.
  Idle Smooth lanes are not reset at Clear (a lane resets its stretcher when it is next given a key).
- Smooth lanes: Signalsmith presetDefault(1, sr, true): split computation spreads each 30 ms interval's spectral
  work (Glass Choir at 64-sample blocks: worst block 151 % -> 19 %). Latency 7200 samples at 48 kHz (150 ms, was
  120 ms), taken off the tap's delay as before; output otherwise bit-identical.
- alignSeam reads the old grain once per seam (seamA), not once per offset tried; a silent old grain returns lo at
  once (what the full search gave). Same result; a long Grain on a busy pattern: worst block 115 % -> 30 %.
- Host events: one SPSC queue per writer (qMain: the window; qAudio: process and flush, chosen by tAudioSide), drained
  together. One queue had two writers (the window, and Clear springing back / MIDI Learn on the audio thread).
- Pattern seqlock: an acquire fence between the copy and the second seq load (ARM could pass a torn copy).
- clap-validator 0.4.1 (5 failures, all momentary settings): Clear now springs back in params flush as in process
  (it fires and returns to Off either way); MIDI Record is hidden and not automatable (it is not saved: reopened
  armed, the first note would replace the pattern), so hosts and the validator leave it alone. v049_strict checks
  both (flush vs process; flush, save, load, save: same values and bytes).
- The drawn LFO curves start as the default in the constructor (they were empty until activate: a state saved before
  activation had "C k 0", which loads as the default, so saving again gave other bytes; clap-validator's
  state-reproducibility-binary runs without activating). v049_strict section 4c checks it that way.
- HalfBand::even and Engine::shapeTables: built once by a function-local static (thread-safe), from prepare.
- Windows window: class registered with Patter's own module handle under a per-module name (PatterWebHost_<address>),
  unregistered when the last window closes (it was registered under the host's .exe and never unregistered).
- Tests: v049_strict (allocation inside process, finite output, host calls from the right thread, rescan after
  load, tail, 22.05-384 kHz and blocks 1-8192, 0-sample calls, per-setting CPU cost, Clear/reset cost, automation load,
  two writers; sections by letter for profiling), v049_same_sound (two builds, same cases). Both build with PT_TESTS.
- Windows CI (build.yml): pushes to main and v*-test; strict test, pluginval strictness 10 (4 rates, 7 block sizes)
  and with the window, the VST3 validator (built from the SDK clap-wrapper fetches), clap-validator; logs in the zip.
- tools/test-mac.sh: builds CLAP and VST3 (arm64 + x86_64) in ~/Library/Caches/PatterBuild, runs the tests (and the
  x86_64 half under Rosetta), compares the sound with build/mac-all, runs pluginval, clap-validator and the kit's
  plugincheck, checks signatures, installs CLAP and VST3 (keeping the previous ones), writes build/test-results-v*/.
- Measured (x86-64, this build): at 64-sample blocks every factory preset's worst block is under 60 % (Dorian Steps,
  Ringing Gutters highest); Clear 4-9 % (48 kHz), 19-30 % (192 kHz); automation (a value every 16 samples) ~3 % mean.
  Not changed: Spectral lanes compute their frames in the same block (Frozen Puddle ~40 % worst at 64); staggering
  them would change the sound. Extreme random settings with many pitch-modulated Crisp taps can reach ~90 % of a
  128-sample block now and then.
- Known, not changed: the macOS window's Objective-C class names carry the build's timestamp, the same in the CLAP
  and the VST3 of one build; with both loaded in one process the runtime uses one class for both (harmless unless
  one binary is unloaded while the other's window is open).
- Old test programs: v043_forecast expects the v0.4.4 Forecast (replaced by Chance of in v0.4.5); v046_filters'
  first mode measures Loop over the whole output (its second mode, argv[2], is the one that holds). Both as in v0.4.8.

## v0.4.8 (2026-11-29, beta for GitHub)
- alignSeam (Crisp seam search) stepped in samples, so at 192 kHz it did 4x the steps of 4x the length (16x the
  work): Droplet -> Transpose or any pitch modulation at 192 kHz ran 1.55x real time. It now steps in time
  (q = round(sr / 48000)): 0.38x at 192 kHz. At 48 kHz q = 1, the same code (noise sweep identical to v0.4.7);
  96 / 192 kHz pitch accuracy unchanged (100 %, 98 % at +24 st / 80 ms).
- Space directions for the factory presets: since v0.4.2 the engine places a tap by its angle, but the factory
  presets (and factory patterns) only set pan / rear, which only old states converted (in loadStateText). So with
  Space on every factory tap sat at 0 deg (Around Your Head: all six ahead). placeFromPan() (pt_engine.h) sets angle
  from pan and rear for taps still at angle 0 / Static, on factoryPatterns() and at the end of applyFactory. Noise
  sweep: only preset 9 changed.
- .gitignore: _backups/, _update/, *.tgz, mockups; push.sh untracks any that were committed before, and while
  nothing has been pushed (one commit) folds into it, so the old builds are never uploaded.
- Windows build (never run yet; the repo had not been pushed): tests/pt_host_test.cpp included windows.h without
  NOMINMAX (Gullay's has it), so std::min / std::max broke the CI build; fixed, plus its own <algorithm>, <cstdint>,
  <cstdlib>. The engine tests' CPU check is 1.0x real time when CI is set (GitHub runners), 0.6x elsewhere.
  pt_gui_win.cpp is Gullay's unchanged (which ships on Windows). Unchecked on Windows: Ctrl+Z reaching the page
  inside a host, and the window's layout with Segoe UI.
- Website: docs/index.html (GitHub Pages from main /docs; Gullay's site's layout, Patter's Rain skin colours,
  Instrument Sans + Atkinson Hyperlegible, rain canvas behind the hero, the name's echoes fall). Screenshots in
  docs/images from the real window (headless: /tmp/gd guidump + shots.sh). build-all-mac.sh writes
  downloads/Patter-v<ver>-mac.zip; build.yml (run by hand) commits downloads/Patter-v<ver>-windows.zip.

## v0.4.7 (2026-11-28, the bug hunt)
- Crisp, pitched up with a long Grain on a short tap: even a fresh grain lacked room for a whole seam, so tooClose
  fired every sample (a new grain and a seam search per sample: ~45x real time at +24 st, Grain 80 ms). The seam
  now shortens to what fits (fs) and never restarts within fs/2. +24 st / 80 ms now 0.13x and cleaner (98 % at
  the right pitch, was 87 %). Normal settings sound as v0.4.6 (noise sweep identical).
- Thread safety: the window's meters (bpm, follower, sidechain) read the audio thread's values: now copies
  published once a block (shownBpm, shownFol, shownFolIn, shownSc); chanceSeedBit atomic. The pattern handoff
  (setPattern) is a seqlock; ThreadSanitizer reports it, it is safe.
- preset load / delete clean the name like save (a name, never a path).
- Window: dark skins' header bars (light colours) take dark text (--fg/--bgc per bar, barStyle(); threshold
  luminance 0.3), the selected mode button was white on white; the lock colour's text too (--onlock); out-of-scale
  notes var(--dim) (var(--faint) vanished in Thunder dark); Droplet panes fit (two grid rows; the second ran under
  the footer); Follower Listens To fits (Channel and the cuts on one row; the card ran over); Weather row names 100 px.
- Tests (tools/tests-extra/v047_*): random/extreme settings at 44.1-192 kHz and blocks 1-4096 (timed: none over 3x
  real time); state round trip on every preset, garbled states, random messages, activate cycles; threads
  (TSAN); pitch-up quality; window layout and contrast for every page, skin and mode.

## v0.4.6 (2026-11-28)
- The filter test (tools/tests-extra/v046_filters.cpp): every model and shape (201) against none, by band levels
  (only the all-pass shapes, Comb Bipolar at Morph 50 % and two subtle ones change < 3 dB); a low-pass at Out and In
  darkens every preset; Loop darkens every preset's repeats (measured after the first pass); Cutoff; with each
  Chance option. The engine's Filter was right everywhere: what did not respond were the taps' own filters
  (TapData filt/cutoff/reso; Tapographic and Juba patterns, Sleet), which ignored the Filter's knobs.
- Tap Filters (933: As made, Follow the Filter, Off; default Follow; states before PATTER 10 get As made): Follow
  shifts each tap's filter by the Filter Cutoff (its lock, if any) minus 24 semitones; Off skips them. Window: the
  Filter row's chip (count, mode, clear). State PATTER 10.
- filterMenu: compact (300 px: picture, one line, the list with shape counts); a pick closes it.

## v0.4.5 (2026-11-28)
- Chance of replaces the Forecast: idPattern "Chance Of" 0-4 (As made, Sleet, Ice, Hail, Snow; slots 0-4, 5-7
  hidden); Chance % (932, default 70 %). makeChance (pt_clap.cpp): Sleet pellet pairs on the grid, per-tap filters
  (LP/BP, golden-ratio zig-zag around 600-2400 Hz, reso .35); Ice nudge ramp .12-.45, a slip every 3rd tap (a
  scale step), length .6, a slipped extra for sparse presets; Hail Euclid fill k+max(2,k/2), ratchets 3-4 slowing
  down on up to 3, length .25, hard L/R, Drive locks .3-.6, the first two Bits 9 + Grit Mix .5; Snow every other
  tap, the lowest -12, Smooth, length 1, level x.7, distance >= .75, height .5. Factory presets: all four forced
  (their own second patterns live in their snapshots); user presets PATTER < 9: all four; State PATTER 9.
- The roll (audio thread): chanceTick each block: a new pass (cyclePos wraps) or a new choice rolls chancePlay;
  chanceMood (only when no snapshot pattern overrides): Sleet random freeze (>= 30 %, eighths); Ice LFO 1 rate
  x1.5 or /1.5, Bounce or S&H, Fine at 25 % if LFO 1 has no target, glide >= 140 ms; Snow High Cut x.4, Room +.3,
  Feedback +.1, Droplet Rate -.2. upd "slot" = chosen (the window edits it), "play" = this pass (the dot).
- Follow: Sleet..Snow in turn, or with the Weather (0-20 % as made).
- Droplet panes fall at the engine's speed (Rate 0.02-2.56 Hz, Sync bars at the tempo, Speed Spread per tap).
- Tests: tools/tests-extra/v045_chance_of.cpp (every preset: each option changes all its taps and has its own
  signature; the % at 0/50/100; Follow; Snow darker; a new roll).

## v0.4.4 (2026-11-28)
- Forecast: idPattern is "Forecast" (0-3, text Today/Showers/Front/Storm); kSlots stays 8 inside (5-8 hidden, kept).
  makeForecast/fillForecast (pt_clap.cpp, before applyFactory): seed fcHash(preset name); Showers = Euclid(k or k+1)
  rotated; Front = Showers rhythm, melody inverted/retrograde/rotated (or pans and accents if unpitched), 1-2 chances;
  Storm = Euclid(max(k+2, 1.75k)), every 3rd an octave, 1-2 ratchets. Filled on Init, fresh instance (plInit),
  factory and pattern presets, and user presets (PATTER <8: all three; >=8: empty slots only); "forecast new" rolls.
  defaultPatterns: slot 0 only. State PATTER 8.
- Pattern presets: factory index >= numFactoryPresets loads factoryPatterns()[j] as Today with Init's sound; groups
  Rain patterns / Tapographic / Juba (window: a sub-list each).
- Follow the Forecast (931: Off, 4/8/16 bars, With the Weather): slot from songBeats in buildParams; process checks
  each block and marks dirty when the slot comes round; upd "slot" = slotNow.
- Pitch On (930): P.pitchOff zeroes st in Crisp, Smooth lanes and Spectral.
- Tap Count gains "As the pattern" (4, the default): patN[] atomics for MIDI Record; window tapNeed(). Count-in:
  songRunning() (beats moved in 400 ms), else its own clock; ciLoop on setTimeout (rAF stops when covered).
- Space: selectTap no longer rebuilds the page (the canvas was replaced mid-drag); .parts min-height 212 px (the
  page jumped 30 px on the first selection); spR offset by SP_HEAD (0.5 m outside the head); SP_RIM 40.
- Tests: tools/tests-extra/v043_space_sound.cpp, v043_forecast.cpp (forecast, follow, pitch off).

## v0.4.3 (2026-11-28)
- Undo (window): snapState (params, pats, curves); a gesture (pointerdown/keydown/wheel, capture) arms a picture and
  its first state-changing post (set, pat, curve, copy, taps, preset load/factory/init, factory, reset, snap recall)
  files it; 64 steps, redo stack. Cmd/Ctrl+Z, Shift+Cmd+Z / Ctrl+Y; pt_gui_mac.mm performKeyEquivalent routes Cmd+Z
  to the page when Patter has focus.
- Mod source 8 Weather (SrcWeather, unipolar). Weather page "Your own" = routes from Weather.
- Droplet n Direction (900+k: Both, Only up, Only down); Weather Way (910+k: usual, other, both = a slow swing).
  Weather's nine now clamp both ways.
- Init: no droplet targets, amounts 0. State PATTER 7; legacyDroplets() gives states before 7 (and the factory
  presets) targets 1-5 and amounts .6/.3/.3/.2/.2 for whatever the state did not save.
- Character: Drive Tone (920, tilt at 1.2 kHz after the drive), Fuzz Bias 921, Fold Symmetry 922, Rectify Half/Full
  923, Crush Bits 924 (a ceiling under Drive's own), 16-bit Headroom 926 (dB), 12-bit Roll-off 927, Grain 928
  (dither 4 LSB x). Defaults reproduce v0.4.2 exactly (tools/tests-extra/v043_character.cpp).
- Window: Resonator its own tab (pageResonator, drawRes); Pitch card 3x2 knobs + resChip; Character four cards
  (modeKnobs); Weather picture (drawWeather, wxLoop over canvas.wx); Droplet panes fall (drawWindow) with wayPick;
  Space drag paints only the views (spDragPaint), readouts instead of steppers; Roll in the ⋯ menu.

## v0.4.2 (2026-11-28, the rest of the v0.4 plan)
- Space: TapData angle (degrees, its own; from pan and Behind for older states), width (M/S after the 3D),
  move (Static, Orbit, Swing, Rise, Approach) with mSpeed (0.05-2 Hz) and mRange; Distance law (580: Real 1/r from
  1 m, Gentle as before, Flat), Doppler (581: the delay grows by distance / 343 m/s), Front/Back (582), Room Size
  (583) and Damping (584) in Room::tick. Distance 0..1 = 0.5-20 m (log). Tap line v6 adds the five fields.
- TAP count-in (590-593; the window counts with the song's beats from upd, records beat offsets, builds the taps;
  "metro 1/0" turns on the engine's click: 1.5 kHz, 2.2 kHz on the bar).
- LFO Steps (shape 10; 800 + 30 k: Steps, Step Glide, Step Scale, Step 1-16; quantized on a 24-semitone scale).
- Follow: the engine listens when "follow 1" (Goertzel on C3-B6 at a quarter rate, 4096-sample frames, pitch-class
  energy; attacks from a fast/slow envelope); the plugin picks the key (Krumhansl-Kessler) and tempo (attack gaps
  folded into 70-180) for the window ("follow" in upd). Keep following and related keys run in the window.
- Patterns as presets (the preset menu's Patterns section loads into the edited slot); Start from removed.
- PatternData.grid is a float now (dotted: 4/3, 8/3). State PATTER 6.

## v0.4.1 (2026-11-28, from the user's notes on v0.4.0)
- Modulation as Gullay's: 3 LFOs (shapes Drawn, Sine, Triangle, Ramp, Square, Pump, Swell, Bounce, Stairs, S&H; a
  drawn curve per LFO, 2..32 points with bends, rendered to a 512-point table, double-buffered; state "C k n x y t";
  window "curve k n ..."), Sync/Free, Phase, Smooth, Droplet (the shared droplet pushes its phase), Output
  Bipolar/Unipolar, its own Target and Amount; 16 routes (Mod 9-16 at ids 600+), each with Swing (+3: as the source,
  both ways, one way); a depth knob per source (760-766). Sources: None, LFO 1, LFO 2, Random, Follower, Mod wheel,
  Velocity, LFO 3 (the raindrop sources went). Targets add Weather and Duck Amount (Weather is applied in the engine
  now, so it can be modulated). Ids: LFO 3 at 700 (+0..3), the LFOs' new settings at 710 + 10 k.
- Droplet = Gullay's Sway per tap: Rate (0.02-2.56 Hz) or Sync Rate (bars), Smooth/Stepped (8 steps a cycle, Slew),
  Follow, Depth, Speed spread (each tap's rate x 2^(±spread)), Share (blend with the shared movement); seven droplets,
  each a destination (dropDestNames) and a bipolar amount (Droplet 1-5 Amount reuse the old "Droplet to ..." ids).
- The window: right-click a knob lists its routes and "+ Modulate with" a source (a free slot, amount 0) and enters
  the depth dial (drag sets the route's amount; banner; Esc/Done); rings show route depths. Tabs: Character, Piano
  roll, Space, Weather, Droplet, LFOs, Modulation, Follower, Snapshots, Spectral (only while a tap is Spectral),
  Time & MIDI. The piano roll: Key or Semitone rows, blocks, drag, length, velocity strip.
- State PATTER 5: older states map LFO shapes (Sine..Square, Drift -> Sine), drop raindrop sources, Droplet Smooth.

## v0.4 plan (the approved mockups, canvas https://claude.ai/artifact/RYgQ2SQAJ8MwchnomUt578; none built yet)
1. Main: ⚄ in every section; Save, ↶ Undo, ↺ Reset at the top only; Reset/Randomize cards gone. Pattern title
   row: PATTERN ⚄, then dropdowns Length (¼ ½ 1 2 3 4 8 bars, 5/4, 7/8), Step (1/4..1/64 with T and D), Speed
   (¼x-4x), a step count; Notes (the one key/scale control), ● Follow, TAP, MIDI Rec. No separate timing row, no
   Swing at the top (Swing lives on the Time & MIDI page), no "patterns are presets" note; the taps lane is
   taller (182 px). Filter row:
   model, shape, a live picture that follows all five knobs, then Cutoff, Reso, Morph (greyed when unused),
   Send, Mix next to it, Place last. One CHARACTER section: Clarity (Clean/16-bit, Rate; was Memory), Grit, Tape (its only
   switch), Drive. Tabs: Character, Space, LFOs, Droplet, Follower,
   Modulation, Snapshots, Time & MIDI. Echoes card: Mix, Feedback, Climb, Low Cut, High Cut (Duck is on Follower).
   Pan & Space card removed from the main window (the Space page does all placing and panning). The Tap card
   takes its space with its own controls, larger: Edit by Key/Semitone, bigger ▴▾ and note, the note buttons
   across the whole width (7 in Key, all 12 in Semitone), Cents, Level, and Ratchet (item 11). −8va/+8va removed.
   Keep the rest of the main window exactly as approved; add nothing that wasn't asked for.
   ⚙ Options (footer, beside "test build"; opens a panel): Switch Glide (0-2000 ms, the fade between pattern
   slots; out of the header), Oversampling Off / 2x / 4x (default Off; Drive, Grit, Tape and the filter run 2x or
   4x inside), Note names Sharps (C♯) / Flats (D♭), used everywhere notes are named; Skin (board 13). Options are saved with the
   plugin's settings, not presets (Switch Glide stays a parameter, so automation still works).
   Key and scale have one home: Notes in the pattern bar (with ● Follow); the Pitch card's scale menu is gone.
   Tap card: the knob for a tap's own cents is labelled "Fine (this tap)" (Pitch's Fine moves every tap; they add).
   The tap's note shows what you hear too: "+7 · A, you hear C (Transpose +3)", and the header "→ sounds C".
   Character fits its card: each part is a header row (name, ⚄, its switches) over its knobs; the notes are
   tooltips.  Nothing may run past the window edge.
2. Filter menu: pictures and descriptions (as v0.3).
3. Pitch: a light piano roll (keyboard column; Key mode shows scale rows only, Semitone 12 rows with the scale
   shaded; blocks with names; drag note/step, drag the right edge for length; click to add, double-click to
   delete, scroll to step, shift an octave; velocity lane; range; ⚄ melody).
4. Space: top view with 1/4/20 m rings (angle, distance; snap Off/15/30°; width wedge), elevation arc; per tap
   Angle, Elevation, Distance, Width with ±, Copy/Paste, Mirror, ⚄; Moves Static/Orbit/Swing/Rise/Approach with
   Speed and Range; a table of every tap; Room & listener: Space Mix, Room Size, Reflections, Damping, Head Size,
   Shadow, Front/Back, Air, Distance law Real/Gentle/Flat, Doppler. Independent of the other tap settings.
5. Droplet works like Gullay's Sway (slow LFOs whose rates never line up, one set per tap): amount, Free/Sync,
   Rate, Slew, Smooth/Stepped, Follow, Depth; seven droplets, each with a destination and amount you pick; per
   tap Speed spread and Share. The raindrop mod sources go.
6. Presets: factory sounds plus pattern presets (8 melodies, Tapo A1-C6, Juba 6), My presets; no preset uses
   Grit Noise; the snapshots card.
7. Spectral options only while Spectral is the mode; the Velocity card.
8. TAP count-in: Off / 1 / 2 bars; record for the pattern or until the tap count; snap; click; Arm → Count → Tap.
9. Modulation as Gullay's: a depth knob per source (LFO 1-3, Random, Follower, Wheel, Velocity), 16 routes in two
   columns (source, target, amount →/↔, meter, ⚄, copy/paste), ⚄ for the matrix; no target menu card.
10. LFOs as Gullay's: three, drawn curves (Invert/Reverse/Mirror/Flatten, Randomize), shapes Drawn, Sine,
    Triangle, Ramp, Square, Pump, Swell, Bounce, Stairs, S&H, Steps; Sync/Free, Rate, Phase, Smooth, Droplet;
    Bipolar/Unipolar; Target; Amount.
11. New features (board 11; the main window gets a Weather knob and ❄ Freeze in the header, Duck in Echoes,
    ● Follow by Notes in the pattern bar, Ratchet in the Tap card):
    - Weather: one macro, Clear / Drizzle / Shower / Storm, moving Feedback, Droplet, Chance spread (each tap's
      chance down by a different amount), Taps spread, Grit Mix, Room, Cutoff (down), Detune, Tape drive, each by
      its own depth (drag; click a name to leave it out) from the preset's values; Curve Gentle/Even/Quick; a mod
      target; at Clear the preset is unchanged; the dice never touch it; presets save depths and position.
    - Follow the input: Listen for 4 / 8 bars / until stopped; key (chroma profile, confidence and a second
      guess) and tempo (from attacks, used only with Sync off); Set Root & Scale, Set Free tempo, Keep following
      (changes at the next bar). Listens to the input, not the echoes.
    - Ratchets per tap: Off, 2x, 3x, 4x, 8x inside the tap's step; Shape Even / Speeding up / Slowing down; Fade;
      Pitch Same / Up the scale / Down; chance and conditions decide the whole roll; ticks on the pattern.
    - Freeze: header button, Hold or Latch, MIDI-learnable; Length the cycle / 1 bar / 1 beat / 1/8; stops writing
      to the memory and loops it; taps keep playing it with their pitch, filter and place; dry passes or muted;
      20 ms fades.
    - Duck: Amount, Release Fast/Medium/Slow/Very slow; lives on the Follower tab and uses the follower (12).
    - ⚄ options (all but Duck), each with its own fine tuning:
      Weather: Roll (Depths / Which move / Both, How wild); Drift, a slow random walk around the knob (Range ±,
      every 1/4/8/16 bars, glide); always keeps Feedback under 90 % and Grit Noise off.
      Follow: a related key (from Relative, Fifth up, Fourth up, Parallel, Neighbour modes, each on or off);
      On its own: a new related key every 4/8/16 bars, back home after.
      Ratchets: roll across the pattern (How many taps %, Up to 2x/4x/8x; Fixed, or New every cycle with that
      chance per tap; rolls shape and pitch too).
      Freeze: Random freeze (Chance per bar, Holds 1 / 1-2 / 1-4 bars, Lengths to pick from); a 16-bar strip
      shows when it freezes.
12. Follower tab (board 12): Listens to Input / Sidechain (DAW) / Both (the louder). Sidechain = the plugin's
    second (aux) input bus, shown as connected or not; Channel L+R / Left / Right / Side; detector Low cut and
    High cut (key from the kick or the hats); Attack, Release, Gain, Threshold; Mode Smooth / Gate / Peak hold;
    Output rises or falls when loud; the curve drawn live over what it hears. Where it goes: the Follower's mod
    routes (the same as in Modulation; + Route). Duck (moved here): On, Amount, Release; driven by this follower.
13. Skins (board 13, chosen in Options; a window setting, not saved in presets): six distinct skins, each with
    a Light and a Dark version: Rain (steel blue, current), Moss (greens), Thunder (graphite + lightning yellow),
    Dusk (violet and plum), Sea Glass (aqua + coral), Petrichor (warm stone and clay). Options: Mode Light / Dark
    / Follow the system. Each is one set of colour variables: bg, card, line, ink, mute, echo, pitch, tap, drop,
    hi, pill, lane, wave (values in Themes.dc.html). The window's CSS must use variables only.
14. Character: "Memory" is renamed "Clarity" (Clean / 16-bit and Rate).
After building v0.4: run the noise test again (/tmp/nz tools: nz.cpp, nz2.cpp; filter test ft2.cpp).

## Phases (stop after each for testing)
0. Sound test: offline renders (WAV) of Crisp against Gullay's current shifter and, once the library is in
   libs/, against Smooth. Listen in Bitwig and choose grain rules before building.
1. Shell: Patter builds and loads in Bitwig (CLAP/VST3/AU), passes audio, saves state, empty window.
2. Engine: 32 taps, float buffer, patterns from Juba, morph, feedback, Crisp pitch. Tests.
3. Window: pattern editor with pitch lane, tap pad, pattern drawings, rain theme.
4. MIDI tapping, Root, scale snap.
5. Smooth mode (Signalsmith lanes).
6. Per-tap filter, chance, trig conditions, micro-timing, note length.
7. Mod matrix, Sway, Tape, Memory rate.
8. Profiling: CPU per lane count (1, 4, 8, 32 stretchers), worst block time, RAM, with and without split
   computation, on M1 and the oldest Intel machine.

## Testing
- DAW: Bitwig. Machine: M1 Mac first; older Intel Macs, Windows and Linux before release.
- Each phase: builds without new warnings, tests pass, and a note on exactly what to listen for.
