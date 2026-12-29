#!/bin/bash
# build-deps.sh <folder> [package]...: what the DEB or Arch build of a project needs, in a Debian, Ubuntu or Arch container
# (as root): the toolchain, the given packages of the distribution, libutils and libx. Both are built from their
# sources with the compiler of the distribution: the published ones are built on Fedora, their static libraries do
# not link elsewhere. The folder keeps what was built (a CI cache).
# Environment: LIBX_SOURCE (checkout of libx to install; empty: the project is libx, its packages need every
# libutils build type)
set -euo pipefail

folder="$(realpath -m "${1:?folder}")"
shift

libutils_repository=https://github.com/TsukiNi22/libutils.git
libutils_tag=v5.3.1-pre
libutils_commit=73060b2ea8562eb922a366fc4e04a8c7167b8c3b
jobs="${JOBS:-$(nproc)}"

# shellcheck source=/dev/null
family="$(. /etc/os-release && echo "$ID")"

# =========================
# Distribution packages
# =========================
case "$family" in
    debian | ubuntu)
        export DEBIAN_FRONTEND=noninteractive
        apt-get update -qq
        apt-get install -y -qq --no-install-recommends \
            build-essential clang libclang-rt-dev cmake git ca-certificates python3 pkg-config dpkg-dev file binutils \
            libssl-dev nlohmann-json3-dev libtomlplusplus-dev libx11-dev libxfixes-dev libpng-dev libjpeg-dev libturbojpeg0-dev \
            libpipewire-0.3-dev qt6-base-dev "$@"
        format=DEB
        ;;
    arch)
        pacman -Syu --noconfirm --needed \
            base-devel clang compiler-rt cmake git python openssl nlohmann-json tomlplusplus libx11 libxfixes libpng \
            libjpeg-turbo libpipewire qt6-base "$@"
        format=External
        ;;
    *)
        echo "::error::build-deps.sh: Debian, Ubuntu or Arch only, not '$family'"
        exit 1
        ;;
esac

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT

# =========================
# libutils
# =========================
if [[ ! -e "$folder/libutils/complete" ]]; then
    types=(Optimized dev)
    if [[ -z "${LIBX_SOURCE:-}" ]]; then
        types=(Debug Asan Optimized dev)
    fi

    git clone -q --depth 1 --branch "$libutils_tag" "$libutils_repository" "$work/libutils"
    if [[ "$(git -C "$work/libutils" rev-parse HEAD)" != "$libutils_commit" ]]; then
        echo "::error::the tag $libutils_tag of libutils is not the commit $libutils_commit"
        exit 1
    fi
    mkdir -p "$folder/libutils"
    for type in "${types[@]}"; do
        build_type="$type"
        dev=OFF
        if [[ "$type" == dev ]]; then
            build_type=Optimized
            dev=ON
        fi
        cmake -S "$work/libutils" -B "$work/build-utils" -DCMAKE_BUILD_TYPE="$build_type" -DUTILS_DEV_PACKAGE="$dev"
        cmake --build "$work/build-utils" --parallel "$jobs"
        (cd "$work/build-utils" && cpack -G "$format")
        find "$work/build-utils" -maxdepth 1 \( -name '*.deb' -o -name '*.pkg.tar.zst' \) -exec mv {} "$folder/libutils/" \;
    done
    touch "$folder/libutils/complete"
fi

if [[ "$family" != arch ]]; then
    apt-get install -y -qq --no-install-recommends "$folder"/libutils/*.deb
else
    # cdparanoia (pulled by opencv) owns usr/include/utils.h as libutils-dev does: build container only
    pacman -U --noconfirm --overwrite usr/include/utils.h "$folder"/libutils/*.pkg.tar.zst
fi

# =========================
# libx
# =========================
if [[ -n "${LIBX_SOURCE:-}" ]]; then
    if [[ ! -e "$folder/libx.tar" ]]; then
        cmake -S "$LIBX_SOURCE" -B "$work/build-libx" -DCMAKE_BUILD_TYPE=Optimized -DCMAKE_INSTALL_PREFIX=/usr \
            -DX_STRICT=ON
        cmake --build "$work/build-libx" --parallel "$jobs"
        DESTDIR="$work/root" cmake --install "$work/build-libx"
        tar -C "$work/root" -cf "$folder/libx.tar" usr
    fi
    # the folders of the system keep their rights
    tar -C / --no-overwrite-dir -xf "$folder/libx.tar"
fi
