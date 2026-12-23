#!/bin/bash
# check-version.sh <tag>: a tag vX.Y.Z[-suffix] publishes project(... VERSION X.Y.Z) of ./CMakeLists.txt
set -euo pipefail

tag="${1:?tag}"
version="$(sed -nE 's/^project\(.*VERSION ([0-9]+(\.[0-9]+)*).*/\1/p' CMakeLists.txt | head -1)"
base="${tag#v}"
base="${base%%-*}"

if [[ "$version" != "$base" ]]; then
    echo "::error title=Version mismatch,file=CMakeLists.txt::tag $tag but project(... VERSION $version) in CMakeLists.txt"
    exit 1
fi
echo "✓ tag $tag = project version $version"
