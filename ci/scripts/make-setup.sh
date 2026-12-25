#!/bin/bash
# make-setup.sh [--config <file>] [--<option> <value>]... <bundle.zip|folder> [setup.exe]: the NSIS installer of a
# bundle of bundle-windows.sh, with ci/windows/setup.nsi (default: <name>-windows-x64-setup.exe beside the bundle)
# A config file holds one '<option> <value>' by line ('#' comments), relative paths are of the current folder
#   name <name>                          program name: install folder, Start menu folder, "Apps and features" (required)
#   version <x.y.z>                      default: project() of CMakeLists.txt
#   publisher <text>, url <url>          default: TsukiNi22, the GitHub repository
#   exe <file>                           main program in the bundle (default: <name>.exe)
#   icon <file.ico>, license <file>      icon of the setup and of the shortcuts, licence page
#   shortcut <label[|arguments[|exe]]>   Start menu entry (repeatable), the first one is started by the last page
#   autostart <arguments[|exe]>          unchecked "Start with Windows" component
#   firewall <TCP|UDP:ports[:exe]>       inbound rule for the private and domain networks (repeatable)
#   path                                 add the install folder to the PATH of the machine
#   extra <file or folder>               put beside the program (repeatable)
#   uninstall <arguments[|exe]>          run (as administrator, 60 s at most) before an uninstall removes the files,
#                                        for what the program set up itself; not when an update replaces it
# Environment: MAKENSIS. Writes app=, exe=, path= and setup= to $GITHUB_OUTPUT when set
set -euo pipefail

die() { echo "make-setup: $*" >&2; exit 1; }

app_name=""
version=""
publisher="TsukiNi22"
url=""
exe=""
icon=""
license=""
autostart=""
has_autostart=0
uninstall=""
add_path=0
shortcuts=()
rules=()
extras=()

apply() { # <option> <value>
    if [[ "$1" != path && "$1" != autostart && -z "$2" ]]; then die "value missing: $1"; fi
    case "$1" in
        name) app_name="$2" ;;
        version) version="$2" ;;
        publisher) publisher="$2" ;;
        url) url="$2" ;;
        exe) exe="$2" ;;
        icon) icon="$2" ;;
        license) license="$2" ;;
        shortcut) shortcuts+=("$2") ;;
        autostart) autostart="$2"; has_autostart=1 ;;
        firewall) rules+=("$2") ;;
        uninstall) uninstall="$2" ;;
        path) add_path=1 ;;
        extra) extras+=("$2") ;;
        *) die "unknown option: $1" ;;
    esac
}

read_config() { # <file>
    local line option value
    [[ -f "$1" ]] || die "no such config file: $1"
    while IFS= read -r line || [[ -n "$line" ]]; do
        line="${line%$'\r'}"
        line="${line#"${line%%[![:space:]]*}"}"
        line="${line%"${line##*[![:space:]]}"}"
        [[ -n "$line" && "$line" != \#* ]] || continue
        option="${line%%[[:space:]]*}"
        value="${line#"$option"}"
        value="${value#"${value%%[![:space:]]*}"}"
        apply "$option" "$value"
    done < "$1"
}

positional=()
while [[ $# -gt 0 ]]; do
    case "$1" in
        --path) apply path ""; shift ;;
        --config) [[ $# -gt 1 ]] || die "value missing: $1"; read_config "$2"; shift 2 ;;
        --*) [[ $# -gt 1 ]] || die "value missing: $1"; apply "${1#--}" "$2"; shift 2 ;;
        *) positional+=("$1"); shift ;;
    esac
done
[[ ${#positional[@]} -ge 1 && ${#positional[@]} -le 2 ]] || die "usage: make-setup.sh [options] <bundle.zip|folder> [setup.exe]"
bundle="${positional[0]}"

name_form='^[A-Za-z0-9][A-Za-z0-9._ -]*$'
[[ "$app_name" =~ $name_form ]] || die "name missing or not a file name: '$app_name'"
if [[ -z "$version" && -f CMakeLists.txt ]]; then
    version="$(sed -nE 's/^project\(.*VERSION ([0-9]+(\.[0-9]+)*).*/\1/p' CMakeLists.txt | sed -n 1p)"
fi
version_form='^[0-9]+(\.[0-9]+){0,3}$'
[[ "$version" =~ $version_form ]] || die "version missing or not x.y.z: '$version'"
IFS=. read -ra numbers <<< "$version"
version_4="${numbers[0]}.${numbers[1]:-0}.${numbers[2]:-0}.${numbers[3]:-0}"
[[ -n "$url" ]] || url="https://github.com/${GITHUB_REPOSITORY:-TsukiNi22/$app_name}"
[[ -n "$exe" ]] || exe="$app_name.exe"
[[ -z "$icon" || -f "$icon" ]] || die "no such icon: $icon"
[[ -z "$license" || -f "$license" ]] || die "no such licence: $license"
[[ -e "$bundle" ]] || die "no such bundle: $bundle"

makensis="${MAKENSIS:-makensis}"
command -v "$makensis" > /dev/null || die "$makensis missing (mingw32-nsis)"
template="$(cd "$(dirname "$0")/../windows" && pwd)/setup.nsi"
[[ -f "$template" ]] || die "no template: $template"

output="${positional[1]:-$(dirname "$bundle")/$app_name-windows-x64-setup.exe}"
mkdir -p "$(dirname "$output")"
output="$(cd "$(dirname "$output")" && pwd)/$(basename "$output")"

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
stage="$work/stage"
mkdir -p "$stage"

# The files to install: the bundle (without its top folder), the extra files, the icon
if [[ -d "$bundle" ]]; then
    cp -r "$bundle/." "$stage/"
else
    command -v unzip > /dev/null || die "unzip missing"
    unzip -q "$bundle" -d "$work/unzipped"
    top=("$work/unzipped"/*)
    if [[ ${#top[@]} -eq 1 && -d "${top[0]}" ]]; then
        cp -r "${top[0]}/." "$stage/"
    else
        cp -r "$work/unzipped/." "$stage/"
    fi
fi
for extra in "${extras[@]}"; do
    [[ -e "$extra" ]] || die "no such file: $extra"
    cp -r "$extra" "$stage/"
done
if [[ -n "$icon" ]]; then cp -f "$icon" "$stage/$app_name.ico"; fi

# A '$' or a '"' in an NSIS string
nsis() { # <text>
    local value="$1" dollar='$$' quote='$\"'
    value=${value//\$/"$dollar"}
    value=${value//\"/"$quote"}
    printf '%s' "$value"
}

installed() { # <program of the bundle>: its path on the installed system
    local file="${1//\\//}"
    [[ -f "$stage/$file" ]] || die "not in the bundle: $file"
    printf '%s' "\$INSTDIR\\$(nsis "${file//\//\\}")"
}

define() { # <name> <value already escaped>
    printf '!define %s "%s"\n' "$1" "$2"
}

app_exe="$(installed "$exe")"
display_icon="$app_exe"
shortcut_icon=""
if [[ -n "$icon" ]]; then
    display_icon="\$INSTDIR\\$app_name.ico"
    shortcut_icon=" \"$display_icon\""
fi

# The list of what is installed, the only files the uninstaller removes
(
    cd "$stage"
    find . ! -type d | sed 's|^\./||' | LC_ALL=C sort > "$work/files"
    find . -depth -mindepth 1 -type d | sed 's|^\./||' > "$work/folders"
)
size_kb="$(du -sk "$stage" | cut -f1)"

config="$work/config.nsh"
{
    printf '\xef\xbb\xbf' # read as UTF-8
    define APP_NAME "$app_name"
    define VERSION "$version"
    define VERSION_4 "$version_4"
    define PUBLISHER "$(nsis "$publisher")"
    define APP_URL "$(nsis "$url")"
    define APP_EXE "$app_exe"
    define DISPLAY_ICON "$display_icon"
    define SIZE_KB "$size_kb"
    # paths makensis reads while building: no '$' to escape there
    define SOURCE "$stage"
    define OUTFILE "$output"
    if [[ -n "$icon" ]]; then define APP_ICON "$stage/$app_name.ico"; fi
    if [[ -n "$license" ]]; then define LICENSE_FILE "$(cd "$(dirname "$license")" && pwd)/$(basename "$license")"; fi
    if [[ "$add_path" -eq 1 ]]; then echo "!define ADD_PATH"; fi

    # A program which runs keeps its file locked
    echo '!macro X_REQUIRE_CLOSED PREFIX'
    while IFS= read -r file; do
        [[ "${file,,}" == *.exe ]] || continue
        printf '    Push "%s"\n    Call ${PREFIX}RequireClosed\n' "$(nsis "${file//\//\\}")"
    done < "$work/files"
    echo '!macroend'

    echo '!macro X_REMOVE_FILES'
    while IFS= read -r file; do
        printf '    Delete "$INSTDIR\\%s"\n' "$(nsis "${file//\//\\}")"
    done < "$work/files"
    while IFS= read -r folder; do
        printf '    RMDir "$INSTDIR\\%s"\n' "$(nsis "${folder//\//\\}")"
    done < "$work/folders"
    echo '!macroend'

    if [[ ${#shortcuts[@]} -gt 0 ]]; then
        bad='[\/:*?"<>`]'
        first=""
        lines=""
        for shortcut in "${shortcuts[@]}"; do
            IFS='|' read -r label arguments program <<< "$shortcut"
            [[ -n "$label" && ! "$label" =~ $bad ]] || die "shortcut label is not a file name: '$label'"
            [[ -n "$first" ]] || first="$label"
            target="$(installed "${program:-$exe}")"
            lines+="    CreateShortcut \"\$SMPROGRAMS\\$app_name\\$(nsis "$label").lnk\" \"$target\""
            lines+=" \"$(nsis "$arguments")\"$shortcut_icon"$'\n'
        done
        define APP_RUN "$(nsis "$first")"
        printf '!macro X_SHORTCUTS\n%s!macroend\n' "$lines"
    fi

    if [[ "$has_autostart" -eq 1 ]]; then
        IFS='|' read -r arguments program <<< "$autostart"
        target="$(installed "${program:-$exe}")"
        echo "!define APP_AUTOSTART"
        echo '!macro X_AUTOSTART'
        printf '    CreateShortcut "$SMSTARTUP\\%s.lnk" "%s" "%s"%s\n' "$app_name" "$target" "$(nsis "$arguments")" "$shortcut_icon"
        echo '!macroend'
    fi

    if [[ -n "$uninstall" ]]; then
        IFS='|' read -r arguments program <<< "$uninstall"
        [[ "$arguments" != *'`'* ]] || die "uninstall arguments with a backquote: '$arguments'"
        target="$(installed "${program:-$exe}")"
        echo "!define HAS_UNINSTALL_HOOK"
        echo '!macro X_BEFORE_UNINSTALL'
        printf '    nsExec::ExecToLog /TIMEOUT=60000 `"%s" %s`\n    Pop $0\n' "$target" "$(nsis "$arguments")"
        echo '!macroend'
    fi

    if [[ ${#rules[@]} -gt 0 ]]; then
        rule_form='^(TCP|UDP):([0-9][0-9,-]*)(:([^:"]+))?$'
        echo "!define HAS_FIREWALL"
        echo '!macro X_FIREWALL'
        for rule in "${rules[@]}"; do
            [[ "$rule" =~ $rule_form ]] || die "firewall rule is not TCP|UDP:ports[:exe]: '$rule'"
            protocol="${BASH_REMATCH[1]}"
            ports="${BASH_REMATCH[2]}"
            program="${BASH_REMATCH[4]:-$exe}"
            target="$(installed "$program")"
            printf '    nsExec::ExecToLog `"$SYSDIR\\netsh.exe" advfirewall firewall add rule name="%s" dir=in action=allow' "$app_name"
            printf ' program="%s" protocol=%s localport=%s profile=private,domain`\n' "$target" "$protocol" "$ports"
            echo '    Pop $0'
        done
        echo '!macroend'
    fi
} > "$config"

rm -f "$output"
"$makensis" -V2 -INPUTCHARSET UTF8 "-DCONFIG=$config" "$template"
[[ -f "$output" ]] || die "makensis wrote no $output"

if [[ -n "${GITHUB_OUTPUT:-}" ]]; then
    {
        echo "app=$app_name"
        echo "exe=${exe//\//\\}"
        echo "path=$([[ "$add_path" -eq 1 ]] && echo true || echo false)"
        echo "setup=$(basename "$output")"
    } >> "$GITHUB_OUTPUT"
fi
echo "make-setup: $output ($(du -h "$output" | cut -f1))"
