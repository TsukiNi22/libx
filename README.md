# libx

Common C++20 library of the xsuite applications, beside [libutils](https://github.com/TsukiNi22/libutils).

Documentation: <https://tsukini22.github.io/libx/docs/> · [CHANGELOG](CHANGELOG.md)

## Features
| Section | Content |
| ------- | ------- |
| `x::app` | paths, settings (JSON / TOML), logs, command line, service and timer, autostart, doctor, processes, machine, file and lock watch, window or terminal interface chosen by itself, sending told only once written |
| `x::security` | crypto, secret store, post-quantum TLS 1.3, pairing, QR code, signatures |
| `x::net` | TCP and local sockets, HTTP(S) and websocket server and client, LAN discovery and exposure |
| `x::xid` | one key per device, one pairing and its rights for every application, browser cookie |
| `x::mcp` | MCP server over stdio or HTTP, tools and permission levels |
| `x::term` | pseudo terminals, screen model, terminal interfaces, completion of common commands |
| `x::design` | colors, sizes, shortcuts and texts (EN / FR) for C++, CSS and JavaScript |
| `x::ui` | Qt theme, widgets, tray, terminal widget |
| `x::web` | web files embedded in a program, theme and JavaScript components, resumed sending (`x.delivery`) |
| `x::suite` | manifest and status of the applications, signed update check |
| `x::desktop` | windows, keyboard capture and injection, mouse, clipboard, screen, accessibility, hidden desktop, notifications, audio |
| `x::eyes` | hidden browser for an agent, payment signs, private masks, replay, routines, OCR |
| `x::testkit*` | sandbox, fuzzing, fakes and drivers of each section |
| `android/shell` | Android application of a program with web pages |
| `android/xid` | the identity of `x::xid` on a phone: Java library and its native part |
| `ci` | reusable GitHub workflows, packaging CMake modules |

[Roadmap](docs/dev/ROADMAP.md) · [known limits](docs/dev/LIMITS.md).

## Dependencies
- libutils 5.3.0 or newer (the `-pre` packages for now) and [nlohmann/json](https://github.com/nlohmann/json) (public headers)
- OpenSSL 3 (`security`, `net`, `xid`, `mcp`, `suite`), libX11 and libXfixes (`desktop`, Linux)
- [Botan](https://botan.randombit.net) 3 (BSD-2): the part `security` needs is inside the sources, nothing to install
- libpng (`desktop`), optional libturbojpeg, or libjpeg (JPEG pictures) and PipeWire headers (screen pictures of GNOME)
- Qt 6.5 (`ui`, its own packages), Python 3 (`web`: `x_web_pack()`)
- To build libx only: [toml++](https://github.com/marzer/tomlplusplus) and GoogleTest

## Packages
| Package | Content |
| ------- | ------- |
| `libx` | headers and optimized libraries |
| `libx-dev` | headers and CMake configuration |
| `libx-op` / `-db` / `-as` | optimized, debug and AddressSanitizer libraries |
| `libx-ui-dev` / `libx-testkit-ui-dev` | Qt, for `x::ui` and `x::testkit_ui` |
| `mingw64-libx*` | the same for Windows, without AddressSanitizer (RPM, DEB) |
| `*-pre` | pre-release channel |

## Quick Setup
Fedora, Arch, Debian 13+ and Ubuntu 26.04+:
```bash
curl -fsSL https://raw.githubusercontent.com/TsukiNi22/libx/main/setup.sh | bash -s -- --install
```

CI of an application (job running as root in a Fedora container): signed repositories of libx and libutils,
key pinned in this repository. The `x-unit-tests` and `x-packages` workflows add them by themselves.
```yaml
- uses: TsukiNi22/libx/.github/actions/package-source@v0.9.1
- run: dnf install -y libx libx-db libx-as
```

From the sources:
```bash
cmake -S . -B build
sudo cmake --build build --target install_release
```

## Usage
```cmake
find_package(utils 5.3.0 CONFIG REQUIRED)
find_package(libx 0.9 CONFIG REQUIRED COMPONENTS app web OPTIONAL_COMPONENTS ui)
target_link_libraries(my_app PRIVATE x::app x::web utils::utils)
x_web_pack(my_app FOLDER web NAME assets) # x::web::app::assets()
```
```cpp
#include <x/app/settings/Document.hpp>
#include <x/app/paths/Paths.hpp>

const x::app::Paths paths("my_app");
x::app::Document settings(paths.config() / "settings.toml");
(void)settings.load();
settings.set("window.width", settings.get("window.width", 800));
settings.save();
```

## Android shell
```bash
/usr/share/libx/android/shell/build_apk.sh path/to/app.conf
```
Keys of `app.conf`: [android/shell](android/shell/README.md). `XID=1` adds the [xid library](android/xid/README.md),
also taken alone from `/usr/share/libx/android/xid`.

## Update feed
Each release publishes `updates.json` and its Ed25519 signature; `x::suite::suite_feed("<app>", state)` gives the
source with the public key of the suite, `fetch_feed` verifies it, `download_asset` checks the file.

## Windows install
`ci/scripts/install.ps1` installs a program from its zip. `-Uninstall` removes the files it installed (listed in
`<name>-files.txt` of the folder), never a whole folder: what else is there stays and is named. A downloaded zip is checked against
`-Sha256`, else against the `SHA256SUMS` of the release: that proves the download, not its publisher, so give `-Sha256`
from a signed document when there is one.

`ci/scripts/make-setup.sh`, or the `windows-setup` input of `x-packages.yml`, builds a `setup.exe` (NSIS) of that zip.
Its uninstaller removes the files it installed, never a whole folder; with `uninstall <arguments>` the program first
undoes what it set up itself (not when an update replaces it).

## Unit tests
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

## Workflows / Release
`CI/CD` runs on each push to `main` and `v*` tag, through the reusable workflows other projects can call
(`.github/workflows/x-*.yml`). With the GPG secrets, the RPM of a release are signed.

| Trigger | Runs |
| ------- | ---- |
| push to `main` | lint, tests (Linux Debug, ASan, sanitizers, optimized, Windows, Android shell), packages built and installed in clean containers (not published), documentation |
| tag `vX.Y.Z-pre` | tests, pre-release packages, GitHub pre-release |
| tag `vX.Y.Z` | tests, stable packages, GitHub release |

Only a tag publishes the packages of libx. For a project calling these workflows, `[build]` in the commit message
publishes the pre-release packages without a tag.

`x-packages.yml` builds each format in its own distribution. Every supported release then installs the package in a
clean container.

| Format | Built on | Build dependencies |
| ------ | -------- | ------------------ |
| RPM | Fedora | `dependencies` |
| DEB | oldest supported Debian (`debian-floor`) | `debian-dependencies` |
| Arch | Arch Linux | `arch-dependencies` |

- Releases are read at each run (`ci/packages/releases.py`), none is written by hand.
- The DEB floor is Debian 13, the first with Qt 6.5.
- A package must hold files, unless listed in `meta-packages`; `<name> --version` must run, or `install-check`.
- `debian-image` and `debian-check-images` replace the computed images.

The package site holds one copy of each package. Each Fedora version has its own signed metadata
(`fedora/<version>/x86_64`); `Packages - Repository (CD)` adds new versions.

The DEB repository of libx also holds the libutils packages it needs, built on Debian from their sources.

## License
[MIT](LICENSE), third party code in [THIRD_PARTY_NOTICES](THIRD_PARTY_NOTICES.md).
