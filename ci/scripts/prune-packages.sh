#!/bin/bash
# prune-packages.sh [--apply] [--keep <version>|<package>=<version>]... <checkout of gh-pages>
# prune-packages.sh --select [--keep ...]... < list
#
# The keep rule of the package site of every app, counted over every format (rpm, deb, arch, exe, msi, zip, apk).
# Kept: the 5 last major releases (X.0.0), the 3 last minor ones (X.Y.0), the last fix (X.Y.Z), the last pre-release,
# the newest of each package of each channel, and every version a kept package or --keep requires. The rest goes.
# Dry run by default: the list only. --apply removes the files and their .sig; the caller then rebuilds the metadata
# of the repositories (publish-packages.sh does). --keep: what packages published elsewhere require.
# --select reads "<file> <package> <version> [<package>=<version>...]" lines, writes "keep|drop <file>" ones
set -euo pipefail

# =========================
# Rule
# =========================
# Versions: X.Y.Z, plus the build number for a pre-release (a name ending in -pre)
rule='
function prerelease(name, raw) { return name ~ /-pre$/ || raw ~ /(pre|rc|alpha|beta)/ }
function version(name, raw,    core, rest, parts) {
    sub(/^[0-9]+:/, "", raw)
    if (!match(raw, /[0-9]+\.[0-9]+(\.[0-9]+)?/)) return ""
    core = substr(raw, RSTART, RLENGTH)
    rest = substr(raw, RSTART + RLENGTH)
    if (split(core, parts, ".") == 2) core = core ".0"
    if (prerelease(name, raw) && match(rest, /^-[0-9]+/)) core = core substr(rest, RSTART, RLENGTH)
    return core
}
function value(v,    p) {
    split(v, p, /[.-]/)
    return p[1] * 1000000000000 + p[2] * 1000000000 + p[3] * 1000000 + p[4]
}
# The <count> newest versions of a class become kept ones
function take(class, count,    i, v, best) {
    for (i = 0; i < count; i++) {
        best = ""
        for (v in classes) if (classes[v] == class && !(v in taken) && (best == "" || value(v) > value(best))) best = v
        if (best == "") return
        taken[best] = 1
        channels[(class == "pre" ? "pre" : "stable"), best] = 1
    }
}
BEGIN {
    count = split(keep, asked, " ")
    for (i = 1; i <= count; i++) {
        if (split(asked[i], pair, "=") == 2) wanted[pair[1], version(pair[1], pair[2])] = 1
        else anyway[version("", asked[i])] = 1
    }
}
NF >= 3 {
    lines++
    file[lines] = $1
    name[lines] = $2
    at[lines] = version($2, $3)
    channel[lines] = prerelease($2, $3) ? "pre" : "stable"
    for (i = 4; i <= NF; i++) needs[lines] = needs[lines] " " $i
}
END {
    for (i = 1; i <= lines; i++) {
        v = at[i]
        if (v == "") continue
        if (channel[i] == "pre") classes[v] = "pre"
        else classes[v] = v ~ /\.0\.0$/ ? "major" : v ~ /\.0$/ ? "minor" : "fix"
        key = channel[i] SUBSEP name[i]
        if (!(key in last) || value(v) > value(last[key])) last[key] = v
    }
    take("major", 5); take("minor", 3); take("fix", 1); take("pre", 1)
    for (key in last) {
        split(key, pair, SUBSEP)
        wanted[pair[2], last[key]] = 1
    }
    # What a kept package requires is kept too, and so on
    do {
        more = 0
        for (i = 1; i <= lines; i++) {
            if (kept[i]) continue
            if (at[i] != "" && !((channel[i], at[i]) in channels) && !((name[i], at[i]) in wanted) && !(at[i] in anyway)) continue
            kept[i] = 1
            more = 1
            count = split(needs[i], list, " ")
            for (n = 1; n <= count; n++)
                if (split(list[n], pair, "=") == 2) wanted[pair[1], version(pair[1], pair[2])] = 1
        }
    } while (more)
    for (i = 1; i <= lines; i++) print (kept[i] ? "keep" : "drop"), file[i]
}
'

# =========================
# Reading of the packages
# =========================
# <package file>: "<file> <package> <version> [<package>=<version>...]", only the exact and upper requirements
describe() {
    local file="$1" name="" version="" needs="" info base
    base="${file##*/}"
    case "$base" in
        *.rpm)
            read -r name version < <(rpm -qp --qf '%{NAME} %{VERSION}-%{RELEASE}\n' "$file" 2> /dev/null) || true
            needs="$(rpm -qp --requires "$file" 2> /dev/null | awk 'NF == 3 && ($2 == "=" || $2 == "<=") {sub(/\(.*/, "", $1); print $1 "=" $3}')"
            ;;
        *.deb)
            name="$(dpkg-deb -f "$file" Package)"
            version="$(dpkg-deb -f "$file" Version)"
            needs="$(dpkg-deb -f "$file" Depends | tr ',|' '\n\n' | sed -nE 's/^ *([^ :(]+)[^(]*\( *<?= *([^ )]+) *\).*/\1=\2/p')"
            ;;
        *.pkg.tar.*)
            info="$(bsdtar -xOf "$file" .PKGINFO)"
            name="$(sed -n 's/^pkgname = //p' <<< "$info")"
            version="$(sed -n 's/^pkgver = //p' <<< "$info")"
            needs="$(sed -nE 's/^depend = ([^<>=]+)<?=([^<>=]+)$/\1=\2/p' <<< "$info")"
            ;;
        *)
            # No metadata: <package>-<version>[-<build>]-... of the file name, a file without version is left alone
            [[ "$base" =~ ^(.*[^0-9.])[-_]v?([0-9]+\.[0-9]+(\.[0-9]+)?(-[0-9]+)?)([^0-9].*)?$ ]] || return 0
            name="${BASH_REMATCH[1]%[-_]v}"
            version="${BASH_REMATCH[2]}"
            if [[ "$base" =~ [-_]pre[-_.0-9] && "$name" != *-pre ]]; then name="$name-pre"; fi
            ;;
    esac
    # Nothing is removed on a partial view of the site
    if [[ -z "$name" ]] || [[ -z "$version" ]]; then
        echo "::error title=Package site::cannot read $file" >&2
        return 1
    fi
    echo "$file $name $version ${needs//$'\n'/ }"
}

# =========================
# Command line
# =========================
apply=false
select=false
keep=""
root=""
while [[ $# -gt 0 ]]; do
    case "$1" in
        --apply) apply=true ;;
        --select) select=true ;;
        --keep) keep="$keep ${2:?--keep <version>|<package>=<version>}"; shift ;;
        -*) echo "prune-packages: unknown option '$1'" >&2; exit 2 ;;
        *) root="$1" ;;
    esac
    shift
done

if [[ "$select" = true ]]; then
    awk -v keep="$keep" "$rule"
    exit 0
fi
cd "${root:?the directory of the gh-pages checkout}"

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
find . -path ./.git -prune -o -path ./docs -prune -o -type f \
    \( -name '*.rpm' -o -name '*.deb' -o -name '*.pkg.tar.zst' -o -name '*.pkg.tar.xz' \
    -o -name '*.exe' -o -name '*.msi' -o -name '*.zip' -o -name '*.apk' \) ! -name '* *' -print | sed 's|^\./||' | sort > "$work/files"
while read -r file; do
    describe "$file" >> "$work/list"
done < "$work/files"
touch "$work/list"
awk -v keep="$keep" "$rule" "$work/list" > "$work/result"

# =========================
# Report and removal
# =========================
before=0
after=0
gone=0
declare -A sizes
while read -r file; do
    sizes["$file"]="$(stat -c %s -- "$file")"
done < "$work/files"
# <keep|drop>: the versions of these files, one line
versions() {
    awk -v wanted="$1" 'NR == FNR {if ($1 == wanted) list[$2] = 1; next} $1 in list {print $3}' "$work/result" "$work/list" |
        sed -E 's/-1$//' | sort -uV | tr '\n' ' '
}
echo "kept versions: $(versions keep)"
echo "removed versions: $(versions drop)"
while read -r verdict file; do
    before=$((before + sizes["$file"]))
    if [[ "$verdict" = keep ]]; then
        after=$((after + sizes["$file"]))
        continue
    fi
    gone=$((gone + 1))
    echo "  $([ "$apply" = true ] && echo removed || echo would remove): $file ($((sizes["$file"] / 1000000)) MB)"
    if [[ "$apply" = true ]]; then rm -f -- "$file" "$file.sig"; fi
done < "$work/result"
echo "$gone files, size of the packages: $((before / 1000000)) MB -> $((after / 1000000)) MB$([ "$apply" = true ] || echo ' (dry run, nothing done)')"
if [[ "$after" -gt 1000000000 ]]; then
    echo "::warning title=Package site::$((after / 1000000)) MB of packages kept, over the 1 GB of GitHub Pages"
fi
