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

## v0.9.1 - 2026-12-30

0.9.0 was tagged but never published: one package was over GitHub's 100 MB limit.

One key per device and one pairing, shared by every application of the suite. Nothing of the 0.8.0 API is removed or
renamed.

### Added
- web components: `x.progress(label)` bar, and `run` on an action of `x.modal`: the dialog stays open until it
  succeeded, a thrown error is written inside
- `x::term`: completion table of the common commands (`common_commands`, `split_line`, `suggest`, `fill`, `live_values`):
  flags, sub-commands and kind of each argument, destructive ones last and never filled alone, values read on the computer
- `x::app`: which interface a program opens without a flag (`choose_interface`, `process_launch`, the `interface`
  setting): the terminal one from a terminal or without a display, the window from an icon, nothing interactive from a
  script or a service; the other one when it cannot start, said in one line
- `xid` section (`x::xid`, Linux and Windows): one key per device (`Identity`, the certificates of its applications),
  signed lists of devices and rights (`Store`: `<app>:<right>` scopes, revocation, this computer wins, a list received
  believed 7 days), lists swapped at the start of each connection
- `x::xid`: pairing window of a computer (`Window`: code of digits or QR), pairing from a device (`pair`), upgrade of an
  old pairing (`UpgradeDevice`, `UpgradeHost`, `OldPairings`)
- `x::xid`: authenticated connections of an application (`Server`, `connect`, `Connection`: rights asked by name)
- `x::xid`: one browser cookie for the web interfaces of every application, joined only after a yes on the computer
- `x::xid`: rights and labels declared by the applications for the accept window (`Rights`), a device or a browser
  dropped in one application only (`Store::drop` / `dropWeb`, remembered until a new yes: `dropped` / `droppedWeb`)
- `android/xid` (installed in `share/libx`): the Java library of `x::xid` for a phone, its native part built from the
  PAKE of `x::security` with the same Argon2id cost; `XID=1` in `app.conf` adds it to the Android shell
- `android/xid`: `Session.send` / `receive` for the messages of an application, `XidFailure` may be raised by it
- Android shell: a hook may add a button to the connect screen, get the results of its activities, read the pinned
  certificate fingerprint and scan a QR code of its own (`Hook.entry` / `chosen` / `result`, `ShellActivity.pinned` /
  `scan`)
- `x::net`: a TLS connection without a pin (`connect_tls_unpinned`), chain and address of the peer, handshake and accept
  with a time limit, `TlsListener::renew`; `ClientRequest::cancelled` gives a `fetch` up before the answer;
  `TlsStream::address` of a client gives the server it reached (`Socket::peerAddress`)
- CI: `uninstall <arguments>` of `ci/scripts/make-setup.sh`, the program run before it is removed
- `x::app`: a sending told only once the other side wrote it (`Outbox`, `Inbox`, `Backoff`): sent again after a cut,
  written once; `utf8_parts` cuts a text without cutting a character. The same in the web pack (`x.delivery`) and in
  Java (`Delivery` of `android/xid`)
- `x::term`: `Pty::drain` / `queued`, `Paste::cut` and `TextField::cut` when a paste is longer than what is kept
- `x::term`: `IPty::lineMode` / `Session::lineMode`, echo and line mode of the program (Linux): a password prompt
- `x::term`: a running terminal handed to the process started by exec in place of this one (`Pty::release` / `adopt`,
  `Session::release` / `adopt`, Linux): the program goes on, screen and output kept
- Completion table: compilers, languages, developer tools, sessions, clipboard and media commands, and the commands of
  `cmd` and PowerShell on Windows
- `x::ui::Theme::setLanguage`: Qt's own words (OK, Cancel, menu of a field) in the language of the application when
  the translations of Qt are installed; the language switch sets it, the Windows bundle ships them
- `x::security`: `AuthDecision::why` (`AuthRefusal`), the refusal as a value an application translates
- `x::net`: `WebSocket::keepAlive`, pings and the drop of a connection gone silent (off unless called)
- `x::net` / `x::xid`: both directions from one thread (`TlsStream::queue` / `pump`, `Connection::queue` / `pump`)
- `x::security`: pairing with a short code (`PakeClient`, `PakeHost`: SPAKE2+ of RFC 9383 from a vendored part of Botan),
  codes of digits (`CodeKind::Digits`), `HostAuth::tryCode` / `useCode`
- `PairingCode::replace`: a new code which gives no try of a PAKE back
- `x::ui`: `TerminalWidget::onRefused` gives the bytes its session did not take (full or ended), icons `folder`,
  `file`, `plus`, `trash`
- `x::net`: `ServerOptions::login` and `WebSocket::admit`, for a websocket until its login: deadline, number waiting at
  once (in total and from one address) and size of a message

### Changed
- `HostPolicy::codeFailures` is 5 by default: a pairing code tried wrongly five times is replaced, and after five runs
  of a PAKE it is dead until the user asks for another one (`PairingCode::rotate`)
- `ClientAuth::answer` refuses a code of 6 digits: such a code goes through `PakeClient`
- Package sites (`ci/scripts/prune-packages.sh`, one rule for every app): kept are the 5 last major releases, the 3
  last minor ones, the last fix, the last pre-release, the newest of each package and what a kept package requires.
  `x-packages.yml` removes the rest with `prune: true`, else it only lists it
- Packages: no distribution version written by hand. The supported releases are read at each run, packages are proven
  on each of them, and the site holds one copy of each package with the metadata of every Fedora version, old
  addresses kept (`ci/packages`, workflow `Packages - Repository (CD)`, input `debian-floor` of `x-packages.yml`)
- `setup.sh --pre` installs the pre-release channel; a Fedora newer than the repository uses the newest one served
- Android shell: the theme of the application follows the one of the system (pages stayed dark on a light phone)
- Web theme: the button of a file field is styled, a row of the top bar no longer wraps, a bar which wraps grows

### Fixed
- Packages: the DEBs are compressed with `xz`, and a publication with a file the repository cannot hold (100 MB)
  fails at its rehearsal
- Packages: the `libx` DEBs are published again (Debian 13+, Ubuntu 26.04+), with the libutils packages they need
  in the same repository (built on Debian from the unchanged libutils sources); `setup.sh` installs them
- `x::desktop::jpeg`: libturbojpeg on Linux, so that one build serves Debian and Ubuntu (their libjpeg differ);
  `libx-dev` now requires `turbojpeg-devel` / `libturbojpeg0-dev`
- CI: the DEBs are proven by an install and a consumer program on Debian stable, the last Ubuntu LTS and the last
  Ubuntu
- `x::term`: a line longer than 4095 bytes typed or pasted in a terminal arrives whole, input lost is told
- `x::desktop`: an X11 text longer than one request of the server is given piece by piece instead of being lost
- `x::desktop`: the uinput typing says how many characters it cannot type (`IInjector::error`)
- `x::term::ask_yes` ends when the program is asked to stop (`x::app::wait_stop`), Ctrl+C on Windows included
- `x::app::run_command`: a capture no longer waits for a process the program left behind, which keeps the pipe
- `x::mcp`: a message over the size limit is refused with its id, the client no longer waits for an answer
- `x::desktop`: `IInjector::error` speaks of the last call, not of an older one
- `x::ui::TerminalWidget` keeps its font when the theme is applied
- `x::net`: `TlsStream.hpp` includes what it names
- Android shell: the connect and waiting screens follow the theme of the system (they stayed dark on a light one)

---

## v0.8.1 - 2026-12-29

Fixes of the X11 backends, of `setup.sh` and of the shared workflows. No API change.

### Changed
- Packages: no `libx` DEB is published. `apt` refuses the published libutils DEBs `libx` depends on (no
  `Architecture`); the DEBs are still built and installed by the CI. The MinGW DEBs stay, the 0.8.0 ones are
  left in the repository
- `x::desktop`, X11: `IWindows::list()` gives the windows of every workspace, the minimized ones included;
  `IScreen::grabWindow` refuses a window which is not shown

### Fixed
- CI: the Arch install check of a package whose dependencies hold OpenCV failed on a file two packages own
- `x::desktop`, X11: closing an input, capture, clipboard or screen backend no longer crashes (the libraries
  of the X server are never unloaded)
- `x::desktop`, X11: a character the keyboard layout lacks is typed (a free key takes it for the time of the
  injector)
- `setup.sh` failed on every distribution (the name of the system replaced the one of the package); on Arch it
  creates the pacman keyring of a new system; on Debian and Ubuntu it says that only `--windows` installs
- CI: the Arch build of an application with OpenCV installs libutils (`usr/include/utils.h` is also a file of
  `cdparanoia`)
- CI: the DEB and Arch install checks install what the packages depend on, not every libutils package built;
  the package index of the DEB check is valid
- CI: an Arch package with files under `/bin` or `/lib` is refused when it is built
- CI: the compiler cache of the Linux jobs is saved again when a dependency brings a newer libzstd

---

## v0.8.0 - 2026-12-25

What the applications of the suite needed next: what xdesk and xmouse wrote twice, what an agent needs to see and drive
a computer, and Windows installers.

### Added
- CI: `.github/actions/package-source` and `ci/scripts/add-package-source.sh`, the signed repositories of libx and
  libutils (packages and metadata, key pinned here), added by `x-unit-tests` and `x-packages` before the dependencies
- `eyes` section: a hidden browser driven by WebDriver BiDi (Firefox, a random loopback port) or CDP (Chromium, two
  private pipes and no port), payment signs, private masks, replay, routines, text read from pictures (tesseract)
- `x::desktop`: monitors and screen pictures with masks (`IScreen`, `Image`), elements of a window (`IAccessibility`),
  global hotkey, hidden desktop, notifications, audio in and out with voice detection, `IInjector::freeze`,
  `IClipboard::writePicture`
- `x::net`: HTTP(S) client (`fetch`, server-sent events read by `EventReader`), streamed uploads (`routeUpload`),
  event streams of `Server` (`events`, `EventStream`), `TlsStream` / `TlsListener` with a certificate on both sides,
  `LocalStream::peer`, several `Exposure` modes at once, `Ssh` and `Relay` modes, `.local` names
- `x::security`: `Context::web`, span forms of AEAD, SHA-256, HMAC and Argon2id, `fingerprint_words`
- `x::app`: strict memory of a secret (`SecretMode::Strict`: refused rather than left unlocked, not given to a forked
  process), fixed paths of `sudo` and `pkexec` checked to be of root alone (`ElevationOptions::sudo` / `pkexec`)
- `x::app`: processes (list, tree, pause, stop), `Command` with a folder, an environment, limits, a killed tree and
  two private pipes to the program (`CommandOptions::channel`, `send`, `receive`),
  `Machine` (CPU, memory, disks, GPU, battery), `FileWatch`, `LockWatch`, `Secret`, `run_privileged` with a password,
  `trim` / `split` / `join`, `shell_quote`, `has_display`, `run_main`, `utc_time`, `device_name`, UTF-8 console
- `x::term::ask_yes`: a y / N question with a time limit; `x::app::is_reserved_name` (device names of Windows);
  `x::suite::installed_app`: version and folder of an application installed by its `setup.exe`
- `x::ui`: overlay of the agent cursors with its pill, `hide_from_capture`, more icons and `find_icon`
- `x::mcp`: `AppCommands` (commands of an application as MCP tools), `LocalService` / `running_apps` over a local socket
- CMake: `x_windows_resources`, `x_exception_header`, `x_setup_script`
- CI: Windows `setup.exe` (NSIS) with its smoke test, inputs `windows-setup`, `windows-smoke`, `windows-gui` of
  `x-packages.yml`
- CI of libx: a push to `main` also runs the sanitizers, optimized, Android shell and package install checks; only a
  tag publishes packages
- CI: install proof of every Linux format in a clean container of its distribution, inputs `debian`,
  `debian-dependencies`, `debian-image`, `arch`, `arch-dependencies`, `meta-packages`, `install-check` of
  `x-packages.yml`; CMake: `X_PACKAGE_FORMATS`, `META` of `x_package`

### Changed
- CI: each package format is built in its own distribution (RPM on Fedora, DEB on Debian 13 trixie, Arch packages on
  Arch Linux), its dependencies computed there; `compiled-packages` still holds all the Linux packages
- The packages and `find_package(libx)` require libutils 5.3.0 or newer (the `-pre` packages for now): the libraries
  do not link with an older one. Arch packages depend on the `-pre` ones
- `desktop` needs libpng, and uses libjpeg when it is there; screen pictures of GNOME need the PipeWire headers at build
- The manifest of `x_windows_resources` declares per monitor DPI awareness
- The Windows installer never removes a folder: it refuses a non empty folder of something else, uninstalls the files of
  its list and runs a former uninstaller only when it is known to work that way
- `run_attached` and `Command` start the `.cmd` and `.bat` files found in the PATH on Windows

### Fixed
- CI: `install.ps1 -Uninstall` removed the whole prefix, files it had not installed included. It now removes only the
  files listed at install (`<name>-files.txt`), names what stays, and deletes nothing from a folder without that list
- Packaging: the Arch package of a project without install components held no file (now an error unless the package
  is declared `META`); the DEB packages, built on Fedora, asked for libraries Debian does not have
- Packaging: a DEB meta package (`libx`, `libx-<section>-dev`) held no file, so `dpkg` dropped it as soon as it unpacked
  another one; it now holds a note
- `x::net`: a program started while a connection was accepted could inherit it: every socket is closed to the programs
  started from its creation
- Exception header generator and clipboard text on Windows, pairing codes typed with blanks, tables too low in `x::ui`

---

## v0.7.0 - 2026-12-24

What the applications of the suite needed. Nothing of the 0.6.0 API is removed or renamed.

### Added
- `x::app`: `start_detached` and `run_attached` (a program left running, or run on the terminal of the caller),
  `catch_stop` / `wait_stop` / `request_stop` (SIGINT, SIGTERM, SIGHUP unless ignored), `open_url`, `notify`,
  `parse_toml`, `Worker` and `Backlog`, `Service::failed`, `Elevation::SudoNoPrompt` (`sudo -n`, never a password,
  no fallback)
- `x::app`: a systemd user `Timer` for `Service`: calendar times, after the start of the session, then every period
- `x::desktop`: workspace of a window, `moveToWorkspace`, `focused`, capture of the keys of the session (`ICapture`,
  X11, Windows, Linux input devices)
- `x::term`: `RawConsole` and `read_secret`; `KeyParser` drops the answers of the terminal (`expectPosition`)
- `x::security`: incremental `Sha256`; `HostPolicy::codeFailures` replaces a pairing code tried too often
- `x::net`: `LocalListener` / `connect_local`, asynchronous routes (`routeAsync`), files sent in pieces
  (`Response::fromFile`), `Access::openSession`, `serve_until_signal`
- `x::ui`: `TerminalWidget` `onTyped` (before the bytes are written), `reveal` and `setOverlay`
- `x::suite`: `fetch_signed`, `read_release`, headers of `CurlOptions`, `is_line` / `is_file_name`,
  `ServiceState::Failed`
- `x::testkit_desktop`: the fake windows have workspaces and a focus
- Android shell: `Shell.openPinned` for native code, `AARS` (`.aar` libraries), `ACTIVITY`, public `Ui`
- CI: the RPM are signed before the release and gh-pages take them (`sign` job, `sign-rpms.sh`)

### Changed
- Android shell: the pairing code of a link is no longer put in the URL of the page, it gets `window.xPairingCode`
  and the event `x-pairing-code`
- CI: `install.ps1` unpacks a downloaded zip only when its SHA-256 is the one of `-Sha256` or of `SHA256SUMS`
- A service that gave up is `failed` in the status of an application, no longer `stopped`

### Fixed
- `x::net` discovery: the control characters of an announced name are stripped

## v0.6.0 - 2026-12-23

### Added
- `x::app::Job`: a long work with its progress, cancelled and resumed from its checkpoint; `x::testkit::JobProbe`
- `x::app` privilege: one shown action run with `sudo -A`, `pkexec`, `sudo` or UAC; `x::testkit::FakeElevation`
- CI: `bundle-windows.sh` (zip of a program with its DLLs, `windows-bundle` input of the packages workflow),
  `install.ps1` (install and removal on Windows), tests of the CI scripts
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
- `x::suite`: `xsuite.toml` manifest and status of each application (version, running, service); signed update check
  (Ed25519 feed verified before it is read, expiry and sequence, so an old feed replayed is refused; asset streamed to
  disk and kept only when its size and SHA-256 match; nothing installed)
- `x::testkit_suite`: signed release feed served from memory
- `design/` and `x::design`: colors (light and dark), sizes, shortcuts and texts (English, French) in one source,
  generated for C++, CSS and JavaScript
- `x::ui`: Qt theme that follows the system, icons, common widgets, keyboard handling, settings form, pairing view,
  system tray and terminal widget
- `x::web` and `web/`: web files embedded (gzip, ETag) or served from a folder, `x_web_pack()`, theme and plain
  JavaScript components
- `x::testkit_ui`: driver of a Qt window; `x::testkit_web`: driver of a web page in Firefox, with a fake browser
- `x::term`: pseudo terminals (Linux, Windows ConPTY), detached sessions, screen model (VT) and terminal interfaces
  (keys, mouse, paste, widgets, themes), terminal restored on SIGINT / SIGTERM / SIGHUP
- `x::testkit_term`: fake pseudo terminal, fake terminal and driver of a terminal application
- `x::security`: OpenSSL wrappers, secret store, self-signed identity, post-quantum TLS 1.3 over memory, certificate
  pinning, one-time pairing code, device registry, known hosts, QR code, detached signatures
- `x::net`: sockets, event loop, HTTP(S) and websocket server and client, web access control, LAN discovery and
  exposure (UPnP, Tailscale, bore, cloudflared, ngrok, manual)
- `x::mcp`: MCP server over stdio or HTTP, tool registry and permission levels
- `x::testkit_security`: handshake, leaked secrets, private files and old TLS checks; `x::testkit_net`: loopback
  exchanges, fake programs, open ports

### Changed
- Every section lists its sources, tests and dependencies in its own folder (`section.cmake`, `tests.cmake`); a
  section whose dependency is missing is not built (`-DX_WITH_<SECTION>`); one test binary per section
- The installed configuration gives `x_web_pack()` to applications when `x::web` is there
- `THIRD_PARTY_NOTICES.md` is installed with every package

### Fixed
- `mingw-w64.cmake`: a second configure of a project using Qt no longer fails in the projects it fetches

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
