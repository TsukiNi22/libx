#!/bin/bash
# check-packages.sh <folder> <formats> <name>...: for each format (comma separated: rpm,deb,pkg.tar.zst), every
# package name has its package (stable or -pre channel), each .deb with its architecture
set -euo pipefail

folder="${1:?folder}"
formats="${2:?formats}"
shift 2

shopt -s nullglob

# <format> <file>: the name of the package, from its metadata (the file names of CPack do not hold it)
package_name() {
    case "$1" in
        rpm)
            rpm -qp --qf '%{NAME}' "$2" 2> /dev/null
            ;;
        deb)
            ar p "$2" control.tar.gz | tar -xzO ./control | sed -n 's/^Package: //p'
            ;;
        pkg.tar.zst)
            bsdtar -xOf "$2" .PKGINFO | sed -n 's/^pkgname = //p'
            ;;
    esac
}

IFS=',' read -ra extensions <<< "$formats"
for extension in "${extensions[@]}"; do
    names=""
    for file in "$folder"/*."$extension"; do
        names+="$(package_name "$extension" "$file")"$'\n'
    done
    for name in "$@"; do
        if ! grep -qxE -- "$name(-pre)?" <<< "$names"; then
            echo "::error title=Missing package::no '$name' .$extension in $folder"
            exit 1
        fi
        echo "✓ $name .$extension"
    done
done

# apt ignores a package without architecture
for file in "$folder"/*.deb; do
    if ! ar p "$file" control.tar.gz | tar -xzO ./control | grep -qE '^Architecture: [a-z0-9]+'; then
        echo "::error title=Broken package::no architecture in $file"
        exit 1
    fi
done
