#!/bin/bash
# bundle-windows.sh <program.exe> <archive.zip> [<file or folder>...]: a zip holding the program, every DLL it
# imports from the MinGW sysroot (recursively, with the Qt plugins of a Qt program) and the given files
# Environment: MINGW_SYSROOT, OBJDUMP, STRIP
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

imports() { "$objdump" -p "$1" | sed -n 's/^\s*DLL Name: //p'; }

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
name="$(basename "$archive" .zip)"
folder="$work/$name"
mkdir -p "$folder"
cp "$program" "$folder/"
for extra in "$@"; do
    cp -r "$extra" "$folder/"
done

# The plugins Qt loads at run time: they are not imported by the program
queue=("$folder/$(basename "$program")")
if imports "$program" | grep -q '^Qt6'; then
    plugins="$sysroot/lib/qt6/plugins"
    [[ -f "$plugins/platforms/qwindows.dll" ]] || die "Qt 6 for MinGW missing (mingw64-qt6-qtbase)"
    for plugin in platforms/qwindows.dll tls/qopensslbackend.dll styles/qmodernwindowsstyle.dll imageformats/qsvg.dll; do
        [[ -f "$plugins/$plugin" ]] || continue
        mkdir -p "$folder/$(dirname "$plugin")"
        cp "$plugins/$plugin" "$folder/$plugin"
        queue+=("$folder/$plugin")
    done
    printf '[Paths]\nPlugins = .\n' > "$folder/qt.conf"
    # OpenSSL is loaded at run time by the TLS plugin
    for dll in "$sysroot"/bin/libssl-*.dll "$sysroot"/bin/libcrypto-*.dll; do
        [[ -f "$dll" && -f "$folder/tls/qopensslbackend.dll" ]] || continue
        cp "$dll" "$folder/"
        queue+=("$folder/$(basename "$dll")")
    done
fi

# A DLL out of the sysroot is one of Windows
declare -A seen=()
while [[ ${#queue[@]} -gt 0 ]]; do
    file="${queue[0]}"
    queue=("${queue[@]:1}")
    while read -r dll; do
        [[ -n "$dll" && -z "${seen[$dll]:-}" ]] || continue
        seen[$dll]=1
        [[ -f "$sysroot/bin/$dll" ]] || continue
        cp "$sysroot/bin/$dll" "$folder/"
        queue+=("$folder/$dll")
    done < <(imports "$file")
done

# No debug symbols in what is shipped
find "$folder" \( -name "*.dll" -o -name "*.exe" \) -exec "$strip" --strip-unneeded {} +

mkdir -p "$(dirname "$archive")"
archive="$(cd "$(dirname "$archive")" && pwd)/$(basename "$archive")"
rm -f "$archive"
(cd "$work" && zip -qr "$archive" "$name")
echo "bundle-windows: $archive ($(du -h "$archive" | cut -f1))"
