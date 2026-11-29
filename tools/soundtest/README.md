# Sound test (phase 0)

Renders one pattern of pitched taps four ways, so the pitch methods can be compared by ear.

Build and run on a Mac (Terminal, in the Patter folder):

    c++ -std=c++20 -O2 -Ilibs/signalsmith-stretch/include -Ilibs/signalsmith-linear/include \
        -o build/patter_soundtest tools/soundtest/patter_soundtest.cpp
    mkdir -p soundtest && build/patter_soundtest soundtest            # the three built-in sources
    build/patter_soundtest soundtest "/path/to/your sound.wav"         # plus your own (first 4 s, mixed to mono)
    build/patter_soundtest soundtest --check                          # single taps on a sine, for measuring

Each file: the dry sound, then its echoes. 120 bpm, taps 1/8 apart.
- melody: 0, +3, +7, +12, +10, +7, +5, -5 semitones (C minor)
- wide:   +12, -12, +19, -24, +24, +7 and 15 cents, -7

Methods: 1 dry echoes (no pitch), 2 gullay shifter (Gullay's Shift today), 3 crisp, 4 smooth (Signalsmith).
All four files of a set share one gain, so they compare at the same level.
