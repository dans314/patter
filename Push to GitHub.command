#!/bin/sh
# Double-click this file (in Finder) to save everything in the Patter folder to git and push it to GitHub.
# The same as typing  sh push.sh "what changed"  in Terminal. The first time, it makes a private "patter"
# repository with the GitHub CLI if you have it (brew install gh, then gh auth login).
cd "$(dirname "$0")" || exit 1
printf "What changed? (press Return for \"Update\"): "
read msg
sh push.sh "${msg:-Update}"
echo ""
printf "Press Return to close this window. "
read _
