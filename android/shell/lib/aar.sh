#!/bin/bash
# Sourced by build_apk.sh: the .aar libraries of AARS=, without Gradle (classes, native libraries, resources, assets,
# manifest)

set -euo pipefail

# <work folder>: unpacked there, what the next steps need goes in AAR_JARS, AAR_MANIFESTS, AAR_RES and AAR_PACKAGES
unpack_aars() {
    local number=0 aar folder jar package

    AAR_JARS=() AAR_MANIFESTS=() AAR_RES=() AAR_PACKAGES=()
    for aar in "${AAR_FILES[@]}"; do
        number=$((number + 1))
        folder="$1/aar/$number"
        mkdir -p "$folder"
        unzip -q "$aar" -d "$folder" || die "AARS: cannot unpack $aar"
        [[ -z "$(find "$folder" -type l -print -quit)" ]] || die "AARS: symbolic link in $aar"
        [[ -f "$folder/AndroidManifest.xml" ]] || die "AARS: no AndroidManifest.xml in $aar"
        AAR_MANIFESTS+=("$folder/AndroidManifest.xml")
        for jar in "$folder/classes.jar" "$folder"/libs/*.jar; do
            [[ ! -f "$jar" ]] || AAR_JARS+=("$jar")
        done
        if [[ -d "$folder/jni" ]]; then
            mkdir -p "$1/native/lib"
            cp -r "$folder/jni/." "$1/native/lib/"
        fi
        [[ ! -d "$folder/assets" ]] || cp -r "$folder/assets/." "$1/assets/"
        if [[ -d "$folder/res" && -n "$(find "$folder/res" -type f -print -quit)" ]]; then
            "$TOOLS/aapt2" compile --dir "$folder/res" -o "$1/aar/$number.zip"
            package="$(sed -n 's/.*[[:space:]]package="\([A-Za-z0-9_.]*\)".*/\1/p' "$folder/AndroidManifest.xml" | head -1)"
            [[ -n "$package" ]] || die "AARS: no package in the manifest of $aar"
            AAR_RES+=("$1/aar/$number.zip")
            AAR_PACKAGES+=("$package")
        fi
    done
}
