# Patter

A tap delay for making melodies, themed around rain. Up to 32 taps; each one is an echo with its own pitch,
level, pan, filter, length, chance and condition, so a single stab or phrase comes back as a tune.
Built in Gullay's shell (CLAP, VST3 and AU on Mac; CLAP and VST3 on Windows and Linux).

**v0.4.9 is a test build.** Website and downloads: https://dans314.github.io/patter/

- **Start here:** [Quick start](docs/QUICKSTART.md): install, first sound, every control, and what to listen for.
- **Design and where it's going:** [CLAUDE.md](CLAUDE.md).

## Everyday commands (in the Patter folder)

Double-click in Finder:

- **Install Patter.command**: runs the tests, then builds and installs the CLAP, VST3 and AU on this Mac.
- **Push to GitHub.command**: asks what changed, then commits everything and pushes it to GitHub.

Or in Terminal:

- `sh install.sh`: run the tests, then build and install the CLAP, VST3 and AU on this Mac (`--skip-tests` to skip them).
- `sh push.sh "what changed"`: commit everything and push it to GitHub (the first run makes a private `patter` repository).

## The website and downloads

- The site is `docs/index.html` (GitHub Pages: Settings > Pages > Deploy from a branch > `main`, folder `/docs`).
  Screenshots are in `docs/images/`.
- Mac download: `sh build-all-mac.sh` (or Install Patter.command) also writes `downloads/Patter-v<version>-mac.zip`.
- Windows download: run the build workflow by hand (Actions > build > Run workflow); it commits
  `downloads/Patter-v<version>-windows.zip`.

## Building

- Mac (CLAP, VST3, AU, Apple Silicon and Intel): `sh build-all-mac.sh`. Needs `brew install cmake` and an internet
  connection the first time (it downloads clap, clap-wrapper and the VST3 / AU SDKs). It builds, installs, and runs
  Apple's AU validator.
- Windows (CLAP, VST3, 64-bit): GitHub Actions on every push to main (`.github/workflows/build.yml`), tests included.
- Linux: `cmake -B build-cmake && cmake --build build-cmake` (CLAP and VST3, no window).
- Tests: `sh run-tests.sh` (engine, then the plugin loaded as a DAW loads it).
- Smooth lanes: `-DPT_SMOOTH_LANES=8` (default 4); Spectral lanes: `-DPT_SPEC_LANES=4` (default 3).

## Licence

GNU GPL v3 (see LICENSE). Credits in [NOTICES.md](NOTICES.md); full third-party licence texts in THIRD_PARTY_LICENSES.
