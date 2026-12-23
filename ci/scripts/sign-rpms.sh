#!/bin/bash
# sign-rpms.sh <folder>...: sign every RPM of the folders that is not yet, then check that each one is, so the
# files attached to a release and the ones published on gh-pages are the same signed bytes
# Environment: GPG_PRIVATE_KEY (base64), GPG_KEY_ID, GPG_PASSPHRASE. None of the three: nothing is signed
# (warning); only some of them: failure. 'signed=true|false' is added to $GITHUB_OUTPUT when it is set
set -euo pipefail

[[ $# -gt 0 ]] || { echo "usage: sign-rpms.sh <folder>..." >&2; exit 1; }

report() { if [[ -n "${GITHUB_OUTPUT:-}" ]]; then echo "signed=$1" >> "$GITHUB_OUTPUT"; fi; }

if [[ -z "${GPG_PRIVATE_KEY:-}${GPG_KEY_ID:-}${GPG_PASSPHRASE:-}" ]]; then
    echo "::warning title=RPM signature::no GPG secret: the packages of this run are not signed"
    report false
    exit 0
fi
: "${GPG_PRIVATE_KEY:?secret GPG_PRIVATE_KEY}" "${GPG_KEY_ID:?secret GPG_KEY_ID}"
: "${GPG_PASSPHRASE:?secret GPG_PASSPHRASE}"

packages=()
for folder in "$@"; do
    [[ -d "$folder" ]] || { echo "::error title=RPM signature::no folder $folder" >&2; exit 1; }
    while IFS= read -r -d '' file; do
        packages+=("$(realpath "$file")")
    done < <(find "$folder" -maxdepth 1 -type f -name '*.rpm' -print0 | sort -z)
done
if [[ "${#packages[@]}" -eq 0 ]]; then
    echo "No RPM to sign."
    report false
    exit 0
fi

# =========================
# Signing key
# =========================
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
base64 -d <<< "$GPG_PRIVATE_KEY" | gpg --batch --import
(umask 077 && printf '%s' "$GPG_PASSPHRASE" > "$work/passphrase")
gpg --armor --export "$GPG_KEY_ID" > "$work/key.asc"
rpm --import "$work/key.asc"

# =========================
# Signature
# =========================
# 'rpm -K' alone accepts a package that has digests and no signature
is_signed() { rpmkeys --define "_pkgverify_level signature" --checksig "$1" > /dev/null 2>&1; }

unsigned=()
for file in "${packages[@]}"; do
    is_signed "$file" || unsigned+=("$file")
done
if [[ "${#unsigned[@]}" -gt 0 ]]; then
    rpmsign --define "_signature gpg" --define "_gpg_name $GPG_KEY_ID" --define "__gpg $(command -v gpg)" \
        --define "_gpg_sign_cmd_extra_args --batch --yes --pinentry-mode loopback --passphrase-file $work/passphrase" \
        --addsign "${unsigned[@]}"
fi

for file in "${packages[@]}"; do
    is_signed "$file" || { echo "::error title=RPM signature::${file##*/} is not signed" >&2; exit 1; }
done
echo "${#packages[@]} RPM signed."
report true
