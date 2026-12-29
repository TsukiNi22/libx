#!/bin/sh
# Every flag of the completion tables of libx exists on a real system: installs the manual pages of the system of
# a container, then checks. Run as root in a new container: check-completion.sh <libx checkout>
set -eu

root="${1:?usage: check-completion.sh <libx checkout>}"
. /etc/os-release

# The programs of the tables; a name a system does not have is left out
common="coreutils findutils grep sed gawk tar gzip bzip2 xz zstd zip unzip diffutils patch file less tree rsync git curl wget
    make cmake procps-ng procps psmisc lsof strace util-linux iproute2 iproute iputils iputils-ping openssh openssh-client
    openssh-clients systemd sudo shadow shadow-utils passwd gnupg gnupg2 openssl which time man-db bash net-tools
    dnsutils bind-utils bind bind-tools traceroute nmap ncat netcat-openbsd openbsd-netcat whois ethtool iw smartmontools
    parted e2fsprogs dosfstools lvm2 pciutils usbutils kmod cronie cron at acl attr ripgrep fd fd-find jq htop tmux screen
    vim nano gcc gdb valgrind binutils ninja ninja-build meson ccache clang docker docker-cli docker.io podman flatpak
    python3 python3-pip nodejs npm cargo rust go golang ffmpeg-free ffmpeg ImageMagick imagemagick socat fuse3
    cryptsetup btrfs-progs xfsprogs rpm dpkg apt pacman zypper apk-tools dnf5 firewalld ufw nftables iptables
    networkmanager NetworkManager network-manager wpa_supplicant bluez bc xdg-utils wl-clipboard xclip gh github-cli"

# A mirror or a tool which stalls would hold the job until its end: limited <seconds> <command> tries it again,
# then stops the check, so that no program is left out without a word
exec 3>&2
limited() {
    seconds="$1"
    shift
    for try in 1 2 3; do
        status=0
        timeout "$seconds" "$@" || status=$?
        [ "$status" -eq 124 ] || return "$status"
        echo "check-completion.sh: stalled ($try/3): $*" >&3
    done
    echo "check-completion.sh: no answer: $*" >&3
    exit 1
}

case "$ID" in
    fedora)
        sed -i '/^tsflags=nodocs/d' /etc/dnf/dnf.conf
        # the codec repository of another host fails at times, and holds no page of the tables
        rm -f /etc/yum.repos.d/fedora-cisco-openh264.repo
        # an older version than the one of the repositories cannot be installed again: upgraded, its pages come
        dnf upgrade -y -q > /dev/null
        # coreutils takes the place of coreutils-single, and what the image already had gets its pages back
        dnf install -y -q --skip-unavailable --allowerasing $common man-pages > /dev/null
        rpm -qa --qf '%{NAME}\n' | grep -v '^gpg-pubkey' | xargs dnf reinstall -y -q --skip-unavailable > /dev/null
        ;;
    debian)
        rm -f /etc/dpkg/dpkg.cfg.d/docker /etc/dpkg/dpkg.cfg.d/excludes
        apt-get update -qq
        for package in $common; do
            apt-get install -y -qq --reinstall "$package" > /dev/null 2>&1 || true
        done
        ;;
    arch)
        sed -i '/^NoExtract/d' /etc/pacman.conf
        pacman -Syu --noconfirm > /dev/null
        for package in $common man-pages; do
            pacman -S --noconfirm "$package" > /dev/null 2>&1 || true
        done
        ;;
    opensuse*)
        # the image leaves the pages out: told in the file of the system or of the vendor, and in a drop-in
        if [ ! -f /etc/zypp/zypp.conf ] && [ -f /usr/etc/zypp/zypp.conf ]; then
            cp /usr/etc/zypp/zypp.conf /etc/zypp/zypp.conf
        fi
        sed -i 's/^[# ]*rpm.install.excludedocs.*/rpm.install.excludedocs = no/' /etc/zypp/zypp.conf 2> /dev/null || true
        mkdir -p /etc/zypp/zypp.conf.d
        printf '[main]\nrpm.install.excludedocs = no\n' > /etc/zypp/zypp.conf.d/zz-docs.conf
        sed -i 's/^%_excludedocs.*/%_excludedocs 0/' /etc/rpm/macros* 2> /dev/null || true
        grep -rs excludedocs /etc/zypp /usr/etc/zypp /etc/rpm || true
        export ZYPP_RPM_EXCLUDEDOCS=0
        limited 600 zypper -q -n refresh > /dev/null
        for package in $common man man-pages; do
            echo "install: $package"
            limited 180 zypper -q -n install -f "$package" < /dev/null > /dev/null 2>&1 || true
        done
        ;;
    alpine)
        for package in $common docs mandoc man-pages; do
            apk add -q "$package" > /dev/null 2>&1 || true
        done
        apk add -q python3
        ;;
    *)
        echo "check-completion.sh: unknown system $ID" >&2
        exit 1
        ;;
esac

command -v python3 > /dev/null || { echo "check-completion.sh: python3 is missing" >&2; exit 1; }
python3 -I "$root/ci/scripts/check-completion.py" "$root/src/x/term/complete/tables"
