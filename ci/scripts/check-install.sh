#!/bin/bash
# check-install.sh <rpm|deb|arch> <packages folder> [dependencies folder]: in a clean container of the distribution
# of the format (as root), install the packages, each must list files, then run the programs.
# Environment:
#   PACKAGES        names of the packages: '<name> --version' is run for each one
#   META_PACKAGES   names of the packages which may install no file
#   INSTALL_CHECK   bash commands run instead of the '--version' ones
# The dependencies folder holds packages of no repository of the distribution (libutils, built by build-deps.sh)
set -euo pipefail

format="${1:?rpm, deb or arch}"
folder="$(realpath "${2:?packages folder}")"
dependencies="${3:-}"

shopt -s nullglob
case "$format" in
    rpm)
        files=("$folder"/*.rpm)
        ;;
    deb)
        files=("$folder"/*.deb)
        ;;
    arch)
        files=("$folder"/*.pkg.tar.zst)
        ;;
    *)
        echo "::error::unknown format '$format'"
        exit 1
        ;;
esac
if [[ "${#files[@]}" -eq 0 ]]; then
    echo "::error title=Missing package::no $format package in $folder"
    exit 1
fi

# =========================
# Install
# =========================
extra=()
case "$format" in
    rpm)
        dnf install -y -q "${files[@]}"
        ;;
    deb)
        export DEBIAN_FRONTEND=noninteractive
        if [[ -n "$dependencies" ]]; then
            extra=("$(realpath "$dependencies")"/*.deb)
        fi
        apt-get update -qq
        apt-get install -y -qq --no-install-recommends "${extra[@]}" "${files[@]}"
        ;;
    arch)
        if [[ -n "$dependencies" ]]; then
            extra=("$(realpath "$dependencies")"/*.pkg.tar.zst)
        fi
        pacman -Syu --noconfirm > /dev/null
        pacman -U --noconfirm "${extra[@]}" "${files[@]}"
        ;;
esac

# =========================
# Files
# =========================
read -ra meta <<< "${META_PACKAGES:-}"
for file in "${files[@]}"; do
    case "$format" in
        rpm)
            name="$(rpm -qp --qf '%{NAME}' "$file" 2> /dev/null)"
            list="$(rpm -ql "$name")"
            ;;
        deb)
            name="$(dpkg-deb -f "$file" Package)"
            list="$(dpkg -L "$name")"
            ;;
        arch)
            name="$(pacman -Qqp "$file")"
            list="$(pacman -Qlq "$name")"
            ;;
    esac
    count=0
    while IFS= read -r path; do
        if [[ -f "$path" || -L "$path" ]]; then
            count=$((count + 1))
        fi
    done <<< "$list"
    echo "$name: $count file(s)"
    if [[ "$count" -eq 0 && " ${meta[*]} " != *" ${name%-pre} "* ]]; then
        echo "::error title=Empty package::$name installs no file"
        exit 1
    fi
done

# =========================
# Programs
# =========================
if [[ -n "${INSTALL_CHECK:-}" ]]; then
    bash -euo pipefail -c "$INSTALL_CHECK"
else
    read -ra names <<< "${PACKAGES:?names of the packages}"
    for name in "${names[@]}"; do
        "$name" --version
        echo "✓ $name runs"
    done
fi
