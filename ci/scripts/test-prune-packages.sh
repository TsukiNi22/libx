#!/bin/bash
# test-prune-packages.sh: the keep rule of prune-packages.sh on made up version lists and files
set -euo pipefail

script="$(dirname "$(realpath "$0")")/prune-packages.sh"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
failed=0

# <what> <expected> <got>
check() {
    if [[ "$2" != "$3" ]]; then
        echo "FAIL $1: expected '$2', got '$3'"
        failed=1
    fi
}
# <verdict> [options of the script]: the files of $work/list with that verdict, one line
of() {
    local verdict="$1"
    shift
    bash "$script" --select "$@" < "$work/list" | awk -v wanted="$verdict" '$1 == wanted {print $2}' | tr '\n' ' ' | sed 's/ $//'
}
# <version>...: one line of the package "app" for each, the file named as the version
app() {
    local at
    for at in "$@"; do
        echo "$at app $at-1"
    done
}

# Majors, minors, fixes
app 1.0.0 2.0.0 3.0.0 4.0.0 5.0.0 6.0.0 7.0.0 7.1.0 7.2.0 7.3.0 7.4.0 7.4.1 7.4.2 > "$work/list"
check "5 majors, 3 minors, 1 fix" "1.0.0 2.0.0 7.1.0 7.4.1" "$(of drop)"
# Ordered by number, not as text
app 0.2.0 0.9.0 0.10.0 0.11.0 > "$work/list"
check "numbers" "0.2.0" "$(of drop)"
# The newest stable is kept whatever its kind
app 1.1.0 1.2.0 1.3.0 1.4.0 1.4.1 > "$work/list"
check "newest fix" "1.1.0" "$(of drop)"

# Only the last pre-release, its build number counted
{
    app 1.0.0
    echo "a app-pre 1.1.0-7"
    echo "b app-pre 1.1.0-12"
    echo "c app-pre 1.1.0-9"
} > "$work/list"
check "last pre-release" "a c" "$(of drop)"

# A package which left the releases keeps its newest version
{
    app 3.0.0 3.1.0 3.2.0 3.3.0 3.4.0
    echo "old tool 2.5.0-1"
} > "$work/list"
check "newest of each package" "3.1.0" "$(of drop)"

# What a kept package requires, and what that one requires
{
    echo "1.1.0 app 1.1.0-1 base=0.5.0"
    app 1.2.0 1.3.0 1.4.0 1.5.0
    echo "plug plugin 2.0.0-1 app=1.1.0-1"
    echo "base5 base 0.5.0-1"
    echo "base6 base 0.6.0-1"
} > "$work/list"
check "required by a kept package" "1.2.0" "$(of drop)"
app 1.1.0 1.2.0 1.3.0 1.4.0 1.5.0 > "$work/list"
check "--keep <version>" "1.2.0" "$(of drop --keep 1.1.0)"
check "--keep <package>=<version>" "1.1.0" "$(of drop --keep app=1.2.0)"

# Files: a dry run removes nothing, --apply removes what it listed and the signatures
site="$work/site"
mkdir -p "$site/windows" "$site/docs"
for at in 1.1.0 1.2.0 1.3.0 1.4.0; do
    : > "$site/windows/app-$at-win64-setup.exe"
    : > "$site/windows/app-$at-win64-setup.exe.sig"
done
: > "$site/windows/app-pre-1.5.0-3-win64.zip"
: > "$site/windows/app-pre-1.5.0-4-win64.zip"
: > "$site/windows/latest.zip"
: > "$site/docs/app-0.1.0-example.zip"
files() { (cd "$site" && find . -type f | sed 's|^\./||' | sort | tr '\n' ' '); }
all="$(files)"
bash "$script" "$site" > "$work/report"
check "dry run" "$all" "$(files)"
check "dry run report" "2 files" "$(grep -o '^[0-9]* files' "$work/report")"
bash "$script" --apply "$site" > "$work/report"
check "apply" "docs/app-0.1.0-example.zip windows/app-1.2.0-win64-setup.exe windows/app-1.2.0-win64-setup.exe.sig \
windows/app-1.3.0-win64-setup.exe windows/app-1.3.0-win64-setup.exe.sig windows/app-1.4.0-win64-setup.exe \
windows/app-1.4.0-win64-setup.exe.sig windows/app-pre-1.5.0-4-win64.zip windows/latest.zip " "$(files)"

if [[ "$failed" = 0 ]]; then echo "✓ prune-packages rule ok"; fi
exit "$failed"
