#!/bin/bash
# check-published.sh: run by ci/packages/check-install.sh, in a clean container where setup.sh installed libx from the
# published repository: the other packages of libx install from it too, and the consumer of the tests is built
# against them and run
set -euo pipefail

root="$(dirname "$(realpath "${BASH_SOURCE[0]}")")/../.."
family="$(. /etc/os-release && echo "$ID")"
channel=""
extra=(libx-db libx-as libx-ui-dev libx-testkit-ui-dev)

case "$family" in
    fedora)
        if rpm -q libx-pre > /dev/null 2>&1; then channel="-pre"; fi
        dnf install -y -q "${extra[@]/%/$channel}"
        ;;
    debian | ubuntu)
        if dpkg -s libx-pre > /dev/null 2>&1; then channel="-pre"; fi
        apt-get install -y -qq --no-install-recommends "${extra[@]/%/$channel}" > /dev/null
        ;;
    arch)
        if pacman -Q libx-pre > /dev/null 2>&1; then channel="-pre"; fi
        pacman -S --noconfirm --needed --overwrite usr/include/utils.h "${extra[@]/%/$channel}" > /dev/null
        ;;
esac

bash "$root/ci/scripts/check-consumer.sh" "$root"

# check-install.sh then removes the packages it installed: nothing left may depend on them
case "$family" in
    fedora) dnf remove -y -q "${extra[@]/%/$channel}" ;;
    debian | ubuntu) apt-get purge -y -qq "${extra[@]/%/$channel}" > /dev/null ;;
    arch) pacman -Rns --noconfirm "${extra[@]/%/$channel}" > /dev/null ;;
esac
