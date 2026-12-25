#!/usr/bin/env bash
# build_native.sh [<libx>] <output.aar>: the PAKE and Argon2id (Botan of libx) for the three ABIs of Android, needs the NDK
# <libx>: a checkout of libx or the prefix it is installed in (default: the one this script belongs to)
set -euo pipefail

die() { echo "build_native: $*" >&2; exit 1; }

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
if (($# > 1)); then
    libx="$1"
    shift
elif [[ -d "$here/pairing" ]]; then
    libx="$here/../../../../.." # installed: <prefix>/share/libx/android/xid/native
else
    libx="$here/../../.."
fi
output="${1:?output .aar}"
ndk="${ANDROID_NDK_HOME:-${ANDROID_NDK_ROOT:-}}"
utils="${UTILS_INCLUDE:-/usr/include/utils}"
pairing="$libx/src/x/security/pairing"
[[ -f "$pairing/Pake.cpp" ]] || pairing="$libx/share/libx/android/xid/native/pairing"
api=29

[[ -d "$ndk" ]] || die "ANDROID_NDK_HOME is not set to an NDK"
[[ -f "$pairing/Pake.cpp" && -f "$libx/include/x/security/pairing/Pake.hpp" ]] || die "no PAKE in $libx"
[[ -d "$utils" ]] || die "headers of libutils missing ($utils)"
toolchain=("$ndk"/toolchains/llvm/prebuilt/*/bin)

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/include" "$work/aar/jni" "$(dirname "$output")"
# The headers of libutils and of libx alone: -I/usr/include would give the headers of this computer to the compiler
cp -r "$utils" "$work/include/utils"
cp -r "$libx/include/x" "$work/include/x"

for target in arm64-v8a:aarch64-linux-android armeabi-v7a:armv7a-linux-androideabi x86_64:x86_64-linux-android; do
    abi="${target%%:*}"
    mkdir -p "$work/aar/jni/$abi"
    "${toolchain[0]}/${target#*:}$api-clang++" -std=c++20 -O2 -fPIC -shared -fvisibility=hidden -static-libstdc++ \
        -ffunction-sections -fdata-sections -Wl,--gc-sections -Wl,--exclude-libs,ALL -Wl,-z,max-page-size=16384 \
        -I"$work/include" -I"$pairing/botan" \
        "$here/pake_jni.cpp" "$pairing/Pake.cpp" "$pairing/botan/botan_all_linux.cpp" \
        -o "$work/aar/jni/$abi/libxidpake.so"
done

printf '<?xml version="1.0" encoding="utf-8"?>\n<manifest xmlns:android="http://schemas.android.com/apk/res/android" package="io.github.tsukini22.xid.pake" />\n' \
    > "$work/aar/AndroidManifest.xml"
(cd "$work/aar" && zip -qr "$work/pake.aar" AndroidManifest.xml jni)
mv "$work/pake.aar" "$output"
