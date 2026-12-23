#!/bin/bash
# publish-packages.sh <packages folder> <checkout of gh-pages>: sign the packages and update the three
# repositories (fedora/<release>/x86_64, debian/, arch/x86_64). Every stable package is kept, only the
# 5 last versions of each -pre one.
# Environment: GPG_PRIVATE_KEY (base64), GPG_KEY_ID, GPG_PASSPHRASE, GITHUB_REPOSITORY (owner/name)
set -euo pipefail

packages="$(realpath "${1:?packages folder}")"
pages="$(realpath "${2:?gh-pages folder}")"
: "${GPG_PRIVATE_KEY:?secret GPG_PRIVATE_KEY}" "${GPG_KEY_ID:?secret GPG_KEY_ID}"
: "${GPG_PASSPHRASE:?secret GPG_PASSPHRASE}" "${GITHUB_REPOSITORY:?owner/name}"

owner="${GITHUB_REPOSITORY%%/*}"
name="${GITHUB_REPOSITORY##*/}"
url="https://${owner,,}.github.io/$name"
keep=5

# =========================
# Signing key
# =========================
base64 -d <<< "$GPG_PRIVATE_KEY" | gpg --batch --import
passphrase="$(mktemp)"
trap 'rm -f "$passphrase"' EXIT
printf '%s' "$GPG_PASSPHRASE" > "$passphrase"
sign=(gpg --batch --yes --pinentry-mode loopback --passphrase-file "$passphrase" --default-key "$GPG_KEY_ID")

# =========================
# Pruning
# =========================
# <folder> <find pattern> <sed to '<package> <version>'> : remove all but the $keep last versions
prune() {
    local folder="$1" pattern="$2" expression="$3"
    find "$folder" -maxdepth 1 -name "$pattern" -printf '%f\n' \
        | sed -E "s/$expression/\\1 \\2 &/" \
        | sort -k1,1 -k2,2V \
        | awk -v keep="$keep" '{n[$1]++; f[$1, n[$1]] = $3} END {for (k in n) for (i = 1; i <= n[k] - keep; i++) print f[k, i]}' \
        | while read -r file; do
            echo "Prune old pre-release: $file"
            rm -f "${folder:?}/${file:?}" "${folder:?}/${file:?}.sig"
        done
}

# =========================
# RPM
# =========================
release="$(rpm -E '%{?fedora}')"
rpm_folder="$pages/fedora/${release:-44}/x86_64"
mkdir -p "$rpm_folder"

gpg --armor --export "$GPG_KEY_ID" > "$pages/RPM-GPG-KEY-tsukini"
rpm --import "$pages/RPM-GPG-KEY-tsukini"
cat > ~/.rpmmacros << EOF
%_signature gpg
%_gpg_name $GPG_KEY_ID
%__gpg $(command -v gpg)
%_gpg_sign_cmd_extra_args --batch --yes --pinentry-mode loopback --passphrase-file $passphrase
EOF
rpm --addsign "$packages"/*.rpm
rpm -K "$packages"/*.rpm
cp "$packages"/*.rpm "$rpm_folder/"

# Named by their metadata: the file names of CPack do not hold the package name
for file in "$rpm_folder"/*.rpm; do
    rpm -qp --qf "%{NAME} %{VERSION}-%{RELEASE} ${file##*/}\n" "$file" 2> /dev/null
done | grep -E '^[^ ]+-pre ' | sort -k1,1 -k2,2V \
    | awk -v keep="$keep" '{n[$1]++; f[$1, n[$1]] = $3} END {for (k in n) for (i = 1; i <= n[k] - keep; i++) print f[k, i]}' \
    | while read -r file; do
        echo "Prune old pre-release: $file"
        rm -f "${rpm_folder:?}/${file:?}"
    done || true # no -pre package yet

createrepo_c --update "$rpm_folder"
"${sign[@]}" --detach-sign --armor -o "$rpm_folder/repodata/repomd.xml.asc" "$rpm_folder/repodata/repomd.xml"

# =========================
# DEB
# =========================
pool="$pages/debian/pool/main"
index="$pages/debian/dists/stable/main/binary-amd64"
mkdir -p "$pool" "$index"
# Stored as <package>_<version>_<architecture>.deb
for file in "$packages"/*.deb; do
    cp "$file" "$pool/$(dpkg-deb -f "$file" Package)_$(dpkg-deb -f "$file" Version)_$(dpkg-deb -f "$file" Architecture).deb"
done
prune "$pool" '*-pre_*.deb' '^([^_]+)_([^_]+)_[^_]+\.deb$'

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
shopt -s nullglob
arch_packages=("$packages"/*.pkg.tar.zst)
if [[ "${#arch_packages[@]}" -gt 0 ]]; then
    arch_folder="$pages/arch/x86_64"
    mkdir -p "$arch_folder"
    for file in "${arch_packages[@]}"; do
        "${sign[@]}" --detach-sign --no-armor -o "$arch_folder/${file##*/}.sig" "$file"
        cp "$file" "$arch_folder/"
    done
    prune "$arch_folder" '*-pre-[0-9]*.pkg.tar.zst' '^(.+-pre)-([0-9.]+-[0-9]+)-[a-z0-9_]+\.pkg\.tar\.zst$'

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
