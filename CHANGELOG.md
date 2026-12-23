# Changelog
All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

| Scope | Content |
| ----- | ------- |
| `In Progress` | Work that hasn't been completed yet (typically listed under [pre-release]) |
| `Added`       | New features, files, or sections introduced in this release |
| `Removed`     | Existing features, files, or sections that have been deleted |
| `Changed`     | Existing features or sections that were modified (behavior, structure, or content) |
| `Fixed`       | Bugs or issues that have been resolved |

---

## v0.2.0 - 2026-12-23

### Added
- `x::app::Job`: a long work with its progress, cancelled and resumed from its checkpoint; `x::testkit::JobProbe`
- `x::app` privilege: one shown action run with `sudo -A`, `pkexec`, `sudo` or UAC; `x::testkit::FakeElevation`
- CI: `bundle-windows.sh` (zip of a program with its DLLs, `windows-bundle` input of the packages workflow),
  `install.ps1` (install and removal on Windows), tests of the CI scripts

### Changed
- Every section lists its sources, tests and dependencies in its own folder (`section.cmake`, `tests.cmake`); a
  section whose dependency is missing is not built (`-DX_WITH_<SECTION>`); one test binary per section

## v0.6.0 - 2026-12-23

### Added
- `x::desktop`: list, activate, place and close windows (Sway, Hyprland, KWin, GNOME Shell extension, X11, Windows;
  macOS list only); keyboard and mouse injection (uinput, XTest, SendInput, CGEvent) with one key table and the
  keyboard layouts; clipboard (X11, wl-clipboard, Windows, macOS) with text watch and content reading
- `x::testkit_desktop`: fake windows, injector, clipboard and compositor
- `android/shell`: Android application reused by the programs of the suite (pinned WebView, QR code, signed self
  update), built without Gradle from an `app.conf`, shipped in `share/libx/android/shell`
- `x::app`: `process/Command` (a program run without shell), `environment.hpp`, `system.hpp`, `text.hpp` (UTF-8,
  lower case), macOS folders and autostart
- CI: every release publishes the signed update feed (`updates.json`, `updates.json.sig`) of the suite
- Packages `libx-ui-dev` and `libx-testkit-ui-dev` (Qt)

### Changed
- The installed configuration gives `x_web_pack()` to applications when `x::web` is there
- `THIRD_PARTY_NOTICES.md` is installed with every package

## v0.5.0 - 2026-12-23

### Added
- `x::suite`: `xsuite.toml` manifest and status of each application (version, running, service); signed update check
  (Ed25519 feed verified before it is read, expiry and sequence, so an old feed replayed is refused; asset streamed to
  disk and kept only when its size and SHA-256 match; nothing installed)
- `x::testkit_suite`: signed release feed served from memory

## v0.4.0 - 2026-12-23

### Added
- `design/` and `x::design`: colors (light and dark), sizes, shortcuts and texts (English, French) in one source,
  generated for C++, CSS and JavaScript
- `x::ui`: Qt theme that follows the system, icons, common widgets, keyboard handling, settings form, pairing view,
  system tray and terminal widget
- `x::web` and `web/`: web files embedded (gzip, ETag) or served from a folder, `x_web_pack()`, theme and plain
  JavaScript components
- `x::testkit_ui`: driver of a Qt window; `x::testkit_web`: driver of a web page in Firefox, with a fake browser

## v0.3.0 - 2026-12-23

### Added
- `x::term`: pseudo terminals (Linux, Windows ConPTY), detached sessions, screen model (VT) and terminal interfaces
  (keys, mouse, paste, widgets, themes), terminal restored on SIGINT / SIGTERM / SIGHUP
- `x::testkit_term`: fake pseudo terminal, fake terminal and driver of a terminal application

## v0.2.0 - 2026-12-23

### Added
- `x::security`: OpenSSL wrappers, secret store, self-signed identity, post-quantum TLS 1.3 over memory, certificate
  pinning, one-time pairing code, device registry, known hosts, QR code, detached signatures
- `x::net`: sockets, event loop, HTTP(S) and websocket server and client, web access control, LAN discovery and
  exposure (UPnP, Tailscale, bore, cloudflared, ngrok, manual)
- `x::mcp`: MCP server over stdio or HTTP, tool registry and permission levels
- `x::testkit_security`: handshake, leaked secrets, private files and old TLS checks; `x::testkit_net`: loopback
  exchanges, fake programs, open ports

## v0.1.0 - 2026-12-23

### Added
- `x::app`: folders of an application (XDG, Windows), atomic private files; JSON / TOML settings by dotted keys
  (comments of TOML kept, invalid file never overwritten) with a typed schema and a `QString` adapter; audit log
  (JSON lines per day) and rotated text log; common command line options and bash / zsh / fish completions; systemd
  user service, autostart, single instance lock; doctor report
- `x::testkit`: sandbox of the folders of a test, fuzzing of the parsers
- CI: reusable workflows (decide, lint, unit tests, packages, release, docs) and their scripts
- CMake: `find_package(libx COMPONENTS ...)`, packaging modules (`XPackaging`, `XBuildTypes`), MinGW toolchain
- Packages `libx`, `libx-dev`, `libx-op` / `-db` / `-as` and `mingw64-libx*`; `setup.sh`
- Documentation: idea, architecture and roadmap (`docs/dev/`), technical page (`docs/index.html`)
