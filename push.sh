#!/bin/sh
# Saves everything in the Patter folder to git and pushes it to GitHub.
#   sh push.sh "what changed"
# The first time, it makes the GitHub repository (private) with the GitHub CLI if you have it
# (brew install gh, then gh auth login); otherwise it tells you the two steps to do by hand.
# To use another repository:  PATTER_REPO=https://github.com/you/name.git sh push.sh "message"
set -e
cd "$(dirname "$0")"
MSG="${1:-Update}"
command -v git >/dev/null 2>&1 || { echo "git is missing: install the command line tools (xcode-select --install)"; exit 1; }
[ -d .git ] || git init -q -b main
BRANCH="$(git symbolic-ref --short HEAD 2>/dev/null || echo main)"
# old builds and mockups stay on the Mac only (see .gitignore): stop tracking any that were committed before
git rm -r -q --cached --ignore-unmatch _backups _update >/dev/null 2>&1 || true
git ls-files -z -- "*.tgz" "*mockup*.html" "*-screens.html" | xargs -0 git rm -q --cached --ignore-unmatch >/dev/null 2>&1 || true
git add -A
if git rev-parse -q --verify HEAD >/dev/null && [ "$(git rev-list --count HEAD)" = 1 ] \
   && ! git rev-parse -q --verify "refs/remotes/origin/$BRANCH" >/dev/null; then
  # never pushed and only one commit: fold the changes into it, so the old builds it held are not uploaded
  git commit -q --amend -m "$MSG" && echo "Committed: $MSG"
elif git diff --cached --quiet; then
  echo "Nothing new to commit."
else
  git commit -q -m "$MSG" && echo "Committed: $MSG"
fi
if ! git remote get-url origin >/dev/null 2>&1; then
  if [ -n "$PATTER_REPO" ]; then
    git remote add origin "$PATTER_REPO"
  elif command -v gh >/dev/null 2>&1 && gh auth status >/dev/null 2>&1; then
    echo "Making the GitHub repository 'patter' (private)..."
    gh repo create patter --private --source . --remote origin
  else
    echo ""
    echo "No GitHub repository yet. Either:"
    echo "  1. brew install gh && gh auth login, then run  sh push.sh  again, or"
    echo "  2. make an empty repository named patter at https://github.com/new, then run"
    echo "     PATTER_REPO=https://github.com/<you>/patter.git sh push.sh"
    exit 1
  fi
fi
# git signs in to GitHub with the GitHub CLI's login, if you have it (a GitHub password alone is refused)
if command -v gh >/dev/null 2>&1 && gh auth status >/dev/null 2>&1; then gh auth setup-git >/dev/null 2>&1 || true; fi
if git push -u origin "$BRANCH"; then
  echo "Pushed to $(git remote get-url origin) ($BRANCH)."
else
  echo ""
  echo "The push did not go through (your work is saved here, in git; nothing is lost)."
  if ! command -v gh >/dev/null 2>&1; then
    echo "Easiest fix: install the GitHub CLI and sign in, then push again:"
    echo "  brew install gh && gh auth login     (pick GitHub.com, HTTPS, and 'Login with a web browser')"
  elif ! gh auth status >/dev/null 2>&1; then
    echo "Sign in to GitHub, then push again:   gh auth login"
  else
    echo "GitHub refused it: read the lines just above. If it says 'rejected' or 'fetch first', GitHub has"
    echo "commits this folder doesn't: run  git pull --rebase origin $BRANCH  then push again."
  fi
  exit 1
fi
