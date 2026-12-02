#!/bin/bash
# Publishes a tested version to the website (GitHub Pages from main /docs):
#   bash tools/publish-mac.sh <Patter folder> <test branch> <version>
# In the Patter folder, on main: commits your own changes to tracked files first (as Push to GitHub does), merges the
# test branch, adds the Mac zip made by the tests (build/test-results-v<version>/) to downloads/, and pushes main.
# GitHub then builds the Windows version, tests it, and adds its zip to downloads/ when everything passes.
set -u
PATTER="$1"
BR="$2"
VER="$3"
ZIP="$PATTER/build/test-results-v$VER/Patter-v$VER-mac.zip"
cd "$PATTER" || exit 1
[ -f "$ZIP" ] || { echo "No Mac zip at $ZIP: the tests on this Mac must pass first."; exit 1; }
here="$(git rev-parse --abbrev-ref HEAD)"
[ "$here" = "main" ] || { echo "This folder is on the branch $here; publishing needs main (git checkout main)."; exit 1; }

if ! git diff --quiet; then
  echo "Committing your own changes first:"
  git diff --stat | sed 's/^/  /'
  git commit -qam "Local changes before v$VER" || { echo "Could not commit them: nothing was published."; exit 1; }
fi
find .git/objects -name '._*' -type f -delete 2>/dev/null # macOS metadata files beside git's packs (see mac-run.sh)
if ! git merge --no-edit "$BR"; then
  git merge --abort 2>/dev/null
  echo "The merge of $BR did not go through: main is as it was, nothing was published."
  exit 1
fi
mkdir -p downloads
cp "$ZIP" downloads/
git add "downloads/Patter-v$VER-mac.zip"
git commit -qm "Mac download v$VER" || true

find .git/objects -name '._*' -type f -delete 2>/dev/null
if command -v gh >/dev/null 2>&1 && gh auth status >/dev/null 2>&1; then gh auth setup-git >/dev/null 2>&1 || true; fi
if git push -u origin main; then
  echo
  echo "Published main. In a few minutes GitHub adds the Windows zip (after its tests pass), and the site updates."
  echo "Once: on github.com, dans314/patter > Settings > Pages: Deploy from a branch, main, /docs."
  echo "Tell Claude: it checks the Windows build and the site."
else
  echo "The push did not go through: main is merged here but not on GitHub. Double-click Push to GitHub.command, or run"
  echo "  git push -u origin main"
  exit 1
fi
