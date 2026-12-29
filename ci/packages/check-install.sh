#!/bin/bash
# check-install.sh <repository url>: in a clean container (as root), registers the repository with the setup script of
# the project as a user does, installs the packages, runs / links what they give, removes them.
# Environment: EXPECTED_MANIFEST (sha256 of packages.manifest): waits until the repository serves it
set -euo pipefail

here="$(dirname "$(realpath "${BASH_SOURCE[0]}")")"
root="$(realpath "$here/../..")"
# shellcheck source=packages.sh
source "$here/packages.sh"

url="${1:?repository url}"
script="$root/setup.sh"
if [[ -f "$root/install.sh" ]]; then
    script="$root/install.sh"
fi
package="$(sed -nE 's/^PACKAGE="([^"$]+)".*/\1/p' "$script" | head -1)"
base="${package:?PACKAGE not found in $script}"
base="${base#lib}"

# =========================
# Distribution commands
# =========================
# shellcheck source=/dev/null
family="$(. /etc/os-release && echo "$ID")"
case "$family" in
    fedora)
        add() { dnf install -y -q "$@"; }
        available() { dnf list -q --available "$1" > /dev/null 2>&1; }
        installed() { rpm -qa --qf '%{NAME}\n'; }
        files() { rpm -ql "$@"; }
        remove() { dnf remove -y -q "$@"; }
        add curl
        compiler=(clang cmake make)
        ;;
    debian | ubuntu)
        export DEBIAN_FRONTEND=noninteractive
        add() { apt-get install -y -qq --no-install-recommends "$@"; }
        # A purely virtual package (provided by the -pre one only) has no entry and still exits 0
        available() { [[ "$(apt-cache show "$1" 2> /dev/null)" == *"Package: "* ]]; }
        installed() { dpkg-query -W -f '${db:Status-Abbrev} ${Package}\n' | awk '$1 == "ii" {print $2}'; }
        files() { dpkg -L "$@"; }
        remove() { apt-get purge -y -qq "$@"; }
        apt-get update -qq
        add curl ca-certificates gpg gpg-agent
        compiler=(clang cmake make)
        ;;
    arch)
        add() { pacman -S --noconfirm --needed "$@"; }
        available() { pacman -Si "$1" > /dev/null 2>&1; }
        installed() { pacman -Qq; }
        files() { pacman -Qlq "$@"; }
        remove() { pacman -Rns --noconfirm "$@"; }
        pacman -Syu --noconfirm
        add curl gnupg
        pacman-key --init > /dev/null 2>&1
        compiler=(clang cmake make)
        ;;
    *)
        echo "::error title=Distribution::check-install.sh: unknown distribution '$family'"
        exit 1
        ;;
esac
if [[ -n "${PKG_CHECK_SETUP:-}" ]]; then
    bash -c "$PKG_CHECK_SETUP"
fi

# =========================
# Publication online (GitHub Pages takes a few minutes after the push)
# =========================
if [[ -n "${EXPECTED_MANIFEST:-}" ]]; then
    attempt=0
    until [[ "$(curl -fsSL "$url/packages.manifest?$attempt$RANDOM" | sha256sum | cut -d' ' -f1)" == "$EXPECTED_MANIFEST" ]]; do
        attempt=$((attempt + 1))
        if ((attempt == 60)); then
            echo "::error title=Publication::$url still serves the previous repository after 20 minutes"
            exit 1
        fi
        sleep 20
    done
fi

# =========================
# Repository and installation, as a user
# =========================
PACKAGES_URL="$url" bash "$script" --no-sudo
channel=()
if ! available "$package"; then
    channel=(--pre)
fi
PACKAGES_URL="$url" bash "$script" --no-sudo --install "${channel[@]}"

mapfile -t names < <(installed | grep -E "^(lib)?${base}(-|\$)" || true)
if ((${#names[@]} == 0)); then
    echo "::error title=Install::no package of $package installed"
    exit 1
fi
echo "✓ installed: ${names[*]}"

# =========================
# Run / link
# =========================
mapfile -t programs < <(files "${names[@]}" | grep -E '^/usr/bin/[^/]+$' || true)
if [[ -n "${PKG_CHECK_RUN:-}" ]]; then
    bash -c "$PKG_CHECK_RUN"
    echo "✓ $PKG_CHECK_RUN"
else
    for program in "${programs[@]}"; do
        "$program" --help > /dev/null
        echo "✓ $program --help"
    done
fi

mapfile -t configs < <(files "${names[@]}" | grep -E '/cmake/[^/]+/[^/]+Config\.cmake$' || true)
if ((${#configs[@]})); then
    add "${compiler[@]}"
    consumer="$(mktemp -d)"
    echo 'int main() { return 0; }' > "$consumer/main.cpp"
    for config in "${configs[@]}"; do
        name="$(basename "$config" Config.cmake)"
        cat > "$consumer/CMakeLists.txt" <<END
cmake_minimum_required(VERSION 3.20)
project(consumer LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
find_package($name CONFIG REQUIRED)
add_executable(consumer main.cpp)
get_property(targets DIRECTORY PROPERTY IMPORTED_TARGETS)
list(FILTER targets INCLUDE REGEX "^$name::")
target_link_libraries(consumer PRIVATE \${targets})
END
        cmake -S "$consumer" -B "$consumer/build-$name" -DCMAKE_CXX_COMPILER=clang++ > /dev/null
        cmake --build "$consumer/build-$name" --parallel 1 > /dev/null
        echo "✓ find_package($name) + link"
    done
fi

# =========================
# Removal
# =========================
remove "${names[@]}" > /dev/null
for program in "${programs[@]}"; do
    if [[ -e "$program" ]]; then
        echo "::error title=Removal::$program left after the removal"
        exit 1
    fi
done
echo "✓ removed"
