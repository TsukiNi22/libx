#!/usr/bin/env bash
# build_apk.sh <app.conf> [<output folder>]: the Android application of a program, without Gradle (aapt2, javac, d8,
# zipalign, apksigner)
#   output (default: build/ beside app.conf): <APK>.apk, version.txt, version.json (version + sha256, for UPDATE_SITE)
# Environment:
#   ANDROID_HOME / ANDROID_SDK_ROOT   SDK folder (default ~/Android/Sdk)
#   X_ANDROID_BUILD_TOOLS             build-tools version (default: the newest installed)
#   X_ANDROID_PLATFORM                platform (default: the newest android-NN installed)
#   X_KEYSTORE_PASS                   password of the keystore (default "<KEY_ALIAS>-local")
# The keys of app.conf are described in README.md
set -euo pipefail

SHELL_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
die() { echo "build_apk: $*" >&2; exit 1; }

source "$SHELL_DIR/lib/config.sh"
source "$SHELL_DIR/lib/manifest.sh"
source "$SHELL_DIR/lib/aar.sh"

[[ $# -ge 1 && $# -le 2 ]] || die "usage: build_apk.sh <app.conf> [<output folder>]"
load_config "$1"
OUT="${2:-$CONF_DIR/build}"

# Tools
SDK="${ANDROID_HOME:-${ANDROID_SDK_ROOT:-$HOME/Android/Sdk}}"
[[ -d "$SDK" ]] || die "Android SDK not found ($SDK): set ANDROID_HOME"
TOOLS_VERSION="${X_ANDROID_BUILD_TOOLS:-$(find "$SDK/build-tools" -mindepth 1 -maxdepth 1 -printf '%f\n' | sort -V | tail -1)}"
TOOLS="$SDK/build-tools/$TOOLS_VERSION"
PLATFORM="${X_ANDROID_PLATFORM:-$(find "$SDK/platforms" -mindepth 1 -maxdepth 1 -regex '.*/android-[0-9]+' -printf '%f\n' | sort -V | tail -1)}"
ANDROID_JAR="$SDK/platforms/$PLATFORM/android.jar"
[[ -x "$TOOLS/aapt2" ]] || die "aapt2 missing in $TOOLS"
[[ -f "$ANDROID_JAR" ]] || die "android.jar missing ($ANDROID_JAR)"
for tool in javac java keytool zip unzip sha256sum; do command -v "$tool" > /dev/null || die "$tool is required"; done
TARGET_SDK="${PLATFORM#android-}"
TARGET_SDK="${TARGET_SDK%%.*}"

echo "build_apk: $NAME $VERSION ($VERSION_CODE), build-tools $TOOLS_VERSION, $PLATFORM"
WORK="$OUT/work"
rm -rf "$WORK"
mkdir -p "$WORK"/{gen,classes,dex,assets,res/drawable}

# XID=1: the library of android/xid, beside this folder; its native part is built here, with the NDK
XID_DIR="$SHELL_DIR/../xid"
if [[ "$XID" == 1 ]]; then
    [[ -f "$XID_DIR/native/build_native.sh" ]] || die "XID: no library in $XID_DIR"
    bash "$XID_DIR/native/build_native.sh" "$WORK/xidpake.aar"
    AAR_FILES+=("$WORK/xidpake.aar")
fi

# Libraries (first: what the application gives wins over what they bring)
unpack_aars "$WORK"

# Assets: the configuration read by the application, the scanner page and its decoder, those of the application
write_properties "$WORK/assets/shell.properties"
if [[ "$QR" == 1 ]]; then
    cp "$SHELL_DIR/assets/scan.html" "$SHELL_DIR/vendor/jsQR.js" "$WORK/assets/"
fi
[[ -z "$ASSETS" ]] || cp -r "$ASSETS/." "$WORK/assets/"

# Resources + manifest
[[ -z "$RES" ]] || cp -r "$RES/." "$WORK/res/"
cp "$ICON" "$WORK/res/drawable/icon.${ICON##*.}"
write_theme "$WORK/res"
write_manifest "$WORK/AndroidManifest.xml"
if [[ ${#AAR_MANIFESTS[@]} -gt 0 ]]; then
    java "$SHELL_DIR/lib/MergeManifest.java" "$WORK/AndroidManifest.xml" "$ID" "$MIN_SDK" "${AAR_MANIFESTS[@]}"
fi
"$TOOLS/aapt2" compile --dir "$WORK/res" -o "$WORK/res.zip"
RESOURCES=("$WORK/res.zip")
if [[ ${#AAR_RES[@]} -gt 0 ]]; then
    RESOURCES=("${AAR_RES[@]}" -R "$WORK/res.zip" --auto-add-overlay)
    for package in "${AAR_PACKAGES[@]}"; do
        RESOURCES+=(--extra-packages "$package")
    done
fi
"$TOOLS/aapt2" link -I "$ANDROID_JAR" --manifest "$WORK/AndroidManifest.xml" -o "$WORK/base.apk" \
    --java "$WORK/gen" --min-sdk-version "$MIN_SDK" --target-sdk-version "$TARGET_SDK" \
    --version-code "$VERSION_CODE" --version-name "$VERSION" -A "$WORK/assets" "${RESOURCES[@]}"

# Java -> dex: the shell, the sources of the application, its main activity, the classes of the libraries
[[ -n "$ACTIVITY" ]] || write_activity "$WORK/gen"
CLASSPATH_JARS="$ANDROID_JAR"
for jar in "${AAR_JARS[@]}"; do CLASSPATH_JARS+=":$jar"; done
SOURCE_DIRS=("$SHELL_DIR/src" "$WORK/gen")
[[ "$XID" != 1 ]] || SOURCE_DIRS+=("$XID_DIR/src")
[[ -z "$SOURCES" ]] || SOURCE_DIRS+=("$SOURCES")
find "${SOURCE_DIRS[@]}" -name '*.java' > "$WORK/sources.txt"
javac --release 11 -encoding UTF-8 -classpath "$CLASSPATH_JARS" -d "$WORK/classes" @"$WORK/sources.txt"
[[ -z "$ACTIVITY" || -f "$WORK/classes/${ACTIVITY//.//}.class" ]] || die "ACTIVITY: no such class in SOURCES: $ACTIVITY"
find "$WORK/classes" -name '*.class' > "$WORK/classes.txt"
"$TOOLS/d8" --release --min-api "$MIN_SDK" --lib "$ANDROID_JAR" --output "$WORK/dex" @"$WORK/classes.txt" "${AAR_JARS[@]}"
(cd "$WORK/dex" && zip -qj ../base.apk classes*.dex)
# The native libraries are stored as they are: zipalign -p aligns them on the pages
[[ ! -d "$WORK/native" ]] || (cd "$WORK/native" && zip -qr0 ../base.apk lib)

# Align + sign (a local key is generated once, never committed; the CI gives its own)
"$TOOLS/zipalign" -p -f 4 "$WORK/base.apk" "$WORK/aligned.apk"
PASS="${X_KEYSTORE_PASS:-$KEY_ALIAS-local}"
if [[ ! -f "$KEYSTORE" ]]; then
    echo "build_apk: generating the signing key $KEYSTORE"
    keytool -genkeypair -keystore "$KEYSTORE" -storepass "$PASS" -keypass "$PASS" -alias "$KEY_ALIAS" \
        -keyalg EC -groupname secp256r1 -sigalg SHA256withECDSA -validity 10000 -dname "CN=$KEY_ALIAS" > /dev/null
    chmod 600 "$KEYSTORE"
fi
# the password goes through the environment, not the command line seen by the other users
X_PASS="$PASS" "$TOOLS/apksigner" sign --ks "$KEYSTORE" --ks-pass env:X_PASS --ks-key-alias "$KEY_ALIAS" \
    --out "$OUT/$APK.apk" "$WORK/aligned.apk"
"$TOOLS/apksigner" verify "$OUT/$APK.apk"
echo "$VERSION" > "$OUT/version.txt"
printf '{"version": "%s", "sha256": "%s"}\n' "$VERSION" "$(sha256sum "$OUT/$APK.apk" | cut -d' ' -f1)" > "$OUT/version.json"
rm -rf "$WORK" "$OUT/$APK.apk.idsig"
echo "build_apk: $OUT/$APK.apk ($(du -h "$OUT/$APK.apk" | cut -f1))"
