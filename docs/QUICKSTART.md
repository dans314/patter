# Patter quick start and manual (v0.5.0)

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

1. Put Patter on a synth or a vocal and play one short note. The starting sound, **Init**, answers with eight echoes
   half a beat apart, each at its own pitch.
2. Click the preset name at the top for the list: five simple delays, twelve presets that each show one idea, and 32
   patterns in three groups (Rain patterns, Tapographic, Juba). ‹ and › step through them. Start with Dorian Steps,
   Rain on the Pane, or Around Your Head (on headphones).
3. Click **Sleet**, **Ice**, **Hail** or **Snow** to hear a variation of the preset; click it again to go back.
4. Turn the **Weather** knob (top right) up slowly, then back to 0 %.

![Patter's window, with the preset Dorian Steps](https://dans314.github.io/patter/images/window.jpg)

## The window

From top to bottom: the header, the pattern, three cards (Echoes, Pitch, and the selected Tap), the Filter row, the
page tabs, the open page, and the footer.

Patter opens at 1280 × 940, or smaller if your screen needs it. **Size − +** (bottom right) makes the window smaller or
larger, up to the edge of the screen.

These work everywhere:

| To do this | Do this |
|---|---|
| Change a knob | Drag it up or down, or scroll on it (shift: fine) |
| Reset a knob | Double-click it |
| Modulate a knob, use MIDI Learn, or lock it to a tap | Right-click it |
| Randomize one section | Click its **⚄** (shift-click: gently) |
| Undo, redo | **⌘Z**, **⇧⌘Z** (Windows: Ctrl+Z, Ctrl+Y), 64 steps; **↶ Undo** in the header |
| See what something does | Point at it: the footer explains it |

## The header

- **Chance of: Sleet, Ice, Hail, Snow.** Four versions of the preset's pattern. Pick one, and the **%** knob sets how
  often it plays: each pass of the pattern is either that version or the preset as made. The dot shows which one is
  playing. ⚄ makes new versions of all four. ↻ moves through them by itself, every 4, 8 or 16 bars or with the Weather
  knob. Right-click one to edit it without choosing it, or to copy a pattern into it.
- **Presets:** ‹ › step, the name opens the list, ⚄ rolls a random sound, **Save** keeps yours under My presets.
- **↺ Reset ▾** resets everything, or one part: the knobs, the tap locks, the mod routes, the snapshots, Droplet,
  Space, the Follower and Duck, or Weather.
- **Weather:** one knob from a clear sky to a hurricane. Click the picture to open its page.
- **❄ Freeze** stops recording into the delay's memory and loops what is there, while the taps keep playing it. Its ▾
  sets Hold or Latch, the length (the cycle, a bar, a beat or 1/8), whether the dry sound passes, and Random freeze.
- **Clear** empties the echoes.

## The pattern

- **Level lane (top):** click an empty step to add a tap; how high you click sets its level. Drag a drop up or down
  for its level, alt-drag it to move it in time (shift: off the grid), double-click to delete it. The pale shape
  behind the drops is the sound of the last cycle, so you can place taps on the hits.
- **Pitch lane (bottom):** click in a tap's column and its dot jumps there, or drag the dot (shift: cents). Scroll on
  a dot for one scale step (shift: an octave). Double-click a dot for a palette of notes.
- **✎ Draw** and **Line** (top right of the pattern): drag across the pitch lane to give every tap you cross a note.
- **Notes ▾** sets the scale and its root. Pitches snap to the scale, and its rows are shaded.
- **Length** is how long one cycle lasts (¼ bar to 8 bars, 5/4, 7/8). **Step** is the note value of one step: the taps
  keep their steps, so going from 1/8 to 1/16 plays the pattern twice as fast. **Speed** is a multiple of the tempo.
- **⋯** rolls the rhythm, melody, levels, places or locks, copies the pattern to Sleet, Ice, Hail or Snow, and clears
  it.
- **Right-click a drop** to mute, duplicate or delete it, change its pitch mode, or clear its locks.
- **Keys:** ◂ ▸ select a tap, ▴ ▾ move it by a scale step (shift: an octave), **L** turns LOCK on or off.

Ways to play a pattern in:

- **TAP:** the first click starts the clock and the next ones become taps. Hold a tap longer for a louder one. The ▾
  beside it adds a count-in (1 or 2 bars), a click, and snapping to the step.
- **● Rec:** press it and play your keyboard. The first note starts the clock; the next ones become taps with their
  time, pitch and velocity.

**● Follow** listens to what comes in for 4 bars, 8 bars or until you stop it, and shows the key and tempo it heard.
Set Root & Scale and Set Free tempo use them; Keep following changes key as the music does. It can also roll a
related key, or move to one by itself and back.

## The cards

- **Echoes:** Mix, Feedback, Output, Low Cut, High Cut. Mix keeps the dry sound whole up to 50 %. **Climb** stacks the
  pitches on each repeat (shimmer); off, the pattern repeats at the pitches you set.
- **Pitch:**
  - **On / Off:** Off plays every tap as a plain echo and keeps its notes for later.
  - **Crisp / Smooth / Spectral** sets every tap of the pattern (see below).
  - **Transpose** (in scale steps when a scale is on), **Depth** (how wide the melody is), **Fine** (cents),
    **Detune** (pulls the taps apart), **Glide** (Crisp taps slide to a new pitch), **Grain** (short: tighter and
    grainier; long: smoother).
  - **Keep formants:** in Smooth, a voice keeps its character.
  - **Resonator ›** opens the Resonator page, and shows whether it is on.
- **Tap:** with no tap selected, it lists the pattern's taps: click one to edit it. With one selected:
  - **Note:** ▾ ▴ or the note buttons. **Edit by Key** stays on the scale; **Semitone** allows any note. "You hear"
    includes Transpose.
  - **Fine (this tap)** and **Level.**
  - **Play:** On or Muted, and which cycles it plays (1:2 is the first of every two; First plays only once after you
    press play).
  - **Length** (how long it stays open; Hold is an ordinary echo) and **Chance.**
  - **Ratchet:** 2 to 8 repeats inside the step, evenly, speeding up or slowing down, with Fade. Its ⚄ rolls ratchets
    across the whole pattern, or new ones every cycle.
  - **⋯:** Nudge (micro-timing), the tap's own filter, its height and distance, in front or behind.
  - **🔒 LOCK:** see Parameter locks.

### Crisp, Smooth and Spectral

| Mode | Sounds | Shortest delay |
|---|---|---|
| **Crisp** (default) | Like a sampler: sharp attacks, clean tone; formants move with the pitch | None |
| **Smooth** | Keeps a voice's character, softens attacks a little | 150 ms |
| **Spectral** | Glassy and soft; can harmonize, smear and freeze | About 43 ms (Balanced) |

Taps closer than that are marked "late". The tabs show a Spectral page while any tap is Spectral.

### Parameter locks

A lock gives one tap its own value for a knob. Select a tap, press **🔒 LOCK** (or L), and turn any knob marked 🔒.
Double-click a locked knob to clear its lock; right-click a drop to clear all of that tap's locks. You can lock
Transpose, Depth, Drive, Bits, Grit Rate, Grit Mix, Droplet, and the filter's Cutoff, Reso, Morph, Send and Mix.

## The Filter row

Click the filter's name for the list: each model shows a picture and a line about its sound. Beside it are the picture
of the current filter, its shape, and Cutoff, Reso, Morph, Send (how much goes in) and Mix. If no filter is picked,
turning one of these knobs picks Vintage Ladder.

- **Out** filters every tap separately (so taps can lock it), **In** filters before the memory, **Loop** filters the
  repeats.
- **Tap filters ▾:** some patterns give each tap its own filter as well. They can Follow the Filter's Cutoff, stay As
  made, or be Off.

## The pages

- **Character:** four ways to colour the echoes.
  - **Clarity:** Clean, 16-bit or 12-bit, and the memory's sample Rate.
  - **Grit:** a bitcrusher (Bits, Rate, Mix, Tilt, Noise), in the Loop, Out (every tap), In, or Both.
  - **Tape:** CHOW Tape on every repeat (Drive, Sat, Bias).
  - **Drive:** Warm, Push, Bite, Fuzz, Fold, Rectify or Crush, with Tone and a knob of its own for some of them.
- **Piano roll:** the pattern as notes. Click to add one, drag it to move it, drag its right edge for its length,
  double-click to delete it. The bottom strip is the velocity.
- **Resonator:** each echo rings at its own note, as a String, Modal (a struck bar) or Comb. Place it on the Taps or in
  the Loop. Decay, Bright and Spread shape the ring, Tune moves it off the note, Mix at 100 % is all ring.
- **Space:** turn it on and each tap has its own place around your head; best on headphones. Drag a drop in the top
  view for direction and distance (the rings are 1, 4 and 20 m), and in the side view for height. The middle card has
  the selected tap's Width and its **Move** (Static, Orbit, Swing, Rise or Approach). The right card has the room, the
  listener, how level falls with distance, Doppler, and a table of every tap.
- **Weather:** what the Weather knob moves and how far. Drag a bar for its depth, click a name to leave it out, and
  choose its direction: ← the other way, ↔ both ways, → the usual way. **Drift** lets the weather wander by itself.
  **Your own: + Add** sends it to any other setting.
- **Droplet:** slow movements, a set for each tap, at speeds that never line up. Each of the **seven droplets** has a
  destination, an amount, and a direction (← only down, ↔ both, → only up). Rate or Sync, Smooth or Stepped, Follow
  (louder input, more movement), Spread and Share (how much the taps move together).
- **LFOs:** three. Pick a shape, or press **Edit as drawn** and make your own curve: click to add a point,
  double-click to remove it, drag a line's square to bend it. **Steps** is a 16-step sequencer with arpeggios. Each LFO
  has its own Target and Amount.
- **Modulation:** 16 routes from the LFOs, Random, the Follower, the mod wheel, Velocity or Weather. It is often
  quicker to right-click a knob, choose **+ Modulate with**, and drag the knob for the depth.
- **Follower:** follows how loud the input is, or a sidechain (send a track to Patter's sidechain input), and moves
  other settings. **Duck** lives here: the echoes step back while the follower is up.
- **Snapshots:** up to eight whole sounds, each with every knob and its own pattern. Click an empty slot to store, a
  full one to load, and **Update** to keep your changes. The **sequence** steps through them, with a chance per step.
- **Spectral** (only while a tap is Spectral): Shift, Harmonize (pulls each partial onto the scale), Smear, Freeze,
  Tilt, Sparkle, Gate and Width.
- **Time & MIDI:** Sync to the song or Free Length; how many taps to record; Quantize; Root; **Keys transpose** (the
  last key you play transposes every tap); and how hard you play moves Level, Cutoff, Drive, Distance and Feedback.

## Options

**⚙ Options** (bottom left): Switch Glide (the fade when the pattern changes), Oversampling for Drive and Tape (Off, 2x
or 4x), sharps or flats, notes as names or semitones, and the skin: Rain, Moss, Thunder, Dusk, Sea Glass or Petrichor,
each Light, Dark, or following your system. Click the version number beside it for the credits.

## If something seems wrong

- **The window is too big or too small:** use Size − + at the bottom right.
- **A tap sounds late:** it is Smooth or Spectral and too close. Make it Crisp, or move it later.
- **The notes don't change pitch:** check that the Pitch card is On and Depth is above 0 %.
- **A knob seems to do nothing:** that tap may have its own lock (a coloured mark on the knob's ring), or the part may
  be off, as Tape, Duck, Space and the Resonator can be.
- **⌘Z undoes something in the DAW:** click in Patter's window first.

## Limits

- On Linux there is no window; use your DAW's own controls. On Windows the window needs Microsoft's WebView2, which
  most PCs already have.
- The taps hear the input in mono, and each one is then panned or placed. The dry sound stays stereo.
- With Space off, the taps keep the pan their preset gave them. Overall Pan and Spread are in your DAW's list of
  Patter's parameters.
- A delay can be up to 20 seconds long.
- Up to 4 Smooth and 3 Spectral pitches sound at once; more taps share the nearest.
- Glide works on Crisp taps.

# What changed in each version

Older entries describe Patter as it was then; some controls have moved or been renamed since.

## New in v0.5.0 (faster, and a window that fits)

- **The window fits.** It never opens larger than the screen (on a laptop, the bottom rows used to be cut off), and
  Clear no longer sticks out of the header. Larger knobs on Character, Resonator and Time & MIDI; the Tap card lists
  the taps when none is selected; the Space page shows more of the taps at once.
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
