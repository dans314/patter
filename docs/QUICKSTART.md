# Patter quick start (v0.5.0)

Patter is a tap delay for melodies. Every echo ("tap", drawn as a raindrop) has its own pitch, so one stab
comes back as a tune.

## Install from the download (Mac or Windows)

Get the zip from the website, https://dans314.github.io/patter/ (or `downloads/` in this repo), and unzip it.

- **Mac:** open Terminal and paste:

  ```sh
  cd ~/Downloads/Patter-v0.5.0-mac && \
  mkdir -p ~/Library/Audio/Plug-Ins/{CLAP,VST3,Components} && \
  cp -R Patter.clap ~/Library/Audio/Plug-Ins/CLAP/ && \
  cp -R Patter.vst3 ~/Library/Audio/Plug-Ins/VST3/ && \
  cp -R Patter.component ~/Library/Audio/Plug-Ins/Components/ && \
  xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/CLAP/Patter.clap ~/Library/Audio/Plug-Ins/VST3/Patter.vst3 ~/Library/Audio/Plug-Ins/Components/Patter.component
  ```

  If you unzipped it somewhere other than Downloads, change the first line to that folder.
- **Windows:** copy `Patter.clap` into `C:\Program Files\Common Files\CLAP\` and the `Patter.vst3` folder into
  `C:\Program Files\Common Files\VST3\`.

Rescan plug-ins in your DAW (Bitwig: Settings > Locations), add **Patter**, and check the footer reads **v0.5.0**.

## Install from the source (Mac)

Double-click **Install Patter.command** in the Patter folder (or, in Terminal: `sh install.sh`). It needs
`brew install cmake`; the first build downloads the SDKs; it runs the tests first, then installs the CLAP, VST3
and AU. In Bitwig: Settings > Locations > rescan, then add **Patter (CLAP)** to a track.

To save your work to GitHub: double-click **Push to GitHub.command** (or `sh push.sh "what changed"`).

## First sound

1. Put Patter on a synth or a vocal and play one short note. Pattern 1 ("Minor cascade") answers with eight
   echoes, a half beat apart.
2. The preset menu (top right) has 17 factory presets: five plain delays (Quarter Echo, Dotted Eighth, Ping Pong,
   Slapback, Warm Tape Echo) and twelve that each show one idea (Rain on the Pane, Dorian Steps, Glass Choir,
   Climbing Stairs, Around Your Head, Locked Steps, Broken Radio, Maybe Rain, Morphing Weather, Vowel Drops,
   Ringing Gutters, Frozen Puddle). ‹ › step through them; ⚄ beside them rolls a random sound.
3. Pattern slots 1-8 hold different patterns. Click one to play it (Switch Glide sets the crossfade).
   Start from loads any factory pattern into the slot you're editing.

## The window

Top to bottom: the header (pattern slots, Switch Glide, presets, ⚄, Save, Clear), the pattern, the four parts
(Echoes, Pitch with the Resonator, Pan & Space, the selected Tap), the Filter row, the pages (Character, Space,
Droplet, Modulation, Snapshots, Spectral, Time, MIDI & Velocity), and the footer (click the version for the credits).

Every panel and page has **⚄** (randomize it; shift-click for a gentle nudge) and **↺** (reset it).
Double-click any knob to reset just that knob.

## The pattern

- **Level lane (top):** click an empty step to add a drop; how high you click is its velocity (its Level).
  Drag a drop up or down for its level; alt-drag to move it in time (shift: off the grid); double-click deletes.
  The pale shape behind the drops is the sound of the last cycle, so you can place taps on the hits.
- **Pitch lane (bottom):** the rows of the scale are shaded (Notes ▾ sets the scale and its root). Pitches snap
  to the scale. Ways to set a pitch:
  - click anywhere in a tap's column: its dot jumps there;
  - drag a dot up or down (shift: cents);
  - scroll on a dot, or press ▴/▾ (arrow keys) for the selected tap: one scale step (shift: an octave);
    ◂/▸ select the previous or next tap;
  - double-click a dot: the note palette (the scale's notes, octave up or down, cents);
  - **✎ Draw:** drag across the lane and every tap you cross takes the note under the pencil;
    **Line:** drag a straight run, and the taps under it take its notes.
  - **C♯ / ±st** shows notes as names or as semitones.
- **⚄ Roll ▾:** new rhythm, new melody (in the scale), levels, pans and space, a few locks, or all of them.
  **⋯** copies or clears the pattern.
- **Bars** sets the cycle; **Step** the note value of one step (the taps keep their steps).
- **TAP:** click once to start, then tap the rhythm; hold a tap longer for a harder hit. **Rec:** arm it and play;
  the first note starts the clock, the next become taps at their times, pitches and velocities.

## The parts

- **Echoes:** Mix, Feedback, Output, Low Cut, High Cut, and **Climb** (off: the pattern repeats at its pitches;
  on: pitches stack on each repeat).
- **Pitch:** Crisp / Smooth / Spectral (sets every tap of this pattern), the scale, then
  - **Tuning:** Transpose (in scale steps when a scale is on), Depth, Fine (cents), Detune (taps pulled apart:
    chorus between the echoes), Glide (a tap sliding to a new pitch), Grain (Crisp's seam length: short is tighter
    and grainier, long is smoother), Keep formants (Smooth keeps a voice's character).
  - **Resonator** (after Gullay's Tune): each echo rings at its own note. String (plucked), Modal (struck bar,
    bell-like) or Comb (metallic); Tap's note or Fixed (the Root plus Tune); Taps or Loop (one ring in the
    repeats); Tune, Decay, Bright, Spread, Drive, Mix.
- **Pan & Space:** Pan, Spread, Orbit, Height, the 3D switch, and a small view of the umbrella.
- **Tap:** the selected tap: ▾ ▴ (scale steps), −8va +8va, its note buttons (the scale's notes), Cents, Level,
  Pan, Length, Chance, on/muted, Crisp/Smooth/Spectral, Condition; ⋯ for Nudge, its own filter, Height,
  Distance, Front/Behind. **🔒 LOCK** for parameter locks (below).

## The filter

Click the filter's name for the menu: every model with a picture of its response and a description of how it
works and sounds, and its shapes as pictures to click. The small picture in the row follows Cutoff, Reso and
Morph as you turn them. **Place:** Out (a filter on every tap, lockable), In (before the memory), Loop (the repeats).

## The pages

- **Character:** Memory (Clean or Tape, 16-bit, the bitcrusher in Loop / Out / In / Both, Memory rate), Tape
  (Drive, Sat, Bias), Drive and its seven types. Beside it, **Reset** (Everything, Knobs only, This pattern,
  All patterns, Tap locks, Mod routes, Snapshots, Droplet, Space) and **Randomize** (choose what to roll, How
  wild, Keep in scale, Keep tap count, Roll). **Undo** steps back through the last dozen rolls and resets.
- **Space:** the umbrella from above (drag a drop: where it is around you and how far) and from the side
  (drag: its height). Space, Size, Orbit, Height, Head size, Shadow, Room, Air; Orbit free or synced to bars;
  the selected tap in front or behind; quick layouts (Circle, Arc in front, On the umbrella, Surround), ⚄ Scatter.
  Best on headphones.
- **Droplet** (was Sway): every tap is a raindrop on a window. Each pane is one lane (Time, Pitch, Pan, Level,
  Tone): the drops' paths are that lane's movement, and its amount is the knob under the pane. Amount, Rate,
  Cling, Wander, Gravity, Free or Sync. **As mod sources:** Droplet Slide (how far down the glass), Fall (a burst
  while it runs), Drift (its sideways wander), from each tap's own drop or their average; the three buttons
  add a route.
- **Modulation:** LFO 1 and 2, Random; 8 routes; Add a route from any source (Droplet's three included).
- **Snapshots:** up to 8 whole sounds: every knob **and the pattern playing** (its taps, pitches and locks).
  Click an empty slot to store, a full one to load (knobs and pattern), Update to keep changes. The sequence
  steps through them; each snapshot plays its own pattern. Setting a step past Steps grows Steps.
- **Spectral:** Shift, Harmonize (partials pulled onto the scale), Smear, Freeze (Hold, or a new hold each
  cycle), Tilt, Sparkle, Gate, Width; Resolution (Fast, Balanced, Lush). A live picture of the first lane.
- **Time, MIDI & Velocity:** Sync, Speed, Free Length, Switch Glide; taps to record, Quantize, Root, Keys
  transpose, MIDI Record; **Velocity:** a click's height or fixed, TAP's hold length or fixed, and how the notes
  you play in move Level, Cutoff, Drive, Distance and Feedback (Soft, Linear or Hard curve).

## Parameter locks (Elektron style)

Select a tap, press **🔒 LOCK** (or L), then turn any knob marked 🔒: it sets that tap's own value. Double-click a
locked knob (in LOCK) to clear it; right-click any 🔒 knob to lock or clear it; right-click a drop to clear all its
locks. Lockable: Transpose, Depth, Drive, Bits, Grit Rate, Grit Mix, the filter's five, Droplet.

## Crisp, Smooth and Spectral

- **Crisp** (default) plays a tap like a sampler: sharp attacks, clean tone, formants move with the pitch.
- **Smooth** (Signalsmith Stretch) keeps a voice's character, softens attacks; needs 150 ms of delay.
- **Spectral** moves the partials: glassier, softer, and it can harmonize, smear and freeze; needs about 43 ms
  (Balanced). Taps closer than they need are marked "late".

## New in v0.5.0 (faster, and a cleaner Drive)

- Lighter on the CPU: about a third less across the presets, and around 40 % less for the pattern presets, with the same sound.
- Drive: Rectify, Fuzz, Push and a lopsided Fold no longer leave a constant offset on the sound. Presets sound the same;
  your own sounds with those drives change a little (Rectify reads lower on the meters).

## New in v0.4.9 (a strict test pass, for Mac and Windows)

The sound of every preset is unchanged. What changed is how Patter behaves inside a DAW:

- **Projects reopen exactly as saved, in VST3 too.** After a project loaded, a VST3 host (FL Studio, Cubase, Studio
  One...) kept showing the old knob values and could send them back, undoing the project's settings. Settings with
  steps (Scale, Speed, LFO shapes, the mod matrix's choices, switches) could also come back one step off.
- **The echoes are no longer cut off.** Patter now tells the host its echoes can ring on (it reported none in VST3).
- **No dropouts from Clear.** Clear, and the reset a VST3 host sends when it pauses a plugin, emptied ~20-150 MB of
  memory in one audio block: a dropout, worst at 96 and 192 kHz. Now it costs next to nothing; the echoes still go.
- **Smoother CPU.** Smooth pitch spreads its work evenly (Glass Choir no longer spikes), and a long Grain on a busy
  pattern costs about a quarter of what it did. Smooth taps now need 150 ms of delay (was 120 ms).
- **Windows: the window is safer** when the CLAP and the VST3 are both loaded, or after a plugin rescan.
- **MIDI Record no longer appears in your DAW's automation list** (it never belonged in a saved project: reopened
  armed, the first note played would replace the pattern). The Rec button and MIDI Learn work as before. Clear is
  still automatable.
- **Safer under the hood:** the knob gestures sent to the host, the hand-over of pattern edits on Apple Silicon, and
  the shared tables two copies of Patter use.

## New in v0.4.8

- Around Your Head (and any factory preset with Space on) puts its taps around you again; since v0.4.2 they all
  sat straight ahead. Your own saved presets were never affected.
- At 96 and 192 kHz, Droplets or the Weather moving pitch (Transpose) use about a quarter of the CPU they did.

## New in v0.4.7 (fixes)

- Pitching up a lot (around +24) with a long Grain on a short tap no longer spikes the CPU (it was ~45x real time);
  it also sounds cleaner.
- Dark skins: the header bars' text and the selected Crisp / Smooth / Spectral button are readable; so is the
  selected note in every skin.
- The Droplet panes and the Follower's Listens To card fit; "Chance spread" is no longer cut off.
- Safer under the hood: the window's meters, and preset names on load and delete.

## New in v0.4.6

- **The taps' own filters**: the Tapographic and Juba presets (and Sleet) give each tap its own filter, before the
  Filter. They used to ignore the Filter's knobs, so on those presets the Filter seemed not to work. Now the Filter
  row shows them (**n tap filters ▾**): **Follow the Filter** (the default: Cutoff moves them too), **As made**, or
  **Off**; **Clear them from this pattern** removes them. Projects from before keep As made.
- **The filter menu**: a compact list (a picture and a line about each as you point at it); it closes when you pick.
  The Shape menu beside it has the shapes.

## New in v0.4.5

- **Chance of** replaces the forecast slots: **Sleet · Ice · Hail · Snow**, each a version of the preset that works on
  its own part of the sound. None lit: the preset as made. The **%** knob is how right the forecast is: each pass of
  the pattern, the lit option plays at that chance, otherwise the preset as made (the dot shows what plays this pass).
  - **Sleet** (frozen rain): pellet pairs, stiff on the grid; each tap its own filter in a zig-zag; while it plays,
    short freezes catch at the end of bars.
  - **Ice** (slippery): the taps skid and slip a step; while it plays, LFO 1 goes wonky and wobbles the tuning, and
    notes slide.
  - **Hail**: bouncing ratchets, short hard hits, off-beat fills, hard left and right; each tap's drive up, the
    loudest crushed.
  - **Snow** (the quiet one): thinner, the lowest an octave down, soft and long, far and above; while it plays,
    darker, more room, a little more feedback, slower droplets.
  - ⚄ rolls new versions of all four; ↻ moves through them by itself (every 4/8/16 bars, or with the Weather knob).
    Click a lit option again for the preset as made; right-click one to edit it without choosing it.
- **Droplet**: the drops fall at the droplets' real speed (Rate, Sync, Speed Spread).

## New in v0.4.4

- **The Forecast** replaces the 8 pattern slots: **Today** (the preset's own pattern), **Showers** (its taps and notes,
  Euclidean-spaced), **Front** (that rhythm, a new melody, accents, maybe-taps), **Storm** (the busiest: more taps,
  octave jumps, ratchets). Every preset makes its own; the same preset always gives the same four. ⚄ (beside them)
  rolls a new forecast from Today. ↻ follows the forecast by itself every 4, 8 or 16 bars, or with the Weather knob.
  Your saved presets keep your four. Old projects keep everything (slots 5-8 are kept, hidden).
- **Patterns are presets**: the rain patterns, the 18 Tapographic and the Juba patterns are in the preset list (Init's
  sound, the pattern as Today, its own forecast).
- **Pitch On/Off** (in the Pitch card's bar): Off plays every tap as a plain echo, no shifting; the notes stay.
- **TAP**: takes as many taps as the pattern has (Time & MIDI: Taps to record, "As the pattern", the default); a
  count-in with the song stopped counts on Patter's own clock (the click needs the song playing).
- **Space**: dragging fixed (the page no longer moved under the mouse); the nearest place sits just outside the head;
  drops stacked on one spot: each click takes the next.
- **Notes as names or semitones** moved into ⚙ Options (with sharps/flats).

## New in v0.4.3

- **Undo everything**: ⌘Z / Ctrl+Z undoes any change (knobs, piano roll, pattern edits, Space, presets, LFO curves);
  ⇧⌘Z or Ctrl+Y redoes. A whole drag is one step; 64 steps. In a DAW, Patter takes ⌘Z when you last clicked in it.
- **Character**: four cards, big knobs, and knobs for each mode. Clarity 16-bit: Headroom (where it clips); 12-bit:
  Roll-off and Grain. Drive: Tone on every type; Fuzz Bias, Fold Symmetry, Rectify Half/Full, Crush Bits.
  Every default sounds as before.
- **Resonator**: its own page (Ring, Shape with a picture of how it rings, Output). The Pitch card has six bigger
  knobs and a Resonator button that opens it.
- **Weather**: a picture beside the knob, from Clear to Hurricane, in the header and on its page. Each row: ← the
  other way, ↔ both ways (it swings), → the usual way. **Your own**: + Add sends the weather anywhere else (a
  Modulation route from the new Weather source).
- **Droplet**: drops only fall; the puddle under each shows how far it moves that tap (left down, right up). Each
  droplet: ← only down, ↔ both ways, → only up. Init assigns no droplets (older projects and the factory sounds
  keep theirs).
- **Space**: drag any drop (top: direction and distance; side: height); no more − / +. Smooth while dragging.
- **⚄ Roll** moved into the pattern's ⋯ menu (with copy, clear, undo, redo).

## New in v0.4.2

- **Space** (its tab): every tap has its own place, apart from Pan. The top view (rings at 1, 4 and 20 m): drag a
  drop for its direction and distance (snap Off, 15° or 30°); the side view: drag for its height. The selected tap:
  Angle, Elevation, Distance, Width (−/+, shift for small steps), Copy, Paste, Mirror, ⚄, and a **Move**: Static,
  Orbit, Swing, Rise or Approach, with Speed and Range. Room and listener: Mix, Reflections, Room size, Damping, Head,
  Shadow, Front/back, Air, Size, Orbit; Distance law Real / Gentle / Flat; Doppler (a moving tap bends its pitch).
  A table lists every tap's place. Old projects keep their places (taken from Pan and Behind).
- **TAP count-in** (▾ by TAP): Count in Off / 1 bar / 2 bars; record for the pattern or until the tap count; snap
  to the step; a click. Press TAP: it arms, counts in with the song, then records every tap where you played it.
- **LFO Steps** shape: up to 16 steps (drag the bars), Glide, Scale (Semitones, Major, Minor, Pentatonic, Octaves),
  and arpeggios (Up, Down, Up-Down, Random, 1 or 2 octaves).
- **● Follow** (by Notes): Listen for 4 or 8 bars or until stopped; it shows the key it heard (how sure, and its
  next guess), the notes' energy and the tempo; Set Root & Scale, Set Free tempo, Keep following. ⚄ a related key
  (Relative, Fifth up, Fourth up, Parallel, Neighbour modes; Home), or a related key on its own every 4, 8 or 16
  bars and back.
- **Patterns are presets**: the preset menu has a Patterns section; one loads into the pattern you are editing and
  your sound stays. (Start from is gone.)
- **Dotted steps**: 1/8D and 1/16D in the Step menu.

## New in v0.4.1

- **Right-click any knob** that can be modulated: it lists what moves it, and **+ Modulate with** LFO 1-3, Random,
  Follower, Mod wheel or Velocity. Pick one and the knob goes into **depth mode** (as in Bitwig): drag it to set how
  far the source moves it, either way (shift: fine); a banner shows the depth, with Remove and Done (or Esc). Knobs
  with routes show their depth as a coloured ring around them.
- **LFOs tab** (Gullay's): three LFOs, each a made shape (Sine, Triangle, Ramp, Square, Pump, Swell, Bounce, Stairs,
  S&H) or a **drawn curve** (click to add a point, drag it, double-click to remove, drag a line's square to bend
  it; Invert, Reverse, Mirror, Flatten bends, ⚄ Randomize curve, Edit as drawn); Sync or Free, Rate or Length,
  Phase, Smooth, Droplet, Bipolar or Unipolar; its own Target and Amount.
- **Modulation tab** (Gullay's layout): a depth knob per source, 16 routes in two columns, each with source, target,
  amount, swing (→ as the source, ↔ both ways, ↑ one way), ⚄ and copy (⧉; shift-click another ⧉ to paste).
  Weather and Duck Amount can be modulated now.
- **Droplet** is Gullay's Sway as rain on a window: per tap, slow movements at rates that never line up. Droplet,
  Sync or Free (Rate or bars), Smooth or Stepped, Slew, Depth, Follow, and per tap Speed spread and Share. **Seven
  droplets**, each with its own destination (Time, Pitch, Pan, Level, Tone, Filter Cutoff, Reso, Morph, Drive, Grit
  Mix, Height, Distance, Transpose) and amount (either way); each pane shows every tap's drop moving.
- **Weather** is a tab after Space (the header knob stays; its ▾ opens the tab).
- **Piano roll** tab: the pattern's notes as big, named blocks; by Key (scale rows) or Semitone; click to add, drag
  pitch and step, drag the right edge for how long it stays open, double-click to delete, scroll up and down, and a
  velocity strip.

## New in v0.4.0 (stage 1 of v0.4)

- **Header:** ↶ Undo and ↺ Reset ▾ (everything, knobs, patterns, locks, mod, snapshots, Droplet, Space, Follower,
  Weather) live here now; every section keeps its ⚄. **Weather** (knob, ▾ for what it moves): one knob from clear
  to storm, moving Feedback, Droplet, Chance spread, Taps spread, Grit Mix, Room, Cutoff, Detune and Tape drive, each
  by its own depth; Roll, and Drift (it wanders by itself). **❄ Freeze** (▾ for settings): the memory stops and
  loops (the cycle, a bar, a beat or an eighth) while every tap keeps playing it; Hold or Latch; Random freeze.
- **Pattern bar:** Length, Step and Speed are dropdowns (Length ¼ bar to 8 bars, 5/4, 7/8; Step 1/4 to 1/64 with
  triplets), with the step count.
- **Pan & Space left the main window** (the Space page does it). The **Tap card** is wide: edit its note by Key or
  by Semitone (a note off the scale stays put), "you hear" shows the note with Transpose, Fine (this tap), Level,
  Length, Chance, and **Ratchets** (Off, 2x, 3x, 4x, 8x; Even, Speeding up, Slowing down; Fade; ⚄ rolls ratchets
  across the pattern, or new ones every cycle).
- **Filter row:** the knobs sit beside the filter's menu, shape and picture; Place after them.
- **Character:** one section: Clarity (Clean, 16-bit, **12-bit**: an early digital delay, on every pass; Rate),
  Grit, Tape (its only switch), Drive.
- **Follower tab:** listens to the input, the **sidechain** (route a track to Patter's sidechain input) or both;
  channel; low and high cut; attack, release, gain, threshold; Smooth / Gate / Peak hold; rises or falls. Its
  routes are the Modulation routes. **Duck** lives here: the echoes step back while the follower is up.
- **Spectral's page** shows only while a tap is Spectral.
- **⚙ Options** (bottom left): Switch Glide, Oversampling (Off / 2x / 4x for Drive and Tape), note names
  (sharps or flats), and the **skin**: Rain, Moss, Thunder, Dusk, Sea Glass, Petrichor, each Light or Dark (or
  following the system).
- Fixes: filter knobs on a preset with no filter pick Vintage Ladder; cutoff locks move with the knob; a knob you
  move while the snapshot sequencer plays stays yours; Spectral and Smooth voices fade in (no click).



## What to listen for (v0.3.0's changes first)

A. **Pitch editing:** pick D Dorian under Notes. Draw a melody with ✎ Draw; scroll on a dot; use the arrow keys.
   Every note should land on the scale, and Transpose should move in scale steps (Dorian included).
B. **Filter menu:** open it, hover the models, click shapes; turn Cutoff and Reso and watch both pictures move.
C. **Resonator:** "Ringing Gutters": each echo should ring at its own note. Try Modal and Comb, Decay up.
D. **Spectral:** "Frozen Puddle"; then Harmonize 100 % on a chord: the echoes land on the scale. Freeze up.
E. **Space (headphones):** "Around Your Head". Drag drops behind you on the umbrella view; Room up; Head size.
F. **Droplet:** "Rain on the Pane"; then "Vowel Drops" (each tap's own drop moves its own Z-Plane morph).
G. **Snapshots:** store S1, change the taps, store S2, sequence them: the melody should change, not just the knobs
   ("Morphing Weather" is set up this way).
H. **Velocity:** Rec a melody playing soft and hard: the drops' heights follow. Velocity to Level and Cutoff up,
   Keys transpose on: soft notes, quieter and darker echoes. Hold TAP longer for louder taps.
I. **Randomize and Reset:** roll everything a few times, then Undo; reset single panels.
J. **CPU:** "Frozen Puddle" plus a Resonator on 32 taps, on your oldest Mac.

The v0.2.0 and v0.1.0 checks still apply: Crisp clarity on drums and plucks, no flutter on held notes, unpitched
taps sound like a plain delay, feedback stays controlled, switching patterns doesn't click, gates and conditions,
MIDI Record.

## Known limits in v0.4.7

- The window needs macOS (WebKit) or Windows (WebView2). On Linux there's no window; the host's own controls work.
- The input is summed to mono for the taps (each tap is then panned); the dry sound stays stereo.
- Delays are kept under 20 seconds. Up to 4 Smooth and 3 Spectral pitches at once; more share the nearest.
- Glide works on Crisp taps (Smooth and Spectral taps change pitch as the sound passes through).
