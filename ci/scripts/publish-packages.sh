#!/bin/bash
# publish-packages.sh <packages folder> <checkout of gh-pages>: sign what is not yet and update the three
# repositories (fedora/<release>/x86_64, debian/, arch/x86_64). Old versions go by the rule of prune-packages.sh.
# Environment: GPG_PRIVATE_KEY (base64), GPG_KEY_ID, GPG_PASSPHRASE, GITHUB_REPOSITORY (owner/name)
#   X_PRUNE: 'apply' removes what the rule drops, else its list only is printed
set -euo pipefail

packages="$(realpath "${1:?packages folder}")"
pages="$(realpath "${2:?gh-pages folder}")"
: "${GPG_PRIVATE_KEY:?secret GPG_PRIVATE_KEY}" "${GPG_KEY_ID:?secret GPG_KEY_ID}"
: "${GPG_PASSPHRASE:?secret GPG_PASSPHRASE}" "${GITHUB_REPOSITORY:?owner/name}"

owner="${GITHUB_REPOSITORY%%/*}"
name="${GITHUB_REPOSITORY##*/}"
url="https://${owner,,}.github.io/$name"

# =========================
# Signing key
# =========================
base64 -d <<< "$GPG_PRIVATE_KEY" | gpg --batch --import
passphrase="$(mktemp)"
trap 'rm -f "$passphrase"' EXIT
printf '%s' "$GPG_PASSPHRASE" > "$passphrase"
sign=(gpg --batch --yes --pinentry-mode loopback --passphrase-file "$passphrase" --default-key "$GPG_KEY_ID")

# =========================
# New packages
# =========================
release="$(rpm -E '%{?fedora}')"
rpm_folder="$pages/fedora/${release:-44}/x86_64"
mkdir -p "$rpm_folder"

gpg --armor --export "$GPG_KEY_ID" > "$pages/RPM-GPG-KEY-tsukini"
rpm --import "$pages/RPM-GPG-KEY-tsukini"
# Already signed by the job before (the bytes of the release), else signed here
bash "$(dirname "$0")/sign-rpms.sh" "$packages"
cp "$packages"/*.rpm "$rpm_folder/"

pool="$pages/debian/pool/main"
index="$pages/debian/dists/stable/main/binary-amd64"
mkdir -p "$pool" "$index"
# Stored as <package>_<version>_<architecture>.deb
for file in "$packages"/*.deb; do
    target="$pool/$(dpkg-deb -f "$file" Package)_$(dpkg-deb -f "$file" Version)_$(dpkg-deb -f "$file" Architecture).deb"
    # libutils, rebuilt at every release under the same version: the file already published stays
    if [[ "${file##*/}" == libutils* && -e "$target" ]]; then continue; fi
    cp "$file" "$target"
done

arch_folder="$pages/arch/x86_64"
for file in "$packages"/*.pkg.tar.zst; do
    [[ -e "$file" ]] || continue
    mkdir -p "$arch_folder"
    "${sign[@]}" --detach-sign --no-armor -o "$arch_folder/${file##*/}.sig" "$file"
    cp "$file" "$arch_folder/"
done

# =========================
# Pruning
# =========================
# Before the metadata: they list what is left
prune=()
if [[ "${X_PRUNE:-}" == apply ]]; then prune+=(--apply); fi
bash "$(dirname "$0")/prune-packages.sh" "${prune[@]}" "$pages"

# =========================
# RPM
# =========================
# Every release: the rule also removes from the older ones
for folder in "$pages"/fedora/*/x86_64; do
    createrepo_c --update "$folder"
    "${sign[@]}" --detach-sign --armor -o "$folder/repodata/repomd.xml.asc" "$folder/repodata/repomd.xml"
done

# =========================
# DEB
# =========================
cd "$pages/debian"
dpkg-scanpackages --multiversion pool/main /dev/null > dists/stable/main/binary-amd64/Packages
gzip -k -f dists/stable/main/binary-amd64/Packages
xz -k -f dists/stable/main/binary-amd64/Packages
rm -f dists/stable/Release dists/stable/Release.gpg dists/stable/InRelease
release_file="$(mktemp)"
{
    printf '%s\n' "Origin: $owner" "Label: $name" "Suite: stable" "Codename: stable" "Architectures: amd64" \
        "Components: main" "Description: $name APT repository" "Date: $(date -Ru)"
    apt-ftparchive release dists/stable
} > "$release_file"
cp "$release_file" dists/stable/Release
rm -f "$release_file"
"${sign[@]}" --detach-sign --armor -o dists/stable/Release.gpg dists/stable/Release
"${sign[@]}" --clearsign -o dists/stable/InRelease dists/stable/Release

# =========================
# Arch
# =========================
if compgen -G "$arch_folder/*.pkg.tar.zst" > /dev/null; then
    # Database rebuilt from every package, oldest first (the last version of a package wins)
    cd "$arch_folder"
    rm -f "$name".db* "$name".files*
    find . -maxdepth 1 -name '*.pkg.tar.zst' -printf '%f\n' | sort -V | xargs repo-add -q --include-sigs "$name.db.tar.gz"
    # GitHub Pages: real files instead of the symbolic links of repo-add, signed databases
    for database in "$name.db" "$name.files"; do
        cp --remove-destination "$database.tar.gz" "$database"
        "${sign[@]}" --detach-sign --no-armor -o "$database.sig" "$database"
        cp "$database.sig" "$database.tar.gz.sig"
    done
fi

# =========================
# Repository files
# =========================
printf '%s\n' "[$name]" "name=$name repository" "baseurl=$url/fedora/\$releasever/\$basearch" \
    "enabled=1" "gpgcheck=1" "gpgkey=$url/RPM-GPG-KEY-tsukini" > "$pages/$name.repo"
touch "$pages/.nojekyll"
