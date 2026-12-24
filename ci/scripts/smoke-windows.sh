#!/bin/bash
# smoke-windows.sh [-e <program.exe>] [--run <arguments>]... <archive.zip> [-- <command> [arguments...]]: the zip,
# unpacked in an empty folder (with a space and an accent), runs under wine in a new prefix without any DLL of the
# computer: --version, --help, each --run, then the command (run from the current folder with SMOKE_EXE,
# SMOKE_FOLDER and the prefix of this run). Only this prefix is stopped, then deleted
# Environment: WINE, WINESERVER, SMOKE_DIR (default: ~/.cache), SMOKE_TIMEOUT (seconds of a run, default 120)
set -euo pipefail

die() { echo "smoke-windows: $*" >&2; exit 1; }

program=""
archive=""
runs=()
command_line=()
while [[ $# -gt 0 ]]; do
    case "$1" in
        -e) [[ $# -gt 1 ]] || die "value missing: -e"; program="$2"; shift 2 ;;
        --run) [[ $# -gt 1 ]] || die "value missing: --run"; runs+=("$2"); shift 2 ;;
        --) shift; command_line=("$@"); break ;;
        -*) die "unknown option: $1" ;;
        *) [[ -z "$archive" ]] || die "one archive only: $1"; archive="$1"; shift ;;
    esac
done
[[ -f "$archive" ]] || die "no such archive: ${archive:-(none given)}"

wine="${WINE:-wine}"
wineserver="${WINESERVER:-wineserver}"
seconds="${SMOKE_TIMEOUT:-120}"
for tool in "$wine" "$wineserver" unzip timeout; do
    command -v "$tool" > /dev/null || die "$tool missing"
done

base="${SMOKE_DIR:-${XDG_CACHE_HOME:-$HOME/.cache}}"
mkdir -p "$base"
work="$(mktemp -d -p "$(cd "$base" && pwd)" smoke-windows.XXXXXX)"
prefix="$work/prefix"
xauthority="${XAUTHORITY:-$HOME/.Xauthority}"

# In the prefix of this run, away from the files of the user, and no DLL found outside the folder of the program
isolated() { # <command> [arguments...]
    env HOME="$work/home" XDG_CONFIG_HOME="$work/home/.config" XDG_DATA_HOME="$work/home/.local/share" \
        XDG_CACHE_HOME="$work/home/.cache" XAUTHORITY="$xauthority" LC_ALL=C.UTF-8 WINEPREFIX="$prefix" WINEPATH= \
        WINEDEBUG=-all WINEDLLOVERRIDES="winemenubuilder.exe=d;mscoree,mshtml=" "$@"
}

cleanup() {
    if [[ -d "$prefix" ]]; then
        isolated "$wineserver" -k > /dev/null 2>&1 || true
        isolated timeout 30 "$wineserver" -w > /dev/null 2>&1 || true
    fi
    rm -rf "$work"
}
trap cleanup EXIT
trap 'exit 130' INT TERM

folder="$work/smoke é"
mkdir -p "$work/home" "$folder"
unzip -q "$archive" -d "$folder"
top=("$folder"/*)
if [[ ${#top[@]} -eq 1 && -d "${top[0]}" ]]; then folder="${top[0]}"; fi

if [[ -z "$program" ]]; then
    name="$(basename "$archive" .zip)"
    program="${name%-windows-x64}.exe"
    if [[ ! -f "$folder/$program" ]]; then
        programs=("$folder"/*.exe)
        [[ ${#programs[@]} -eq 1 && -f "${programs[0]}" ]] || die "several programs or none, give it with -e"
        program="${programs[0]##*/}"
    fi
fi
[[ -f "$folder/$program" ]] || die "not in the archive: $program"

run() { # [arguments...]
    local status=0
    echo "smoke-windows: $program $*"
    isolated timeout --kill-after=10 "$seconds" "$wine" "$folder/$program" "$@" || status=$?
    [[ "$status" -eq 0 ]] || die "$program $* failed (exit $status)"
}

isolated timeout --kill-after=10 300 "$wine" wineboot --init > /dev/null 2>&1 || die "the wine prefix was not created"
run --version
run --help
for arguments in "${runs[@]}"; do
    read -ra words <<< "$arguments"
    run "${words[@]}"
done
if [[ ${#command_line[@]} -gt 0 ]]; then
    echo "smoke-windows: ${command_line[*]}"
    status=0
    SMOKE_EXE="$folder/$program" SMOKE_FOLDER="$folder" isolated "${command_line[@]}" || status=$?
    [[ "$status" -eq 0 ]] || die "the command failed (exit $status)"
fi
echo "smoke-windows: ok"
