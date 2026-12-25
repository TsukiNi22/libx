#!/bin/bash
# Sourced by build_apk.sh: app.conf (bash assignments, the file of the application) -> checked variables

set -euo pipefail

# Path of app.conf, relative to its folder
from_conf() {
    [[ -z "$1" || "$1" == /* ]] && echo "$1" || echo "$CONF_DIR/$1"
}

# shellcheck disable=SC1090,SC2034 # sources app.conf, its variables are read by the scripts that source this file
load_config() {
    [[ -f "$1" ]] || die "no such file: $1"
    CONF_DIR="$(cd "$(dirname "$1")" && pwd)"

    # identity
    ID="" NAME="" SCHEME="" ICON="" VERSION="" VERSION_FROM="" VERSION_CODE=""
    # behavior
    PORT=443 APK="" PREFERENCES="" ACCENT="#3ddc97" START_PATH="/" UPDATE=1 UPDATE_SITE="" QR=1 CAMERA="" MICROPHONE=0 KEEP_AWAKE=1
    # texts of the connect screen
    EYEBROW="" EYEBROW_FR="" TITLE="" TITLE_FR="" LEAD="" LEAD_FR=""
    # native code of the application
    HOOK="" SOURCES="" ASSETS="" RES="" PERMISSIONS="" MANIFEST_APPLICATION="" AARS="" ACTIVITY=""
    # package
    MIN_SDK="" KEYSTORE="" KEY_ALIAS=""
    # identity of xid (android/xid)
    XID=0
    source "$CONF_DIR/$(basename "$1")"

    [[ "$ID" =~ ^[A-Za-z][A-Za-z0-9_]*(\.[A-Za-z][A-Za-z0-9_]*)+$ ]] || die "ID must be an application id (a.b.c): '$ID'"
    [[ -n "$NAME" ]] || die "NAME is missing"
    [[ "$SCHEME" =~ ^[a-z][a-z0-9.+-]*$ && ! "$SCHEME" =~ ^https?$ ]] || die "SCHEME must be a url scheme of the application: '$SCHEME'"
    [[ "$PORT" =~ ^[0-9]+$ ]] && ((PORT > 0 && PORT < 65536)) || die "PORT out of range: '$PORT'"
    [[ "$ACCENT" =~ ^#[0-9A-Fa-f]{6}$ ]] || die "ACCENT must be #rrggbb: '$ACCENT'"
    [[ -z "$UPDATE_SITE" || "$UPDATE_SITE" == https://*/ ]] || die "UPDATE_SITE must be an https folder ending with /"
    [[ "$XID" =~ ^[01]$ ]] || die "XID must be 0 or 1: '$XID'"
    # the identity of xid starts at Android 10, an application which takes older phones guards its calls (Xid.supported())
    MIN_SDK="${MIN_SDK:-$([[ "$XID" == 1 ]] && echo 29 || echo 24)}"

    ICON="$(from_conf "$ICON")"
    [[ -f "$ICON" && ( "$ICON" == *.png || "$ICON" == *.xml ) ]] || die "ICON must be a .png or a vector .xml: '$ICON'"
    SOURCES="$(from_conf "$SOURCES")"
    ASSETS="$(from_conf "$ASSETS")"
    RES="$(from_conf "$RES")"
    MANIFEST_APPLICATION="$(from_conf "$MANIFEST_APPLICATION")"
    AAR_FILES=()
    local aar
    for aar in $AARS; do
        aar="$(from_conf "$aar")"
        [[ "$aar" == *.aar && -f "$aar" ]] || die "AARS: no such .aar file: '$aar'"
        AAR_FILES+=("$aar")
    done
    [[ -z "$ACTIVITY" || "$ACTIVITY" =~ ^[A-Za-z_][A-Za-z0-9_]*(\.[A-Za-z_][A-Za-z0-9_]*)+$ ]] || die "ACTIVITY must be a full java class name: '$ACTIVITY'"
    KEYSTORE="$(from_conf "${KEYSTORE:-release.jks}")"
    KEY_ALIAS="${KEY_ALIAS:-$SCHEME}"
    APK="${APK:-$SCHEME}"
    [[ "$APK" =~ ^[A-Za-z0-9._-]+$ ]] || die "APK must be a file name: '$APK'"
    PREFERENCES="${PREFERENCES:-$SCHEME}"
    CAMERA="${CAMERA:-$QR}"
    [[ "$QR" == 1 ]] && CAMERA=1

    # Version: VERSION, else project(... VERSION x.y.z) of VERSION_FROM + the build number (commits): x.y.z.n
    local build=""
    if [[ -z "$VERSION" ]]; then
        [[ -n "$VERSION_FROM" ]] || die "VERSION or VERSION_FROM is missing"
        VERSION="$(sed -n 's/^project([^)]*VERSION \([0-9][0-9.]*\).*/\1/p' "$(from_conf "$VERSION_FROM")" | head -1)"
        [[ -n "$VERSION" ]] || die "version not found in $VERSION_FROM"
        build="$(git -C "$CONF_DIR" rev-list --count HEAD 2> /dev/null || echo 0)"
        VERSION="$VERSION.$build"
    fi
    [[ "$VERSION" =~ ^[0-9]+(\.[0-9]+){0,3}$ ]] || die "VERSION must be x.y.z[.n]: '$VERSION'"
    local major minor patch number
    IFS=. read -r major minor patch number <<< "$VERSION"
    # code = (x * 10000 + y * 100 + z) * 1000 + n: a new build of the same version is an update
    VERSION_CODE="${VERSION_CODE:-$(( (10#${major:-0} * 10000 + 10#${minor:-0} * 100 + 10#${patch:-0}) * 1000 + 10#${number:-0} ))}"
}

# One line of a java properties file
property() {
    local value="${2//\\/\\\\}"
    printf '%s=%s\n' "$1" "${value//$'\n'/\\n}"
}

write_properties() {
    {
        property name "$NAME"
        property scheme "$SCHEME"
        property port "$PORT"
        property preferences "$PREFERENCES"
        property apk "$APK"
        property accent "$ACCENT"
        property startPath "$START_PATH"
        property update "$UPDATE"
        property updateSite "$UPDATE_SITE"
        property qr "$QR"
        property microphone "$MICROPHONE"
        property keepAwake "$KEEP_AWAKE"
        property hook "$HOOK"
        property eyebrow "$EYEBROW"
        property eyebrowFr "$EYEBROW_FR"
        property title "$TITLE"
        property titleFr "$TITLE_FR"
        property lead "$LEAD"
        property leadFr "$LEAD_FR"
    } > "$1"
}
