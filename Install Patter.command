#!/bin/sh
# Double-click this file (in Finder) to test, build and install Patter on this Mac: CLAP, VST3 and AU.
# The same as typing  sh install.sh  in Terminal, in the Patter folder.
cd "$(dirname "$0")" || exit 1
echo "Installing Patter from: $(pwd)"
echo ""
sh install.sh "$@"
status=$?
echo ""
if [ $status -eq 0 ]; then
  echo "Done. In Bitwig: Settings > Locations > rescan (or restart Bitwig), then add Patter (CLAP)."
else
  echo "It stopped with an error (see above). Nothing new was installed if the tests failed."
fi
printf "Press Return to close this window. "
read _
