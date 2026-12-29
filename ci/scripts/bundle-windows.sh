#!/bin/bash
# bundle-windows.sh <program.exe> <archive.zip> [<file or folder>...]: a zip holding the program, every DLL it
# imports (recursively, with the Qt plugins of a Qt program), the licences of what comes from the MinGW sysroot
# (licenses/<package>/) and the given files. A DLL neither found nor of Windows is an error
# Environment: MINGW_SYSROOT, OBJDUMP, STRIP, and
#   BUNDLE_DLL_PATH     folders (':' separated) of the DLLs built by the project or the CI, their licences are not collected
#   BUNDLE_QT_PLUGINS   other Qt plugins to ship, as <folder>/<plugin>.dll
#   BUNDLE_LICENSES     rpm packages of what is linked statically, beside the runtime of MinGW
#   BUNDLE_SYSTEM_DLLS  other DLLs every Windows has
set -euo pipefail

program="${1:?program.exe}"
archive="${2:?archive.zip}"
shift 2

sysroot="${MINGW_SYSROOT:-/usr/x86_64-w64-mingw32/sys-root/mingw}"
objdump="${OBJDUMP:-x86_64-w64-mingw32-objdump}"
strip="${STRIP:-x86_64-w64-mingw32-strip}"

die() { echo "bundle-windows: $*" >&2; exit 1; }
[[ -f "$program" ]] || die "no such program: $program"
[[ -d "$sysroot/bin" ]] || die "MinGW sysroot not found ($sysroot)"
for tool in "$objdump" "$strip" zip; do
    command -v "$tool" > /dev/null || die "$tool missing"
done

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
name="$(basename "$archive" .zip)"
folder="$work/$name"
mkdir -p "$folder"
cp "$program" "$folder/"
for extra in "$@"; do
    cp -r "$extra" "$folder/"
done

# Windows ignores the case of the names: the DLLs which can be taken, by their lower case name
declare -A available=() present=()
IFS=':' read -ra dll_folders <<< "${BUNDLE_DLL_PATH:-}"
for dll_folder in "${dll_folders[@]}" "$sysroot/bin"; do
    [[ -n "$dll_folder" ]] || continue
    [[ -d "$dll_folder" ]] || die "no such DLL folder: $dll_folder"
    for file in "$dll_folder"/*; do
        key="${file##*/}"
        key="${key,,}"
        [[ "$key" == *.dll && -z "${available[$key]:-}" ]] || continue
        available[$key]="$file"
    done
done
for file in "$folder"/*; do
    key="${file##*/}"
    present[${key,,}]=1
done

sources=() # what was taken from the sysroot, for the licences
declare -A from_sysroot=()
queue=()
missing=()

take() { # <source> <path in the folder>
    mkdir -p "$(dirname "$folder/$2")"
    cp -f "$1" "$folder/$2"
    queue+=("$folder/$2")
    if [[ "$1" == "$sysroot"/* ]]; then
        sources+=("$1")
        from_sysroot["$folder/$2"]=1
    fi
    if [[ "$2" != */* ]]; then present[${2,,}]=1; fi
}

# Every Windows has it: mingw64-crt has its import library, the redistributables of Microsoft are not installed there
is_windows_dll() { # <lower case name>
    local dll="$1" system="${BUNDLE_SYSTEM_DLLS:-}"
    if [[ " ${system,,} " == *" $dll "* ]]; then return 0; fi
    case "$dll" in
        api-ms-win-*|ext-ms-*) return 0 ;;
        vcruntime*|msvcp*|msvcr[0-9]*|concrt*|vcomp*|d3dx*) return 1 ;;
        combase.dll|bcryptprimitives.dll) return 0 ;; # no import library
        *) [[ -f "$sysroot/lib/lib${dll%.*}.a" ]] ;;
    esac
}

walk() { # the imports of the queued files, and theirs
    local file beside headers dll key
    while [[ ${#queue[@]} -gt 0 ]]; do
        file="${queue[0]}"
        queue=("${queue[@]:1}")
        headers="$(LC_ALL=C "$objdump" -p "$file")" || die "cannot read the imports of ${file#"$folder"/}"
        beside="$(dirname "$file")"
        while read -r dll; do
            [[ -n "$dll" ]] || continue
            key="${dll,,}"
            [[ -z "${present[$key]:-}" && ! -f "$beside/$dll" ]] || continue
            if [[ -n "${available[$key]:-}" ]]; then
                take "${available[$key]}" "${available[$key]##*/}"
            elif ! is_windows_dll "$key"; then
                missing+=("  $dll, imported by ${file#"$folder"/}")
            fi
        done < <(sed -n 's/^[[:space:]]*DLL Name: //p' <<< "$headers" | tr -d '\r')
    done
}

while read -r -d '' file; do
    queue+=("$file")
done < <(find "$folder" -type f \( -iname "*.exe" -o -iname "*.dll" \) -print0)
walk

# The plugins Qt loads at run time are imported by nothing: they depend on the Qt libraries found above
plugins="$sysroot/lib/qt6/plugins"
wanted=()
if [[ -n "${present[qt6gui.dll]:-}" ]]; then
    [[ -f "$plugins/platforms/qwindows.dll" ]] || die "Qt 6 for MinGW missing (mingw64-qt6-qtbase)"
    wanted+=(platforms/qwindows.dll styles/qmodernwindowsstyle.dll imageformats/qsvg.dll iconengines/qsvgicon.dll)
fi
if [[ -n "${present[qt6network.dll]:-}" ]]; then
    wanted+=(tls/qopensslbackend.dll)
fi
for plugin in "${wanted[@]}"; do
    if [[ -f "$plugins/$plugin" ]]; then take "$plugins/$plugin" "$plugin"; fi
done
read -ra others <<< "${BUNDLE_QT_PLUGINS:-}"
for plugin in "${others[@]}"; do
    [[ -f "$plugins/$plugin" ]] || die "no such Qt plugin: $plugin"
    take "$plugins/$plugin" "$plugin"
done
if [[ ${#wanted[@]} -gt 0 && ! -e "$folder/qt.conf" ]]; then
    printf '[Paths]\nPlugins = .\n' > "$folder/qt.conf"
fi
# OpenSSL is loaded at run time by the TLS plugin, it has its own imports
if [[ -f "$folder/tls/qopensslbackend.dll" ]]; then
    for dll in "$sysroot"/bin/libssl-*.dll "$sysroot"/bin/libcrypto-*.dll; do
        key="${dll##*/}"
        if [[ -f "$dll" && -z "${present[${key,,}]:-}" ]]; then take "$dll" "$key"; fi
    done
fi
walk

if [[ ${#missing[@]} -gt 0 ]]; then
    die "DLLs neither found nor of Windows (BUNDLE_DLL_PATH, BUNDLE_SYSTEM_DLLS):"$'\n'"$(printf '%s\n' "${missing[@]}" | sort -u)"
fi

# A given DLL can be one of the sysroot, else its licence comes with the given files
while read -r -d '' file; do
    [[ -z "${from_sysroot[$file]:-}" ]] || continue
    key="${file##*/}"
    source="${available[${key,,}]:-}"
    if [[ "$source" == "$sysroot"/* ]] && cmp -s "$source" "$file"; then
        sources+=("$source")
    else
        echo "bundle-windows: ${file#"$folder"/} is not from the sysroot, no licence collected for it"
    fi
done < <(find "$folder" -type f -iname "*.dll" -print0)

# Qt's own words in the other language of x::design (x::ui::Theme installs them)
words="$sysroot/share/qt6/translations/qtbase_fr.qm"
if [[ -n "${present[qt6gui.dll]:-}" && -f "$words" ]]; then
    mkdir -p "$folder/translations"
    cp -f "$words" "$folder/translations/"
    sources+=("$words")
fi

# Licences: the packages of the shipped files, and of the runtime linked in the program
if [[ ${#sources[@]} -gt 0 ]]; then
    command -v rpm > /dev/null || die "rpm missing: the licences of the shipped DLLs are unknown"
fi

licence_texts() { # <package>: the licence files of the first of its packages which has some
    local package="$1" candidate file found
    local candidates=("$package")
    # The native package of the same project when the MinGW one ships no text
    if [[ "$package" == mingw64-* ]]; then candidates+=("${package#mingw64-}-libs" "${package#mingw64-}"); fi
    if [[ "$package" == mingw64-libstdc++ ]]; then candidates+=(mingw64-libgcc); fi
    for candidate in "${candidates[@]}"; do
        found=0
        while read -r file; do
            [[ -f "$file" ]] || continue
            mkdir -p "$folder/licenses/$package"
            cp -f "$file" "$folder/licenses/$package/"
            found=1
        done < <(rpm -qL "$candidate" 2> /dev/null)
        if [[ "$found" -eq 1 ]]; then return 0; fi
    done
    return 1
}

if command -v rpm > /dev/null; then
    declare -A packages=()
    for source in "${sources[@]}"; do
        owner="$(rpm -qf --qf '%{NAME}\n' "$source")" || die "no package owns $source: its licence is unknown"
        packages[${owner%%$'\n'*}]=1
    done
    for package in mingw64-crt mingw64-winpthreads; do
        if rpm -q "$package" > /dev/null 2>&1; then packages[$package]=1; fi
    done
    read -ra linked <<< "${BUNDLE_LICENSES:-}"
    for package in "${linked[@]}"; do
        rpm -q "$package" > /dev/null 2>&1 || die "package of BUNDLE_LICENSES not installed: $package"
        packages[$package]=1
    done
    if [[ ${#packages[@]} -gt 0 ]]; then
        mkdir -p "$folder/licenses"
        for package in "${!packages[@]}"; do
            details="$(rpm -q --qf '%{NAME} %{VERSION}: %{LICENSE} (%{URL})\n' "$package")"
            echo "$details" >> "$work/third-party"
            licence_texts "$package" && continue
            mkdir -p "$folder/licenses/$package"
            echo "$details" > "$folder/licenses/$package/NOTICE.txt"
            echo "::warning::bundle-windows: $package has no licence text, only its licence name is shipped"
        done
        sort -u "$work/third-party" >> "$folder/licenses/THIRD_PARTY.txt"
    fi
fi

# No debug symbols in what is shipped
find "$folder" \( -iname "*.dll" -o -iname "*.exe" \) -exec "$strip" --strip-unneeded {} +

mkdir -p "$(dirname "$archive")"
archive="$(cd "$(dirname "$archive")" && pwd)/$(basename "$archive")"
rm -f "$archive"
(cd "$work" && zip -qr "$archive" "$name")
echo "bundle-windows: $archive ($(du -h "$archive" | cut -f1))"
