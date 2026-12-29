#!/bin/bash
# repo.sh <site> [incoming]: indexes the package repository of <site> (the gh-pages branch), one copy of each package:
# RPM pool fedora/<arch>/ with the same metadata in every fedora/<version>/<arch>/, one apt suite for Debian and
# Ubuntu, one pacman database. <incoming> holds new packages, signed and added to the pools.
# Environment: GPG_KEY_ID (key already imported), GPG_PASSPHRASE, FEDORA_VERSIONS (else asked to releases.py)
set -euo pipefail
shopt -s nullglob

here="$(dirname "$(realpath "${BASH_SOURCE[0]}")")"
# shellcheck source=packages.sh
source "$here/packages.sh"

site="$(realpath -m "${1:?site folder}")"
incoming="${2:+$(realpath "$2")}"
arch=x86_64
: "${GPG_KEY_ID:?}"

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
(umask 077 && printf '%s' "${GPG_PASSPHRASE:-}" > "$work/passphrase")

sign() {
    gpg --batch --yes --pinentry-mode loopback --passphrase-file "$work/passphrase" --default-key "$GPG_KEY_ID" "$@"
}

# The versions to serve: the supported ones and every one already served
versions="${FEDORA_VERSIONS:-$(python3 "$here/releases.py" fedora)}"
for dir in "$site"/fedora/[0-9]*; do
    versions+=" ${dir##*/}"
done
versions="$(tr ' ' '\n' <<< "$versions" | grep . | sort -un | paste -sd' ')"

rpm_pool="$site/fedora/$arch"
deb_pool="$site/debian/pool/main"
arch_pool="$site/arch/$arch"
mkdir -p "$rpm_pool" "$deb_pool" "$arch_pool"

# =========================
# Old layout: packages in fedora/<version>/<arch>/, moved to the single pool
# =========================
for file in "$site"/fedora/[0-9]*/"$arch"/*.rpm; do
    if [[ -e "$rpm_pool/${file##*/}" ]]; then
        rm -- "$file"
    else
        mv -- "$file" "$rpm_pool/"
    fi
done

# =========================
# New packages
# =========================
if [[ -n "$incoming" ]]; then
    rpms=("$incoming"/*.rpm)
    if ((${#rpms[@]})); then
        rpm --define "_gpg_name $GPG_KEY_ID" \
            --define "_gpg_sign_cmd_extra_args --batch --pinentry-mode loopback --passphrase-file $work/passphrase" \
            --addsign "${rpms[@]}" > /dev/null
        gpg --armor --export "$GPG_KEY_ID" > "$work/key.asc"
        rpmkeys --dbpath "$work/rpmdb" --import "$work/key.asc"
        rpmkeys --dbpath "$work/rpmdb" --checksig "${rpms[@]}"
        mv -- "${rpms[@]}" "$rpm_pool/"
    fi
    debs=("$incoming"/*.deb)
    if ((${#debs[@]})); then
        mv -- "${debs[@]}" "$deb_pool/"
    fi
    for file in "$incoming"/*.pkg.tar.zst; do
        sign --detach-sign --no-armor -o "$file.sig" "$file"
        mv -- "$file" "$file.sig" "$arch_pool/"
    done
fi

# =========================
# Old versions
# =========================
# <name>-pre-<version>-<rest>: only the last PKG_KEEP_PRE versions of each pre-release package
prune_pre() {
    local dir="$1" ext="$2"
    find "$dir" -maxdepth 1 -name "*-pre-[0-9]*.$ext" -printf '%f\n' \
        | sed -E 's/^(.+-pre)-([0-9]+\.[0-9]+\.[0-9]+)-(.+)$/\1 \2 \3/' \
        | sort -k1,1 -k3,3 -k2,2V \
        | awk -v keep="$PKG_KEEP_PRE" '{key = $1 " " $3; n[key]++; f[key, n[key]] = $1 "-" $2 "-" $3}
            END {for (k in n) for (i = 1; i <= n[k] - keep; i++) print f[k, i]}' \
        | while read -r file; do
            echo "Prune old pre-release: $file"
            rm -f -- "$dir/$file" "$dir/$file.sig"
        done
}

if [[ -n "${PKG_PRUNE:-}" ]]; then
    $PKG_PRUNE "$site"
else
    prune_pre "$rpm_pool" rpm
    prune_pre "$deb_pool" deb
    prune_pre "$arch_pool" pkg.tar.zst
fi

# =========================
# Nothing new: no new metadata, no commit
# =========================
manifest() {
    echo "key $GPG_KEY_ID"
    echo "fedora $versions"
    (cd "$site" && find fedora debian/pool arch -type f \( -name '*.rpm' -o -name '*.deb' -o -name '*.pkg.tar.zst' \) -print0 \
        | sort -z | xargs -0 -r sha256sum)
}

manifest > "$work/manifest"
if [[ -f "$site/packages.manifest" && "$(< "$work/manifest")" == "$(< "$site/packages.manifest")" ]]; then
    echo "Repository unchanged."
    exit 0
fi

# =========================
# RPM: one metadata, copied in every version folder (its links point to the pool)
# =========================
rpms=("$rpm_pool"/*.rpm)
if ((${#rpms[@]})); then
    mkdir "$work/rpm"
    createrepo_c --quiet --location-prefix="../../$arch/" --outputdir="$work/rpm" "$rpm_pool"
    sign --detach-sign --armor -o "$work/rpm/repodata/repomd.xml.asc" "$work/rpm/repodata/repomd.xml"
    for version in $versions; do
        mkdir -p "$site/fedora/$version/$arch"
        rm -rf "$site/fedora/$version/$arch/repodata"
        cp -r "$work/rpm/repodata" "$site/fedora/$version/$arch/repodata"
    done
fi

# =========================
# DEB: one suite for every Debian and Ubuntu
# =========================
debs=("$deb_pool"/*.deb)
if ((${#debs[@]})); then
    (
        cd "$site/debian"
        dist="dists/stable/main/binary-amd64"
        mkdir -p "$dist"
        dpkg-scanpackages --multiversion pool/main /dev/null > "$dist/Packages"
        gzip -k -f -n "$dist/Packages"
        xz -k -f "$dist/Packages"
        rm -f dists/stable/Release dists/stable/Release.gpg dists/stable/InRelease
        apt-ftparchive \
            -o "APT::FTPArchive::Release::Origin=$PKG_ORIGIN" \
            -o "APT::FTPArchive::Release::Label=$PKG_NAME" \
            -o "APT::FTPArchive::Release::Suite=stable" \
            -o "APT::FTPArchive::Release::Codename=stable" \
            -o "APT::FTPArchive::Release::Components=main" \
            -o "APT::FTPArchive::Release::Architectures=amd64" \
            release dists/stable > "$work/Release"
        cp "$work/Release" dists/stable/Release
        sign --detach-sign --armor -o dists/stable/Release.gpg dists/stable/Release
        sign --clearsign -o dists/stable/InRelease dists/stable/Release
    )
fi

# =========================
# Arch
# =========================
packages=("$arch_pool"/*.pkg.tar.zst)
if ((${#packages[@]})); then
    (
        cd "$arch_pool"
        # Signature of the packages added by hand
        for file in *.pkg.tar.zst; do
            [[ -f "$file.sig" ]] || sign --detach-sign --no-armor -o "$file.sig" "$file"
        done
        # Database rebuilt from every package, oldest first (the last version of a package wins)
        rm -f -- "$PKG_NAME".db* "$PKG_NAME".files*
        find . -maxdepth 1 -name '*.pkg.tar.zst' -printf '%f\n' | sort -V \
            | xargs repo-add -q --include-sigs "$PKG_NAME.db.tar.gz"
        # GitHub Pages: real files instead of the symbolic links of repo-add, signed databases
        for db in "$PKG_NAME.db" "$PKG_NAME.files"; do
            cp --remove-destination "$db.tar.gz" "$db"
            sign --detach-sign --no-armor -o "$db.sig" "$db"
            cp "$db.sig" "$db.tar.gz.sig"
        done
    )
fi

cp "$work/manifest" "$site/packages.manifest"
echo "Repository indexed for Fedora $versions, Debian / Ubuntu (stable) and Arch."
