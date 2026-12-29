#!/bin/bash
# Sourced by build_apk.sh: the manifest (only the permissions the configuration needs) and the main activity

set -euo pipefail

xml_escape() {
    local value="${1//&/\&amp;}"
    value="${value//</\&lt;}"
    value="${value//>/\&gt;}"
    echo "${value//\"/\&quot;}"
}

permission() {
    echo "    <uses-permission android:name=\"$1\" />"
}

write_permissions() {
    local extra

    permission android.permission.INTERNET
    [[ "$UPDATE" != 1 ]] || permission android.permission.REQUEST_INSTALL_PACKAGES
    if [[ "$CAMERA" == 1 ]]; then
        permission android.permission.CAMERA
        echo '    <uses-feature android:name="android.hardware.camera.any" android:required="false" />'
    fi
    if [[ "$MICROPHONE" == 1 ]]; then
        permission android.permission.RECORD_AUDIO
        permission android.permission.MODIFY_AUDIO_SETTINGS
        echo '    <uses-feature android:name="android.hardware.microphone" android:required="false" />'
    fi
    for extra in $PERMISSIONS; do
        [[ "$extra" == *.* ]] || extra="android.permission.$extra"
        permission "$extra"
    done
}

# XID=1: the application must see xid.apk (package visibility of Android 11), nothing else in the manifest
write_queries() {
    [[ "$XID" != 1 ]] || printf '\n\n    <queries>\n        <package android:name="io.github.tsukini22.xid" />\n    </queries>'
}

# The activity of the shell keeps the name <ID>.MainActivity: shortcuts and launchers of an installed application
# stay valid. ACTIVITY= names one of the application instead
write_manifest() {
    local label

    label="$(xml_escape "$NAME")"
    [[ "$label" != [@?]* ]] || label="\\$label"
    {
        cat <<XML
<?xml version="1.0" encoding="utf-8"?>
<manifest xmlns:android="http://schemas.android.com/apk/res/android"
    package="$ID">

$(write_permissions)$(write_queries)

    <application
        android:label="$label"
        android:icon="@drawable/icon"
        android:allowBackup="false"
        android:usesCleartextTraffic="false"
        android:supportsRtl="true"
        android:theme="@style/XShellTheme">

        <activity
            android:name="${ACTIVITY:-$ID.MainActivity}"
            android:exported="true"
            android:launchMode="singleTask"
            android:configChanges="orientation|screenSize|screenLayout|smallestScreenSize|keyboard|keyboardHidden|navigation|uiMode|density"
            android:windowSoftInputMode="adjustResize">
            <intent-filter>
                <action android:name="android.intent.action.MAIN" />
                <category android:name="android.intent.category.LAUNCHER" />
            </intent-filter>
            <intent-filter>
                <action android:name="android.intent.action.VIEW" />
                <category android:name="android.intent.category.DEFAULT" />
                <category android:name="android.intent.category.BROWSABLE" />
                <data android:scheme="$SCHEME" />
            </intent-filter>
        </activity>
XML
        [[ "$UPDATE" != 1 ]] || printf '\n        <receiver\n            android:name="io.github.tsukini22.x.shell.InstallReceiver"\n            android:exported="false" />\n'
        [[ -z "$MANIFEST_APPLICATION" ]] || cat "$MANIFEST_APPLICATION"
        printf '    </application>\n</manifest>\n'
    } > "$1"
}

write_activity() {
    local folder="$1/${ID//./\/}"

    mkdir -p "$folder"
    printf 'package %s;\n\npublic final class MainActivity extends io.github.tsukini22.x.shell.ShellActivity {}\n' "$ID" > "$folder/MainActivity.java"
}

# The theme of the manifest follows the one of the system, the pages with it (prefers-color-scheme)
write_theme() { # <res folder>
    local folder parent
    for folder in values values-night; do
        parent="Theme.DeviceDefault.Light.NoActionBar"
        [[ "$folder" == values-night ]] && parent="Theme.DeviceDefault.NoActionBar"
        mkdir -p "$1/$folder"
        printf '<?xml version="1.0" encoding="utf-8"?>\n<resources>\n    <style name="XShellTheme" parent="@android:style/%s" />\n</resources>\n' "$parent" > "$1/$folder/x_shell_theme.xml"
    done
}
