#!/bin/bash
# scripts.sh <folder of the CI scripts>: the scripts against a small project made in a temporary folder
set -euo pipefail

scripts="${1:?scripts}"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"

failures=0
expect() { # <0 or 1: success or failure> <command>...
    local wanted="$1" got=0
    shift
    "$@" > output 2>&1 || got=1
    if [[ "$got" -ne "$wanted" ]]; then
        echo "FAIL (wanted $wanted): $*"
        cat output
        failures=$((failures + 1))
    fi
}

printf 'project(demo VERSION 1.2.3 LANGUAGES CXX)\n' > CMakeLists.txt
printf '# Changelog\n\n## v1.2.3 - 2026-12-23\n- first\n\n## [pre-release]\n- next\n\n## v1.2.2 - 2026-12-01\n- old\n' > CHANGELOG.md

# check-version.sh
expect 0 bash "$scripts/check-version.sh" v1.2.3
expect 0 bash "$scripts/check-version.sh" v1.2.3-pre
expect 1 bash "$scripts/check-version.sh" v1.3.0

# release-notes.sh
expect 0 bash "$scripts/release-notes.sh" v1.2.3
expect 0 grep -qx -- '- first' output
expect 0 bash "$scripts/release-notes.sh" v1.3.0-pre
expect 1 bash "$scripts/release-notes.sh" v9.9.9

# bundle-windows.sh, when the cross compiler and zip are there
if command -v x86_64-w64-mingw32-g++ > /dev/null && command -v zip > /dev/null && command -v unzip > /dev/null; then
    printf '#include <iostream>\nint main(void) {std::cout << "demo";}\n' > main.cpp
    printf 'notes\n' > NOTES
    x86_64-w64-mingw32-g++ main.cpp -o demo.exe
    expect 0 bash "$scripts/bundle-windows.sh" demo.exe dist/demo-windows-x64.zip NOTES
    unzip -Z1 dist/demo-windows-x64.zip > content
    for file in demo.exe NOTES libstdc++-6.dll; do
        expect 0 grep -qxF -- "demo-windows-x64/$file" content
    done
    expect 1 bash "$scripts/bundle-windows.sh" missing.exe dist/missing.zip
else
    echo "skipped: bundle-windows.sh (no cross compiler or zip)"
fi

[[ "$failures" -eq 0 ]] && echo "CI scripts: ok"
