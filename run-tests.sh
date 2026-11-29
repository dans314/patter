#!/bin/sh
# Builds and runs Patter's tests: the engine (allocation, pitch, latency, feedback, gates, random settings, CPU),
# then the plugin loaded the way a DAW loads it (parameters, echoes, state, the window's messages, MIDI Record).
#   sh run-tests.sh
# Needs a C++ compiler (on a Mac: the command line developer tools) and Python 3 (it rebuilds the window page).
set -e
cd "$(dirname "$0")"
OUT="${PT_BUILD_DIR:-build}"
mkdir -p "$OUT"
CXX="${CXX:-c++}"
INC="-Isrc -isystem libs/signalsmith-stretch/include -isystem libs/signalsmith-linear/include -isystem libs/sst-filters-include -isystem libs/sst-basic-blocks-include -isystem libs/simde"
python3 tools/embed_gui.py >/dev/null
echo "== engine"
"$CXX" -std=c++20 -O2 -Wall -Wextra -Wno-mismatched-new-delete -Wno-unknown-warning-option -o "$OUT/pt_engine_tests" tests/pt_engine_tests.cpp $INC
"$OUT/pt_engine_tests"
echo "== plugin"
if [ "$(uname)" = "Darwin" ]; then SHARED="-bundle"; LIBS=""; else SHARED="-shared -fPIC"; LIBS="-ldl"; fi
"$CXX" -std=c++20 -O2 -Wall -Wextra -DPT_NO_WINDOW -fvisibility=hidden $SHARED -o "$OUT/patter-test.clap" src/pt_clap.cpp $INC -Ilibs/clap-main/include $LIBS
"$CXX" -std=c++20 -O2 -o "$OUT/pt_host_test" tests/pt_host_test.cpp -Ilibs/clap-main/include $LIBS
"$OUT/pt_host_test" "$OUT/patter-test.clap"
