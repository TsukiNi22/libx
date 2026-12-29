#!/usr/bin/env bash
# check.sh: the tests of the plain Java of the shell (links, versions, manifests of the libraries) on this computer, no
# Android SDK needed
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
javac -encoding UTF-8 -d "$out" "$root/../xid/src/io/github/tsukini22/x/xid/Delivery.java" "$root/check/DeliveryCheck.java"
java -cp "$out" io.github.tsukini22.x.shell.DeliveryCheck

# All the Java of the shell and of xid against the Android API, when an SDK is there (the CI runners have one)
android="$(ls -1 "${ANDROID_HOME:-/none}"/platforms/*/android.jar 2> /dev/null | sort -V | tail -n 1 || true)"
if [[ -n "$android" ]]; then
    javac -J-Xmx256m -nowarn -encoding UTF-8 -cp "$android" -d "$out/android" "$sources"/*.java \
        "$root"/../xid/src/io/github/tsukini22/x/xid/*.java
    echo "android: compiles against $android"
else
    echo "android: no SDK (ANDROID_HOME), not compiled"
fi

# The merge of the manifest of a library (.aar)
fail() { echo "check: MergeManifest: $*" >&2; exit 1; }
merge() { java "$root/lib/MergeManifest.java" "$out/app.xml" dev.test.app 24 "$@"; }
application() {
    cat > "$out/app.xml" <<'XML'
<manifest xmlns:android="http://schemas.android.com/apk/res/android" package="dev.test.app">
    <application><meta-data android:name="kept" android:value="app" /></application>
</manifest>
XML
}
cat > "$out/lib.xml" <<'XML'
<manifest xmlns:android="http://schemas.android.com/apk/res/android" xmlns:tools="http://schemas.android.com/tools" package="com.lib">
    <uses-sdk android:minSdkVersion="21" />
    <uses-permission android:name="android.permission.READ_CONTACTS" />
    <queries><package android:name="com.lib.service" /></queries>
    <application>
        <meta-data android:name="kept" android:value="library" />
        <activity android:name=".Install" android:exported="false" tools:node="merge" />
        <provider android:name="Files" android:authorities="${applicationId}.files" android:exported="false" />
    </application>
</manifest>
XML
application
merge "$out/lib.xml" 2> "$out/warnings" || fail "a library was refused"
for part in 'android:name="com.lib.Install"' 'android:name="com.lib.Files"' 'android:authorities="dev.test.app.files"' \
    'com.lib.service' 'android:value="app"'; do
    grep -qF "$part" "$out/app.xml" || fail "missing $part"
done
for part in 'android:value="library"' 'READ_CONTACTS' 'tools:node'; do
    ! grep -qF "$part" "$out/app.xml" || fail "merged $part"
done
grep -qF READ_CONTACTS "$out/warnings" || fail "a permission left out without a word"

# Refused: an external entity, a placeholder nothing fills, a newer Android
refused() {
    application
    printf '%s\n' "$1" > "$out/bad.xml"
    ! merge "$out/bad.xml" > /dev/null 2>&1 || fail "accepted: $2"
}
refused '<!DOCTYPE manifest [<!ENTITY x SYSTEM "file:///etc/hostname">]><manifest package="com.lib">&x;</manifest>' "an external entity"
refused '<manifest xmlns:android="http://schemas.android.com/apk/res/android" package="com.lib"><application><meta-data android:name="a" android:value="${other}" /></application></manifest>' "an unknown placeholder"
refused '<manifest xmlns:android="http://schemas.android.com/apk/res/android" package="com.lib"><uses-sdk android:minSdkVersion="30" /></manifest>' "a newer Android"
echo "manifest: ok"
