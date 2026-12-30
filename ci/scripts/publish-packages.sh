#!/bin/bash
# publish-packages.sh <packages folder> <checkout of gh-pages>: sign what is not yet, put the packages in the pools of
# the repositories and index them (ci/packages/repo.sh: one copy of each package, the metadata of every supported
# Fedora, one apt suite for Debian and Ubuntu, one pacman database). Old versions go by the rule of prune-packages.sh.
# Environment: GPG_PRIVATE_KEY (base64), GPG_KEY_ID, GPG_PASSPHRASE, GITHUB_REPOSITORY (owner/name)
#   FEDORA_VERSIONS: the Fedora releases to serve (else asked to ci/packages/releases.py)
#   X_PRUNE: 'apply' removes what the rule drops, else its list only is printed
set -euo pipefail

packages="$(realpath "${1:?packages folder}")"
pages="$(realpath "${2:?gh-pages folder}")"
here="$(dirname "$(realpath "${BASH_SOURCE[0]}")")"
: "${GPG_PRIVATE_KEY:?secret GPG_PRIVATE_KEY}" "${GPG_KEY_ID:?secret GPG_KEY_ID}"
: "${GPG_PASSPHRASE:?secret GPG_PASSPHRASE}" "${GITHUB_REPOSITORY:?owner/name}"

owner="${GITHUB_REPOSITORY%%/*}"
name="${GITHUB_REPOSITORY##*/}"
url="https://${owner,,}.github.io/$name"

# =========================
# Signing key
# =========================
base64 -d <<< "$GPG_PRIVATE_KEY" | gpg --batch --import
gpg --armor --export "$GPG_KEY_ID" > "$pages/RPM-GPG-KEY-tsukini"
rpm --import "$pages/RPM-GPG-KEY-tsukini"

# =========================
# Pools
# =========================
# RPM and DEB are put there as they are: the RPMs keep the bytes of the release (signed by the job before, else here)
bash "$here/sign-rpms.sh" "$packages"
mkdir -p "$pages/fedora/x86_64" "$pages/debian/pool/main"
cp "$packages"/*.rpm "$pages/fedora/x86_64/"

# Stored as <package>_<version>_<architecture>.deb
for file in "$packages"/*.deb; do
    target="$pages/debian/pool/main/$(dpkg-deb -f "$file" Package)_$(dpkg-deb -f "$file" Version)"
    target+="_$(dpkg-deb -f "$file" Architecture).deb"
    # libutils, rebuilt at every release under the same version: the file already published stays
    if [[ "${file##*/}" == libutils* && -e "$target" ]]; then continue; fi
    cp "$file" "$target"
done

# Arch: signed and moved to their pool by repo.sh
incoming="$(mktemp -d)"
trap 'rm -rf "$incoming"' EXIT
for file in "$packages"/*.pkg.tar.zst; do
    [[ -e "$file" ]] || continue
    cp "$file" "$incoming/"
done

# =========================
# Index
# =========================
bash "$here/../packages/repo.sh" "$pages" "$incoming"

echo "Largest files of the repository (bytes):"
find "$pages" -type f -not -path "$pages/.git/*" -printf '%s %P\n' | sort -rn | awk 'NR <= 3'

# The repository is a git branch, which takes no file over 100 MB: fail here, the publication is rehearsed
max_bytes=104000000
big="$(find "$pages" -type f -size +"$max_bytes"c -not -path "$pages/.git/*")"
if [[ -n "$big" ]]; then
    echo "Over $max_bytes bytes, the repository would refuse:" >&2
    echo "$big" >&2
    exit 1
fi

# =========================
# Repository files
# =========================
printf '%s\n' "[$name]" "name=$name repository" "baseurl=$url/fedora/\$releasever/\$basearch" \
    "enabled=1" "gpgcheck=1" "gpgkey=$url/RPM-GPG-KEY-tsukini" > "$pages/$name.repo"
touch "$pages/.nojekyll"
