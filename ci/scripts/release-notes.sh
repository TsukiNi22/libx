#!/bin/bash
# release-notes.sh <tag>: its section of ./CHANGELOG.md on the standard output. Sections:
# '## vX.Y.Z - date' or '## [vX.Y.Z-pre] - date'; a pre-release tag without its own takes '## [pre-release]'
set -euo pipefail

tag="${1:?tag}"

section() { # <name>, brackets optional
    awk -v name="$1" '
        BEGIN {gsub(/\./, "\\.", name)}
        $0 ~ "^## \\[?" name "\\]?( |$)" {found = 1; next}
        found && /^## / {exit}
        found {print}
    ' CHANGELOG.md
}

notes="$(section "$tag")"
if [[ "$tag" == *-* ]] && ! grep -q '[^[:space:]]' <<< "$notes"; then
    notes="$(section "pre-release")"
fi

if ! grep -q '[^[:space:]]' <<< "$notes"; then
    echo "::error title=Release notes,file=CHANGELOG.md::no section of $tag in CHANGELOG.md" >&2
    exit 1
fi
printf '%s\n' "$notes"
