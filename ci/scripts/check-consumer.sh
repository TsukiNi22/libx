#!/bin/bash
# check-consumer.sh <libx checkout>: the install check of the packages of libx, in the container where they were just
# installed (as root): the consumer of the tests is built against them and run
set -euo pipefail

source="$(realpath "${1:?libx checkout}")"
family="$(. /etc/os-release && echo "$ID")"

case "$family" in
    fedora)
        dnf install -y -q gcc-c++ clang cmake make
        ;;
    debian | ubuntu)
        apt-get install -y -qq --no-install-recommends g++ clang libclang-rt-dev cmake make > /dev/null
        ;;
    arch)
        pacman -S --noconfirm --needed gcc clang compiler-rt cmake make > /dev/null
        ;;
esac

build="$(mktemp -d)"
trap 'rm -rf "$build"' EXIT
for type in Debug Optimized; do
    cmake -S "$source/tests/consumer" -B "$build/$type" -DCMAKE_BUILD_TYPE="$type"
    cmake --build "$build/$type"
    "$build/$type/consumer"
done
echo "✓ packages of libx: consumer built and run"
