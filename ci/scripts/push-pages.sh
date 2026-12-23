#!/bin/bash
# push-pages.sh <checkout of gh-pages> <commit message>: commit what changed and push it
set -euo pipefail

cd "${1:?gh-pages folder}"
message="${2:?commit message}"

git config --global --add safe.directory "$PWD"
git config user.name "github-actions[bot]"
git config user.email "github-actions[bot]@users.noreply.github.com"
git add .
if git diff --cached --quiet; then
    echo "No changes to sync."
    exit 0
fi
git commit -m "$message"

# gh-pages can move meanwhile (another job or a manual push): rebase on it and retry
for attempt in 1 2 3 4 5; do
    if git push origin gh-pages; then
        exit 0
    fi
    echo "Push refused: rebase on the new gh-pages and retry ($attempt/5)..."
    git pull --rebase origin gh-pages
done
echo "::error title=Push::gh-pages not pushed after 5 attempts"
exit 1
