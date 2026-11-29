#!/bin/sh
# Builds Patter and installs it on this Mac (CLAP, VST3, AU), after running the tests.
#   sh install.sh               tests, then build and install
#   sh install.sh --skip-tests  build and install only
# Then in Bitwig: Settings > Locations > rescan, and add Patter (CLAP).
set -e
cd "$(dirname "$0")"
if [ "$1" != "--skip-tests" ]; then
  echo "== Testing (sh install.sh --skip-tests to skip)"
  mkdir -p build
  if sh run-tests.sh > build/test-log.txt 2>&1; then
    grep -E "passed" build/test-log.txt
  else
    grep -E "^FAIL|error" build/test-log.txt
    echo "Tests failed (the whole log: build/test-log.txt). Nothing was installed."
    exit 1
  fi
fi
echo "== Building and installing"
sh build-all-mac.sh
