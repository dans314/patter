#!/bin/bash
# Run by "Test Patter v<version>.command" in the Patter folder (after it has taken the test branch from the bundle):
#   bash tools/mac-run.sh <Patter folder> <branch>
# 1. Builds, tests and installs on this Mac (tools/test-mac.sh).
# 2. Offers to push the test branch to GitHub, which builds and tests the Windows version there.
# 3. When this branch is marked ready (tools/publish-ready: the Windows build of it passed everything), and this Mac's
#    tests passed, offers to publish it to the website (tools/publish-mac.sh).
set -u
PATTER="$1"
BR="$2"
SRC="$(cd "$(dirname "$0")/.." && pwd)"
VER="$(sed -n 's/^project(Patter VERSION \([0-9.]*\).*/\1/p' "$SRC/CMakeLists.txt")"

bash "$SRC/tools/test-mac.sh" "$PATTER"
status=$?
cd "$PATTER" || exit 1
# a drive that keeps macOS metadata in "._" files puts them beside git's packs too; git then prints errors about them
find .git/objects -name '._*' -type f -delete 2>/dev/null

pushed=1
echo
read -r -p "Push the branch $BR to GitHub now, so GitHub builds and tests the Windows version? [y/N] " a
case "$a" in
  y|Y|yes|Yes)
    if command -v gh >/dev/null 2>&1 && gh auth status >/dev/null 2>&1; then gh auth setup-git >/dev/null 2>&1 || true; fi
    if git push -f -u origin "$BR"; then
      pushed=0
      echo "Pushed. Tell Claude: it follows the Windows build on GitHub."
    else
      echo "The push did not go through (nothing is lost). If GitHub asked you to sign in:"
      echo "  brew install gh && gh auth login     (GitHub.com, HTTPS, Login with a web browser), then double-click this again."
    fi
    ;;
  *) echo "Not pushed. You can push later with:  git push -u origin $BR" ;;
esac

# the Windows build of what was just pushed: its result on GitHub (waits for it, up to 30 minutes)
windows_result() {
  local sha url run st i
  sha="$(git rev-parse "$BR")"
  url="repos/dans314/patter/actions/workflows/build.yml/runs?head_sha=$sha"
  for i in $(seq 1 30); do
    if command -v gh >/dev/null 2>&1 && gh auth status >/dev/null 2>&1; then
      run="$(gh api "$url" --jq '.workflow_runs[0] | .status + " " + (.conclusion // "none")' 2>/dev/null)"
    else
      run="$(curl -fsSL "https://api.github.com/$url" 2>/dev/null | /usr/bin/python3 -c 'import json,sys
r = json.load(sys.stdin).get("workflow_runs") or []
print((r[0]["status"] + " " + (r[0]["conclusion"] or "none")) if r else "")' 2>/dev/null)"
    fi
    st="${run%% *}"
    if [ "$st" = "completed" ]; then echo "${run#* }"; return; fi
    printf '  Windows build on GitHub: %s (%d min)\n' "${st:-waiting to start}" "$((i - 1))" >&2
    sleep 60
  done
  echo "timeout"
}

if [ -f "$SRC/tools/publish-ready" ]; then
  echo
  if [ $status -ne 0 ]; then
    echo "Not offering to publish v$VER: a check failed on this Mac (see the summary above)."
  elif [ $pushed -ne 0 ]; then
    echo "Not offering to publish v$VER: the branch was not pushed, so its Windows build has not run."
  else
    echo "Waiting for the Windows build and its tests on GitHub (about 10 minutes)..."
    w="$(windows_result)"
    if [ "$w" != "success" ]; then
      echo "The Windows build did not pass (result: $w). Not publishing. Tell Claude: it reads the build's log."
      exit 1
    fi
    echo "v$VER passed on this Mac, and its Windows build passed on GitHub."
    read -r -p "Publish v$VER to the website now? (merges $BR into main, adds the Mac zip to downloads/, pushes main) [y/N] " a
    case "$a" in
      y|Y|yes|Yes) bash "$SRC/tools/publish-mac.sh" "$PATTER" "$BR" "$VER" || status=1 ;;
      *) echo "Not published. Double-click this again when you want to." ;;
    esac
  fi
fi
exit $status
