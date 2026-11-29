# Patter: credits and licences

Patter is free software under the GNU GPL v3 (see LICENSE). It is built from:

- Gullay and Three's Company (Otis Kanno, GPL v3): the plugin layer, the window, MIDI Learn, the build.
- Signalsmith Stretch (Geraint Luff / Signalsmith Audio Ltd, MIT): the Smooth pitch mode.
  libs/signalsmith-stretch, pinned commit in libs/PINNED_COMMITS.txt.
- Signalsmith Linear (Signalsmith Audio, MIT): the FFTs behind Signalsmith Stretch. libs/signalsmith-linear.
- Surge Synth Team's sst-filters and sst-basic-blocks (GPL v3): the filter models, as Gullay uses them
  (libs/sst-filters-include, libs/sst-basic-blocks-include), with SIMDe (Evan Nemerson and others, MIT; libs/simde).
  Gullay's Z-Plane filter and Three's Company's drives are in src/pt_fx.h.
- CHOW Tape Model (Jatin Chowdhury, GPL v3): the hysteresis model behind Tape, as adapted for Gullay
  (src/pt_tape.h; the original files and licence in libs/chowtape). https://github.com/jatinchowdhury18/AnalogTapeModel
- 4ms Company / Matthias Puech, Tapographic Delay (MIT): the factory patterns "Tapo A1".."Tapo C6", taken from its
  resources (src/pt_tapo_tables.h). Gullay's own row D patterns are included as "Juba ...".
  Copyright 2016 Matthias Puech. Permission is hereby granted, free of charge, to any person obtaining a copy of this
  software and associated documentation files (the "Software"), to deal in the Software without restriction,
  including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
  copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following
  conditions: The above copyright notice and this permission notice shall be included in all copies or substantial
  portions of the Software. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND.
- clap and clap-wrapper (MIT), downloaded by CMake; the VST3 SDK (MIT) and Apple's AudioUnitSDK (Apache 2.0),
  downloaded by clap-wrapper. The CLAP headers used by the tests are in libs/clap-main (MIT).

The full licence texts are in THIRD_PARTY_LICENSES. Each library keeps its own licence in its folder.
