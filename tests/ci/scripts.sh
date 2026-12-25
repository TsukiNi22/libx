#!/bin/bash
# scripts.sh <folder of the CI scripts>: the scripts against a small project made in a temporary folder
set -euo pipefail

scripts="${1:?scripts}"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"

failures=0
expect() { # <0 or 1: success or failure> <command>...
    local wanted="$1" got=0
    shift
    "$@" > output 2>&1 || got=1
    if [[ "$got" -ne "$wanted" ]]; then
        echo "FAIL (wanted $wanted): $*"
        cat output
        failures=$((failures + 1))
    fi
}

printf 'project(demo VERSION 1.2.3 LANGUAGES CXX)\n' > CMakeLists.txt
printf '# Changelog\n\n## v1.2.3 - 2026-12-23\n- first\n\n## [pre-release]\n- next\n\n## v1.2.2 - 2026-12-01\n- old\n' > CHANGELOG.md

# check-version.sh
expect 0 bash "$scripts/check-version.sh" v1.2.3
expect 0 bash "$scripts/check-version.sh" v1.2.3-pre
expect 1 bash "$scripts/check-version.sh" v1.3.0

# release-notes.sh
expect 0 bash "$scripts/release-notes.sh" v1.2.3
cp output released
expect 0 grep -qx -- '- first' released
expect 0 bash "$scripts/release-notes.sh" v1.3.0-pre
expect 1 bash "$scripts/release-notes.sh" v9.9.9

# update-feed.sh, with a key made for the test
if command -v jq > /dev/null && command -v openssl > /dev/null && openssl genpkey -algorithm ed25519 -out key.pem 2> /dev/null; then
    openssl pkey -in key.pem -pubout -out key.pub.pem
    mkdir -p assets
    printf 'a package' > assets/demo.rpm
    printf 'notes\twith a \033 control\n' > NOTES.md
    export XSUITE_UPDATE_PUBLIC_KEY="$work/key.pub.pem"

    XSUITE_UPDATE_KEY="$(cat key.pem)" expect 0 bash "$scripts/update-feed.sh" demo v1.2.3 owner/demo assets NOTES.md feed
    expect 0 openssl pkeyutl -verify -rawin -pubin -inkey key.pub.pem -in feed/updates.json -sigfile feed/updates.json.sig
    expect 0 jq -e '.apps[0] | .name == "demo" and .version == "1.2.3" and .notes == "notes\twith a  control\n"
        and .assets[0].size == 9 and .assets[0].url == "https://github.com/owner/demo/releases/download/v1.2.3/demo.rpm"' feed/updates.json
    expect 0 jq -e '.format == 1 and .expires > .generated and .sequence > 0' feed/updates.json

    # No key, a pre-release: nothing made, no failure
    XSUITE_UPDATE_KEY="" expect 0 bash "$scripts/update-feed.sh" demo v1.2.3 owner/demo assets NOTES.md none
    XSUITE_UPDATE_KEY="$(cat key.pem)" expect 0 bash "$scripts/update-feed.sh" demo v1.2.3-pre owner/demo assets NOTES.md none
    expect 1 test -e none/updates.json

    # Not the key of the applications
    openssl genpkey -algorithm ed25519 -out other.pem 2> /dev/null
    XSUITE_UPDATE_KEY="$(cat other.pem)" expect 1 bash "$scripts/update-feed.sh" demo v1.2.3 owner/demo assets NOTES.md wrong
    expect 1 test -e wrong/updates.json
    unset XSUITE_UPDATE_PUBLIC_KEY
else
    echo "skipped: update-feed.sh (no jq or no Ed25519)"
fi

# sign-rpms.sh, against stand-ins of gpg and rpm: a signed package is a file that says so
mkdir -p stubs rpms empty
printf '#!/bin/bash\n[[ " $* " == *" --import "* ]] && cat > /dev/null\n[[ " $* " == *" --export "* ]] && echo KEY\nexit 0\n' > stubs/gpg
printf '#!/bin/bash\nexit 0\n' > stubs/rpm
printf '#!/bin/bash\ngrep -q SIGNED "${@: -1}"\n' > stubs/rpmkeys
cat > stubs/rpmsign << 'EOF'
#!/bin/bash
echo "$*" >> "$STUB_LOG"
[[ -n "${STUB_SIGNS_NOTHING:-}" ]] && exit 0
seen=0
for argument in "$@"; do
    [[ "$seen" -eq 1 ]] && echo SIGNED >> "$argument"
    [[ "$argument" == --addsign ]] && seen=1
done
exit 0
EOF
chmod +x stubs/*
export STUB_LOG="$work/rpmsign.log"
: > "$STUB_LOG"

sign() { # <private key> <key id> <passphrase> <folder>...
    local key="$1" id="$2" pass="$3"
    shift 3
    PATH="$work/stubs:$PATH" GPG_PRIVATE_KEY="$key" GPG_KEY_ID="$id" GPG_PASSPHRASE="$pass" \
        GITHUB_OUTPUT="$work/outputs" bash "$scripts/sign-rpms.sh" "$@"
}

printf 'package\n' > 'rpms/demo package.rpm'
expect 0 sign "" "" "" rpms
expect 0 grep -qx 'signed=false' outputs
expect 1 grep -q SIGNED 'rpms/demo package.rpm'
expect 1 sign a2V5 "" secret-word rpms
expect 1 sign "" ID secret-word rpms
expect 1 sign a2V5 ID secret-word missing
STUB_SIGNS_NOTHING=1 expect 1 sign a2V5 ID secret-word rpms # a signer that fails in silence
: > outputs
expect 0 sign a2V5 ID secret-word rpms empty
expect 0 grep -qx 'signed=true' outputs
expect 0 grep -qx SIGNED 'rpms/demo package.rpm'
expect 1 grep -q secret-word "$STUB_LOG" # the passphrase goes by a file
: > "$STUB_LOG"
expect 0 sign a2V5 ID secret-word rpms # already signed: left as it is
expect 1 test -s "$STUB_LOG"

# bundle-windows.sh, against stand-ins of the sysroot, objdump and rpm: a binary says what it imports
if command -v zip > /dev/null && command -v unzip > /dev/null; then
    plugins="$work/sysroot/lib/qt6/plugins"
    mkdir -p tools sysroot/bin "$plugins/platforms" "$plugins/iconengines" built
    printf '#!/bin/bash\nsed -n "s/^IMPORT /\\tDLL Name: /p" "${@: -1}"\n' > tools/objdump
    printf '#!/bin/bash\nexit 0\n' > tools/strip
    cat > tools/rpm << 'EOF'
#!/bin/bash
case "$1" in
    -qf) name="$(basename "${@: -1}" .dll)"; echo "mingw64-${name,,}" ;;
    -qL) [[ "$2" == mingw64-libdemo ]] && echo "$STUB_LICENCE" ;;
    -q) echo "${@: -1} 1.0: MIT (https://example.org)" ;;
esac
exit 0
EOF
    chmod +x tools/*
    printf 'the licence\n' > LICENCE
    export STUB_LICENCE="$work/LICENCE"
    : > sysroot/lib/libkernel32.a
    printf 'IMPORT libdeep.dll\nIMPORT KERNEL32.dll\n' > sysroot/bin/libdemo.dll
    printf 'IMPORT KERNEL32.dll\n' > sysroot/bin/libdeep.dll
    : > sysroot/bin/Qt6Gui.dll
    : > sysroot/bin/Qt6Svg.dll
    : > "$plugins/platforms/qwindows.dll"
    printf 'IMPORT Qt6Svg.dll\n' > "$plugins/iconengines/qsvgicon.dll"

    bundled() { # <arguments of bundle-windows.sh>
        PATH="$work/tools:$PATH" MINGW_SYSROOT="$work/sysroot" OBJDUMP="$work/tools/objdump" \
            STRIP="$work/tools/strip" bash "$scripts/bundle-windows.sh" "$@"
    }

    # A program without Qt, the case of an import differs from the one of its file
    printf 'IMPORT LIBDEMO.dll\nIMPORT KERNEL32.dll\nIMPORT api-ms-win-crt-runtime-l1-1-0.dll\n' > cli.exe
    expect 0 bundled cli.exe dist/cli-windows-x64.zip
    unzip -Z1 dist/cli-windows-x64.zip > content
    for file in cli.exe libdemo.dll libdeep.dll licenses/mingw64-libdemo/LICENCE licenses/mingw64-libdeep/NOTICE.txt \
        licenses/THIRD_PARTY.txt; do
        expect 0 grep -qxF -- "cli-windows-x64/$file" content
    done
    expect 1 grep -q -e platforms -e qt.conf content

    # A Qt program: its plugins, and what they import
    printf 'IMPORT Qt6Gui.dll\n' > gui.exe
    expect 0 bundled gui.exe dist/gui-windows-x64.zip
    unzip -Z1 dist/gui-windows-x64.zip > content
    for file in qt.conf platforms/qwindows.dll iconengines/qsvgicon.dll Qt6Svg.dll; do
        expect 0 grep -qxF -- "gui-windows-x64/$file" content
    done

    # Neither in the sysroot nor of Windows: an error which names it, unless its folder is given
    printf 'IMPORT vcruntime140.dll\nIMPORT libown.dll\n' > own.exe
    expect 1 bundled own.exe dist/own-windows-x64.zip
    cp output refused
    expect 0 grep -q 'libown.dll, imported by own.exe' refused
    expect 0 grep -q 'vcruntime140.dll' refused
    expect 1 test -e dist/own-windows-x64.zip
    : > built/libown.dll
    : > built/vcruntime140.dll
    BUNDLE_DLL_PATH="$work/built" expect 0 bundled own.exe dist/own-windows-x64.zip
else
    echo "skipped: bundle-windows.sh (no zip)"
fi

# make-setup.sh, against a stand-in of makensis which keeps the settings it is given
mkdir -p tools bundle/sub
cat > tools/makensis << 'EOF'
#!/bin/bash
for argument in "$@"; do
    [[ "$argument" == -DCONFIG=* ]] && cp "${argument#-DCONFIG=}" "$STUB_CONFIG"
done
: > "$(sed -n 's/^!define OUTFILE "\(.*\)"$/\1/p' "$STUB_CONFIG")"
EOF
chmod +x tools/makensis
export STUB_CONFIG="$work/config.nsh"
: > bundle/demo.exe
: > bundle/sub/helper.dll
printf '# the program\nname demo\nshortcut demo|--gui\nshortcut demo host|host --gui\nautostart --gui\n' > setup.conf
printf 'firewall TCP:4000\npath\npublisher A $name\nuninstall agent --remove\n' >> setup.conf

MAKENSIS="$work/tools/makensis" GITHUB_OUTPUT="$work/setup-outputs" \
    expect 0 bash "$scripts/make-setup.sh" --config setup.conf bundle
expect 0 test -f demo-windows-x64-setup.exe
for line in '!define VERSION "1.2.3"' '!define VERSION_4 "1.2.3.0"' '!define PUBLISHER "A $$name"' \
    '!define ADD_PATH' '!define APP_RUN "demo"' '!define HAS_FIREWALL' '!define APP_AUTOSTART' \
    'CreateShortcut "$SMPROGRAMS\demo\demo host.lnk" "$INSTDIR\demo.exe" "host --gui"' \
    'program="$INSTDIR\demo.exe" protocol=TCP localport=4000' 'Delete "$INSTDIR\sub\helper.dll"' \
    'nsExec::ExecToLog /TIMEOUT=60000 `"$INSTDIR\demo.exe" agent --remove`' \
    'RMDir "$INSTDIR\sub"' 'Push "demo.exe"' '!define APP_EXE "$INSTDIR\demo.exe"'; do
    expect 0 grep -qF -- "$line" config.nsh
done
for line in exe=demo.exe path=true setup=demo-windows-x64-setup.exe; do
    expect 0 grep -qxF -- "$line" setup-outputs
done

MAKENSIS="$work/tools/makensis" expect 1 bash "$scripts/make-setup.sh" bundle # no name
MAKENSIS="$work/tools/makensis" expect 1 bash "$scripts/make-setup.sh" --name demo --exe other.exe bundle
MAKENSIS="$work/tools/makensis" expect 1 bash "$scripts/make-setup.sh" --name demo --firewall TCP bundle
MAKENSIS="$work/tools/makensis" expect 1 bash "$scripts/make-setup.sh" --name demo --shortcut 'a/b' bundle
MAKENSIS="$work/tools/makensis" expect 1 bash "$scripts/make-setup.sh" --name demo --unknown value bundle

# The template never removes a folder with what it holds, never stops a program and reads the 64-bit registry
expect 1 grep -E '^[^;]*(RMDir /r|InstallDirRegKey|taskkill)' "$scripts/../windows/setup.nsi"
expect 1 grep -E '^[^;]*RMDir /r' config.nsh
for line in '/S /UPDATE _?=$INSTDIR' 'SetRegView 64' 'SetErrorLevel 2' 'ReadRegStr $0 HKLM "${APP_KEY}" "ListUninstall"'; do
    expect 0 grep -qF -- "$line" "$scripts/../windows/setup.nsi"
done

# smoke-windows.sh, against stand-ins of wine: no prefix is left, only its own server is stopped
if command -v zip > /dev/null && command -v unzip > /dev/null; then
    mkdir -p tools smoked/demo-windows-x64
    printf '#!/bin/bash\n[[ "$1" == wineboot ]] && mkdir -p "$WINEPREFIX"\necho "$*" >> "$STUB_WINE_LOG"\n' > tools/wine
    printf '[[ "$*" != *broken* ]]\n' >> tools/wine
    printf '#!/bin/bash\necho "$WINEPREFIX $*" >> "$STUB_SERVER_LOG"\n' > tools/wineserver
    chmod +x tools/wine tools/wineserver
    export STUB_WINE_LOG="$work/wine.log" STUB_SERVER_LOG="$work/server.log"
    : > smoked/demo-windows-x64/demo.exe
    (cd smoked && zip -qr ../demo-windows-x64.zip demo-windows-x64)

    smoke() { # <arguments of smoke-windows.sh>
        WINE="$work/tools/wine" WINESERVER="$work/tools/wineserver" SMOKE_DIR="$work/prefixes" \
            bash "$scripts/smoke-windows.sh" "$@"
    }
    expect 0 smoke --run 'status --all' demo-windows-x64.zip -- bash -c 'test -f "$SMOKE_EXE"'
    for argument in --version --help 'status --all'; do
        expect 0 grep -qF -- "demo.exe $argument" wine.log
    done
    expect 0 grep -q "^$work/prefixes/.*/prefix -k\$" server.log
    expect 1 smoke --run broken demo-windows-x64.zip
    expect 1 smoke demo-windows-x64.zip -- false
    expect 0 test -z "$(command ls -A prefixes)"
else
    echo "skipped: smoke-windows.sh (no zip)"
fi

# The real cross compiler, when there with its sysroot, zip and rpm; wine only with X_TEST_WINE=1
if command -v x86_64-w64-mingw32-g++ > /dev/null && command -v zip > /dev/null && command -v unzip > /dev/null \
    && command -v rpm > /dev/null && [[ -d /usr/x86_64-w64-mingw32/sys-root/mingw/bin ]]; then
    printf '#include <iostream>\nint main(void) {std::cout << "demo";}\n' > main.cpp
    printf 'notes\n' > NOTES
    x86_64-w64-mingw32-g++ main.cpp -o demo.exe
    expect 0 bash "$scripts/bundle-windows.sh" demo.exe dist/demo-windows-x64.zip NOTES
    unzip -Z1 dist/demo-windows-x64.zip > content
    for file in demo.exe NOTES libstdc++-6.dll licenses/THIRD_PARTY.txt; do
        expect 0 grep -qxF -- "demo-windows-x64/$file" content
    done
    expect 1 bash "$scripts/bundle-windows.sh" missing.exe dist/missing.zip
    if [[ "${X_TEST_WINE:-}" == 1 ]]; then
        expect 0 bash "$scripts/smoke-windows.sh" dist/demo-windows-x64.zip
    fi
else
    echo "skipped: bundle-windows.sh with the cross compiler (no compiler, sysroot, zip or rpm)"
fi

[[ "$failures" -eq 0 ]] && echo "CI scripts: ok"
