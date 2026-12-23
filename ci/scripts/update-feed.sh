#!/bin/bash
# update-feed.sh <application> <tag> <owner/repository> <assets folder> <notes file> <output folder>:
# updates.json (the release as x::suite reads it) and updates.json.sig (Ed25519, raw) in the output folder.
# The private key (PEM) comes from XSUITE_UPDATE_KEY, the public one it must match from XSUITE_UPDATE_PUBLIC_KEY
# (default: the one beside this script). Nothing is made without a key, or for a pre-release tag
set -euo pipefail

app="${1:?application}"
tag="${2:?tag}"
repository="${3:?owner/repository}"
assets="${4:?assets folder}"
notes="${5:?notes file}"
output="${6:?output folder}"
public="${XSUITE_UPDATE_PUBLIC_KEY:-$(dirname "$0")/../update-ed25519.pub.pem}"

if [[ "$tag" == *-* ]]; then
    echo "::notice title=Update feed::no feed for the pre-release $tag"
    exit 0
fi
if [[ -z "${XSUITE_UPDATE_KEY:-}" ]]; then
    echo "::warning title=Update feed::no XSUITE_UPDATE_KEY secret: this release has no signed updates.json"
    exit 0
fi

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
mkdir -p "$output"

# One entry per file, the size and the digest of what is attached
: > "$work/assets.jsonl"
while IFS= read -r file; do
    name="$(basename "$file")"
    size="$(stat -c %s "$file")"
    [[ "$name" == SHA256SUMS || "$size" -eq 0 || "$size" -gt $((1024 * 1024 * 1024)) ]] && continue
    jq -cn --arg name "$name" --arg url "https://github.com/$repository/releases/download/$tag/$name" \
        --arg sha256 "$(sha256sum "$file" | cut -d ' ' -f 1)" --argjson size "$size" \
        '{name: $name, url: $url, sha256: $sha256, size: $size}' >> "$work/assets.jsonl"
done < <(find "$assets" -type f | sort)

now="$(date +%s)"
# The notes are shown in a terminal: no control character, 16 KiB at most
jq -cn --arg app "$app" --arg version "${tag#v}" --rawfile notes "$notes" --slurpfile assets "$work/assets.jsonl" \
    --argjson now "$now" --argjson expires "$((now + 365 * 24 * 3600))" \
    '{format: 1, generated: $now, expires: $expires, sequence: $now,
      apps: [{name: $app, version: $version,
              notes: ($notes | gsub("[\u0000-\u0008\u000b-\u001f\u007f]"; "") | .[0:4000]),
              assets: $assets}]}' > "$output/updates.json"

# openssl reads the key from a file, removed with the folder
(umask 077 && printf '%s\n' "$XSUITE_UPDATE_KEY" > "$work/key.pem")
openssl pkeyutl -sign -rawin -inkey "$work/key.pem" -in "$output/updates.json" -out "$output/updates.json.sig"

# A wrong secret would publish a feed every application refuses
if ! openssl pkeyutl -verify -rawin -pubin -inkey "$public" -in "$output/updates.json" -sigfile "$output/updates.json.sig" > /dev/null; then
    rm -f "$output/updates.json" "$output/updates.json.sig"
    echo "::error title=Update feed::XSUITE_UPDATE_KEY is not the private key of $public" >&2
    exit 1
fi
