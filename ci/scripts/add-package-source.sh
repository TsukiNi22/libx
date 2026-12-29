#!/bin/bash
# add-package-source.sh: registers the signed RPM repositories of libx and libutils in a Fedora CI job (as root).
# The signing key is the one of this checkout, never one served by the mirror: the packages and the repository
# metadata must both be signed with it.
set -euo pipefail

mirror=https://tsukini22.github.io
key="$(dirname "$(readlink -f "$0")")/../RPM-GPG-KEY-tsukini"
installed=/etc/pki/rpm-gpg/RPM-GPG-KEY-tsukini

install -D -m 0644 "$key" "$installed"
# A repository with nothing for this Fedora yet is read from the newest older one it serves
version="$(rpm -E %fedora)"
release() {
    local older
    for older in "$version" $((version - 1)) $((version - 2)) $((version - 3)); do
        if curl -fsI -o /dev/null "$mirror/$1/fedora/$older/x86_64/repodata/repomd.xml"; then
            if [[ "$older" != "$version" ]]; then
                echo "::warning title=Package source::$1 has no packages for Fedora $version, those of $older are used" >&2
                echo "$older"
                return 0
            fi
            break
        fi
    done
    echo '$releasever'
}

for name in libx libutils; do
    printf '%s\n' "[tsukini-$name]" "name=$name (signed)" "baseurl=$mirror/$name/fedora/$(release "$name")/\$basearch" \
        "enabled=1" "gpgcheck=1" "repo_gpgcheck=1" "gpgkey=file://$installed"
done > /etc/yum.repos.d/tsukini-ci.repo
echo "package source added: libx, libutils (packages and metadata signature checked)"
