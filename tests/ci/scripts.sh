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

# bundle-windows.sh, when the cross compiler and zip are there
if command -v x86_64-w64-mingw32-g++ > /dev/null && command -v zip > /dev/null && command -v unzip > /dev/null; then
    printf '#include <iostream>\nint main(void) {std::cout << "demo";}\n' > main.cpp
    printf 'notes\n' > NOTES
    x86_64-w64-mingw32-g++ main.cpp -o demo.exe
    expect 0 bash "$scripts/bundle-windows.sh" demo.exe dist/demo-windows-x64.zip NOTES
    unzip -Z1 dist/demo-windows-x64.zip > content
    for file in demo.exe NOTES libstdc++-6.dll; do
        expect 0 grep -qxF -- "demo-windows-x64/$file" content
    done
    expect 1 bash "$scripts/bundle-windows.sh" missing.exe dist/missing.zip
else
    echo "skipped: bundle-windows.sh (no cross compiler or zip)"
fi

[[ "$failures" -eq 0 ]] && echo "CI scripts: ok"
