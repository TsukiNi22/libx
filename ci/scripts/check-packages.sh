#!/bin/bash
# check-packages.sh <folder> <formats> <name>...: every package name has its RPM (stable or -pre channel),
# and each other format (comma separated: deb,pkg.tar.zst) gave as many files as RPM, each .deb with its architecture
set -euo pipefail

folder="${1:?folder}"
formats="${2:?formats}"
shift 2

shopt -s nullglob
rpms=("$folder"/*.rpm)
names=""
for file in "${rpms[@]}"; do
    names+="$(rpm -qp --qf '%{NAME}' "$file" 2> /dev/null)"$'\n'
done

for name in "$@"; do
    if ! grep -qxE -- "$name(-pre)?" <<< "$names"; then
        echo "::error title=Missing package::no '$name' RPM in $folder"
        exit 1
    fi
    echo "✓ $name"
done

IFS=',' read -ra extensions <<< "$formats"
for extension in "${extensions[@]}"; do
    files=("$folder"/*."$extension")
    if [[ "${#files[@]}" -ne "${#rpms[@]}" ]]; then
        echo "::error title=Missing package::${#files[@]} .$extension file(s) for ${#rpms[@]} RPM"
        exit 1
    fi
    echo "✓ ${#files[@]} .$extension"
done

# apt ignores a package without architecture
for file in "$folder"/*.deb; do
    if ! ar p "$file" control.tar.gz | tar -xzO ./control | grep -qE '^Architecture: [a-z0-9]+'; then
        echo "::error title=Broken package::no architecture in $file"
        exit 1
    fi
done
