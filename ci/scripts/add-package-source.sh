#!/bin/bash
# add-package-source.sh: registers the signed RPM repositories of libx and libutils in a Fedora CI job (as root).
# The signing key is the one of this checkout, never one served by the mirror: the packages and the repository
# metadata must both be signed with it.
set -euo pipefail

mirror=https://tsukini22.github.io
key="$(dirname "$(readlink -f "$0")")/../RPM-GPG-KEY-tsukini"
installed=/etc/pki/rpm-gpg/RPM-GPG-KEY-tsukini

install -D -m 0644 "$key" "$installed"
for name in libx libutils; do
    printf '%s\n' "[tsukini-$name]" "name=$name (signed)" "baseurl=$mirror/$name/fedora/\$releasever/\$basearch" \
        "enabled=1" "gpgcheck=1" "repo_gpgcheck=1" "gpgkey=file://$installed"
done > /etc/yum.repos.d/tsukini-ci.repo
echo "package source added: libx, libutils (packages and metadata signature checked)"
