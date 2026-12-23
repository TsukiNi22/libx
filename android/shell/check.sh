#!/usr/bin/env bash
# check.sh: the tests of the plain Java of the shell (links, versions) on this computer, no Android SDK needed
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
for tool in javac java; do
    command -v "$tool" > /dev/null || { echo "check: $tool is required" >&2; exit 1; }
done

out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
sources="$root/src/io/github/tsukini22/x/shell"
javac -encoding UTF-8 -d "$out" "$sources/Links.java" "$sources/Versions.java" "$root/check/ShellCheck.java"
java -cp "$out" io.github.tsukini22.x.shell.ShellCheck
