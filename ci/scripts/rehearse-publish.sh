#!/bin/bash
# rehearse-publish.sh <packages folder> <site folder>: publish-packages.sh as a tag runs it, with a throwaway signing
# key; nothing is pushed. <site> is a checkout of gh-pages or an empty folder. Environment: GITHUB_REPOSITORY,
# FEDORA_VERSIONS, X_PRUNE
set -euo pipefail

packages="${1:?packages folder}"
site="${2:?site folder}"
here="$(dirname "$(realpath "${BASH_SOURCE[0]}")")"

GNUPGHOME="$(mktemp -d)"
export GNUPGHOME GPG_PASSPHRASE=rehearsal
gpg --batch --pinentry-mode loopback --passphrase "$GPG_PASSPHRASE" \
    --quick-generate-key 'Rehearsal <rehearsal@invalid>' rsa3072 sign 1d
GPG_KEY_ID="$(gpg --list-secret-keys --with-colons | awk -F: '$1 == "sec" {print $5; exit}')"
GPG_PRIVATE_KEY="$(gpg --batch --pinentry-mode loopback --passphrase "$GPG_PASSPHRASE" \
    --export-secret-keys "$GPG_KEY_ID" | base64 -w0)"
export GPG_KEY_ID GPG_PRIVATE_KEY

# Signed with the key of the releases by the job before: the throwaway one signs them again
rpmsign --delsign "$packages"/*.rpm > /dev/null

mkdir -p "$site"
bash "$here/publish-packages.sh" "$packages" "$site"
