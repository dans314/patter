#!/bin/bash
# Patter: build, test and install the CLAP and VST3 on this Mac (Apple Silicon and Intel in one), strictly.
#   bash tools/test-mac.sh <your Patter folder> [vst-starter-kit folder]
# Usually run by "Test Patter.command" in the Patter folder, which fetches this branch first.
#
# Builds in ~/Library/Caches/PatterBuild (signing on an external drive can fail), runs Patter's tests (also the Intel
# half, under Rosetta, when this Mac has it), compares the sound with your last build (build/mac-all), runs pluginval
# (VST3, strictness 10, then once with the window opening and closing), the CLAP validator, the starter kit's
# plugincheck, and checks the signatures. Then it installs the CLAP and VST3 (your old ones are kept in the cache)
# and writes every log to <Patter>/build/test-results-v<version>/ (summary.txt first).
set -u
PATTER="${1:?usage: test-mac.sh <Patter folder> [kit folder]}"
KIT="${2:-/Volumes/Mementos/PluginDev/vst-starter-kit}"
SRC="$(cd "$(dirname "$0")/.." && pwd)"
VER="$(sed -n 's/^project(Patter VERSION \([0-9.]*\).*/\1/p' "$SRC/CMakeLists.txt")"
CACHE="$HOME/Library/Caches/PatterBuild"
WORK="$CACHE/build-v$VER"
OUT="$PATTER/build/test-results-v$VER"
mkdir -p "$WORK" "$OUT" "$CACHE/tools"
rm -f "$OUT"/*.txt "$OUT"/*.md 2>/dev/null
SUM="$OUT/summary.txt"
: > "$SUM"
fails=0

say()  { printf '%s\n' "$*" | tee -a "$SUM"; }
step() { printf '\n== %s\n' "$*" | tee -a "$SUM"; }
res()  { # name exit-code [note]
    if [ "$2" -eq 0 ]; then say "  [ok]   $1 ${3:-}"; else say "  [!!]   $1: FAILED (exit $2) ${3:-}"; fails=$((fails + 1)); fi
}

step "Patter v$VER, $(date)"
say "  macOS $(sw_vers -productVersion) on $(uname -m) ($(sysctl -n machdep.cpu.brand_string 2>/dev/null))"
say "  source: branch v$VER-test ($(git -C "$PATTER" log -1 --format='%h %s' "v$VER-test" 2>/dev/null | cut -c1-80)), built from $SRC"
say "  compiler: $(clang --version 2>/dev/null | head -1)"
command -v cmake >/dev/null 2>&1 || { say "  [!!]   CMake is missing. Install it with: brew install cmake"; exit 1; }
say "  cmake $(cmake --version | head -1 | awk '{print $3}')"

# ---------------------------------------------------------------------------------------------------------------
step "Build (CLAP and VST3, arm64 + x86_64, Release, with the test programs; the first time downloads the SDKs)"
GEN="Unix Makefiles"
if command -v ninja >/dev/null 2>&1; then GEN="Ninja"; fi
if [ -f "$WORK/CMakeCache.txt" ] && ! grep -q "CMAKE_GENERATOR:INTERNAL=$GEN" "$WORK/CMakeCache.txt"; then rm -rf "$WORK"; mkdir -p "$WORK"; fi
cmake -S "$SRC" -B "$WORK" -G "$GEN" -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" -DPT_TESTS=ON > "$OUT/configure.txt" 2>&1
res "configure" $? "(log: configure.txt)"
cmake --build "$WORK" --config Release --parallel --target patter_clap patter_vst3 pt_engine_tests pt_host_test v049_strict v049_same_sound > "$OUT/build.txt" 2>&1
b=$?
res "build" $b "(log: build.txt; $(grep -c 'warning:' "$OUT/build.txt") compiler warnings, libraries included)"
CLAP="$(find "$WORK" -maxdepth 4 -type d -name Patter.clap -not -path '*/_deps/*' | head -1)"
VST3="$(find "$WORK" -maxdepth 4 -type d -name Patter.vst3 -not -path '*/_deps/*' | head -1)"
BIN="$(dirname "$(find "$WORK" -maxdepth 3 -type f -name v049_strict -perm -u+x | head -1)")"
if [ $b -ne 0 ] || [ -z "$CLAP" ] || [ -z "$VST3" ]; then say "  The build did not finish: see build.txt"; grep -E "error" "$OUT/build.txt" | head -20 | tee -a "$SUM"; exit 1; fi
for bundle in "$CLAP" "$VST3"; do codesign --force --deep --sign - "$bundle" > /dev/null 2>&1; done
CLAPBIN="$(find "$CLAP/Contents/MacOS" -type f | head -1)" # the test programs load the binary inside the bundle
say "  CLAP: $CLAP"
say "  VST3: $VST3"

# ---------------------------------------------------------------------------------------------------------------
step "Signatures and architectures (skill: check-codesign)"
for bundle in "$CLAP" "$VST3"; do
    exe="$(find "$bundle/Contents/MacOS" -type f | head -1)"
    say "  $(basename "$bundle"): $(lipo -archs "$exe" 2>/dev/null)"
    codesign -vvv --deep --strict "$bundle" > "$OUT/codesign-$(basename "$bundle").txt" 2>&1
    res "signature valid: $(basename "$bundle")" $? "(ad-hoc: fine on your own Macs; a copy moved to another Mac needs the quarantine cleared once)"
done

# ---------------------------------------------------------------------------------------------------------------
step "Patter's tests (this Mac's $(uname -m))"
"$BIN/pt_engine_tests" > "$OUT/engine-tests.txt" 2>&1; e=$?
if grep -q "^FAIL" "$OUT/engine-tests.txt"; then e=1; fi
res "engine tests" $e "($(grep -c '^ok' "$OUT/engine-tests.txt") checks; $(grep 'heaviest layout' "$OUT/engine-tests.txt" | sed 's/.*(\(.*\))/\1/'))"
"$BIN/pt_host_test" "$CLAPBIN" > "$OUT/host-test.txt" 2>&1; e=$?
res "host test (the CLAP)" $e "($(grep -c '^ok' "$OUT/host-test.txt") checks)"
"$BIN/v049_strict" "$CLAPBIN" full > "$OUT/strict-test.txt" 2>&1; e=$?
res "strict host test" $e "($(grep -c '^ok' "$OUT/strict-test.txt") checks, $(grep -c '^WARN' "$OUT/strict-test.txt") warnings)"
"$BIN/v049_strict" "$CLAPBIN" quick b > "$OUT/cpu-per-preset.txt" 2>&1
say "  CPU per factory preset (64- and 128-sample blocks, 48 kHz): cpu-per-preset.txt"
grep -E "^--" "$OUT/cpu-per-preset.txt" | awk '{print $(NF-1), $0}' | sort -n | tail -3 | cut -d' ' -f2- | sed 's/^--/        heaviest:/' | tee -a "$SUM"
OLD="$PATTER/build/mac-all/Patter.clap"
if [ -d "$OLD" ]; then
    OLDBIN="$(find "$OLD/Contents/MacOS" -type f | head -1)"
    "$BIN/v049_same_sound" "$OLDBIN" "$CLAPBIN" 2e-4 > "$OUT/same-sound.txt" 2>&1; e=$?
    res "same sound as your last build ($OLD)" $e "($(tail -1 "$OUT/same-sound.txt" | cut -c7-120))"
else
    say "  [--]   no earlier build in build/mac-all to compare the sound with"
fi
if [ "$(uname -m)" = "arm64" ] && arch -x86_64 /usr/bin/true > /dev/null 2>&1; then
    step "Patter's tests, the Intel half (under Rosetta: for your Intel Macs; checks it works, not its speed)"
    arch -x86_64 "$BIN/pt_host_test" "$CLAPBIN" > "$OUT/host-test-x86_64.txt" 2>&1; res "host test, x86_64" $?
    arch -x86_64 "$BIN/v049_strict" "$CLAPBIN" quick 124568 > "$OUT/strict-test-x86_64.txt" 2>&1; res "strict host test, x86_64" $?
elif [ "$(uname -m)" = "arm64" ]; then
    say "  [--]   Rosetta is not installed, so the Intel half was not run here (softwareupdate --install-rosetta adds it)"
fi

# ---------------------------------------------------------------------------------------------------------------
step "pluginval (skill: validate-pluginval)"
PV=""
for c in "/Applications/pluginval.app/Contents/MacOS/pluginval" "$HOME/Applications/pluginval.app/Contents/MacOS/pluginval" "$(command -v pluginval 2>/dev/null)"; do
    if [ -n "$c" ] && [ -x "$c" ]; then PV="$c"; break; fi
done
if [ -z "$PV" ]; then say "  [!!]   pluginval not found (the starter kit's scripts/setup-mac.sh installs it)"; fails=$((fails + 1))
else
    say "  $PV"
    "$PV" --strictness-level 10 --skip-gui-tests --timeout-ms 900000 --sample-rates 44100,48000,96000,192000 \
          --block-sizes 32,64,128,256,512,1024,2048 --validate "$VST3" > "$OUT/pluginval-10.txt" 2>&1
    res "pluginval strictness 10, VST3 (4 sample rates, 7 block sizes)" $? "(pluginval-10.txt)"
    say "  next: pluginval opens and closes Patter's window a few times (you may see it flash)"
    "$PV" --strictness-level 5 --timeout-ms 600000 --validate "$VST3" > "$OUT/pluginval-window.txt" 2>&1
    res "pluginval with the window, VST3" $? "(pluginval-window.txt)"
fi

# ---------------------------------------------------------------------------------------------------------------
step "CLAP validator (skill: validate-clap)"
CVDIR="$CACHE/tools/clap-validator"
DLLOG="$OUT/clap-validator-download.txt"
: > "$DLLOG"
CV="$(find "$CVDIR" -type f -name clap-validator -perm -u+x 2>/dev/null | head -1)"
if [ -z "$CV" ]; then
    rm -rf "$CVDIR"; mkdir -p "$CVDIR"
    urls="$(curl -fsSL https://api.github.com/repos/free-audio/clap-validator/releases/latest 2>>"$DLLOG" | grep -o '"browser_download_url": *"[^"]*' | sed 's/.*"//')"
    { echo "release assets:"; echo "$urls"; } >> "$DLLOG"
    url="$(echo "$urls" | grep -iE 'mac|darwin|apple|universal' | grep -viE 'sha|sig|\.txt$' | head -1)"
    if [ -n "$url" ]; then
        echo "downloading $url" >> "$DLLOG"
        curl -fsSL -o "$CVDIR/download" "$url" 2>>"$DLLOG"
        case "$url" in
            *.dmg)
                mnt="$(hdiutil attach -nobrowse -readonly "$CVDIR/download" 2>>"$DLLOG" | tail -1 | awk -F'\t' '{print $NF}')"
                if [ -n "$mnt" ]; then find "$mnt" -type f -name clap-validator -exec cp {} "$CVDIR/" \; ; hdiutil detach "$mnt" -quiet; fi ;;
            *.zip) (cd "$CVDIR" && unzip -qo download) >> "$DLLOG" 2>&1 ;;
            *) (cd "$CVDIR" && tar xzf download) >> "$DLLOG" 2>&1 ;;
        esac
        for t in "$CVDIR"/*.tar.gz "$CVDIR"/*.tgz; do [ -f "$t" ] && (cd "$CVDIR" && tar xzf "$t") >> "$DLLOG" 2>&1; done
        xattr -dr com.apple.quarantine "$CVDIR" 2>/dev/null
        CV="$(find "$CVDIR" -type f -name clap-validator 2>/dev/null | head -1)"
        [ -n "$CV" ] && chmod +x "$CV"
    fi
    if [ -z "$CV" ]; then # no release binary: build it with Rust, if this Mac has it (a few minutes, once)
        CARGO="$(command -v cargo 2>/dev/null)"
        [ -z "$CARGO" ] && [ -x "$HOME/.cargo/bin/cargo" ] && CARGO="$HOME/.cargo/bin/cargo"
        if [ -n "$CARGO" ]; then
            say "  building clap-validator with Rust (a few minutes, only this once)"
            "$CARGO" install clap-validator --locked --root "$CVDIR/cargo" >> "$DLLOG" 2>&1
            CV="$(find "$CVDIR/cargo/bin" -type f -name clap-validator 2>/dev/null | head -1)"
        fi
    fi
fi
if [ -z "$CV" ]; then say "  [!!]   could not get clap-validator (see clap-validator-download.txt)"; fails=$((fails + 1))
else
    say "  $CV ($("$CV" --version 2>/dev/null))"
    "$CV" validate "$CLAP" > "$OUT/clap-validator.txt" 2>&1
    res "clap-validator" $? "($(grep -iE 'tests run|passed|failed' "$OUT/clap-validator.txt" | tail -1))"
fi

# ---------------------------------------------------------------------------------------------------------------
step "plugincheck, the starter kit's offline listening test (skill: plugin-check)"
PC="$(find "$KIT/build/Release/tools/plugincheck" -type f -name plugincheck -perm -u+x 2>/dev/null | head -1)"
if [ -z "$PC" ]; then say "  [!!]   plugincheck not built in $KIT (run its scripts/build.sh once)"; fails=$((fails + 1))
else
    rm -rf "$OUT/plugincheck"
    "$PC" "$VST3" --out "$OUT/plugincheck" > "$OUT/plugincheck.txt" 2>&1
    e=$?
    say "  (it moves all 412 settings at random every block, so its CPU line is a stress, not a session)"
    grep -E "^\[(PASS|WARN|FAIL|INFO)\]" "$OUT/plugincheck.txt" | sed 's/^/        /' | tee -a "$SUM"
    # its save-and-reload check lists Clear (a momentary button) and clap-wrapper's own MIDI Program entries, which
    # are not Patter's settings: count only the rest
    other="$(sed -n '/## Save and reload/,/## Restart/p' "$OUT/plugincheck/report.md" | grep -E '^- +[^ ].*: saved' | grep -vE 'Clear: saved|MIDI/controller' | wc -l | tr -d ' ')"
    res "plugincheck save and reload: Patter's own settings" $([ "$other" = "0" ] && echo 0 || echo 1) "($other of Patter's settings did not come back)"
    [ $e -le 1 ] || { say "  [!!]   plugincheck crashed or could not run (exit $e)"; fails=$((fails + 1)); }
fi

# ---------------------------------------------------------------------------------------------------------------
step "Install (CLAP and VST3; your previous ones are kept in $CACHE/previous)"
if [ $fails -eq 0 ]; then
    mkdir -p "$CACHE/previous" "$HOME/Library/Audio/Plug-Ins/CLAP" "$HOME/Library/Audio/Plug-Ins/VST3"
    for pair in "CLAP:$CLAP" "VST3:$VST3"; do
        dir="$HOME/Library/Audio/Plug-Ins/${pair%%:*}"; b="${pair#*:}"; n="$(basename "$b")"
        if [ -d "$dir/$n" ]; then rm -rf "$CACHE/previous/$n"; mv "$dir/$n" "$CACHE/previous/$n"; fi
        cp -R "$b" "$dir/" && say "  [ok]   $dir/$n"
    done
    # the zip for your other Macs
    Z="$CACHE/zip/Patter-v$VER-mac"; rm -rf "$CACHE/zip"; mkdir -p "$Z"
    cp -R "$CLAP" "$VST3" "$Z/"; cp "$SRC/docs/QUICKSTART.md" "$Z/Quick start.md"; cp "$SRC/LICENSE" "$Z/LICENSE.txt"; cp "$SRC/NOTICES.md" "$Z/"
    (cd "$CACHE/zip" && ditto -c -k --keepParent "Patter-v$VER-mac" "$OUT/Patter-v$VER-mac.zip")
    say "  [ok]   for your other Macs: $OUT/Patter-v$VER-mac.zip"
else
    say "  not installed: $fails check(s) failed above (your installed Patter is unchanged)"
fi

step "Result"
if [ $fails -eq 0 ]; then say "  Everything passed. In your DAW, rescan plug-ins and add Patter: the window's footer should read v$VER."
else say "  $fails check(s) failed. The logs are in $OUT"; fi
say "  Tell Claude it has finished: it reads $OUT"
exit $fails
