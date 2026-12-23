# libx: idea

Status: idea validated on 2026-12-23. Production first, before the other new projects.
`(assumed)` = decided by the writer, not yet confirmed.

## Goal
One C++20 library for everything the xsuite applications repeat: network security, interfaces, platform code,
delivery. Used beside libutils, never duplicating it. Same working system as libutils (sections, generated exception
codes, `op` / `db` / `as` packages, semantic versions, docs, releases).

Success: a new xsuite app starts with pairing, TLS, themes, packaging and CI already there; a security fix is made once.

## Users
The xsuite applications and their developers. Not a general-purpose public library: no API promise to third parties
before `v1.0.0` `(assumed)`.

## Why it is needed (measured)
xdesk and xmouse carry twin files. Share of lines found identical after renaming the app (rough count, 2026-12-23):

| File | Common lines |
| ---- | ------------ |
| `Certificate` | ~75 % |
| `Clipboard`, `WebSocket` | ~70 % |
| `Server`, `Exposure`, `AuditLog`, `Crypto` | ~50-70 % |
| `UInputInjector`, `XTestInjector`, `XkbLayout` | ~50-60 % |

## Sections
Each section is its own CMake target and package component, so an app pulls only what it links (no Qt for a TTY
build).

| Section | Content | First source |
| ------- | ------- | ------------ |
| `security` | TLS 1.3 post-quantum, certificates, pairing code, device registry, QR, secret store | xdesk, xmouse |
| `net` | HTTP / WebSocket server, LAN discovery, exposure (UPnP, Tailscale, tunnels), relay | xdesk, xmouse |
| `term` | PTY (Unix, ConPTY), VT screen, TUI widgets, themes, keys and mouse | xdesk, xnote |
| `ui` | Qt theme (auto / light / dark), widgets, tray, tooltips | xdesk, xmouse |
| `web` | Embedded assets, CSS theme, components, EN / FR strings | xnote, xdesk |
| `apk` | Android shell: webview, camera and QR hooks, self-update | existing APKs |
| `desktop` | Windows list and placement, input injection, keymaps, clipboard | xmouse, xdesk |
| `app` | Paths, TOML settings, audit log, service and autostart, single instance, CLI conventions | all |
| `suite` | App manifest `xsuite.toml`, status report, update check, signature check | new |
| `ci` | Reusable workflows, CPack and MinGW CMake modules, install scripts | existing repos |

## Forecast per application
What each app is expected to need, so the library is designed for it from the start.

| App | security | net | term | ui | web | apk | desktop | app | suite |
| --- | :------: | :-: | :--: | :-: | :-: | :-: | :-----: | :-: | :---: |
| xtty | yes | yes | yes | yes | yes | yes | clipboard | yes | yes |
| xmesh | tunnel | yes | - | yes | yes | yes | - | yes | yes |
| xdraft | MCP token | local | TUI | yes | yes | yes | - | yes | yes |
| xscene | - | local | PTY | yes | later | - | yes | yes | yes |
| xdump | - | - | TUI | yes | later | - | - | yes | yes |
| xsuite | signatures | local | TUI | yes | yes | yes | - | yes | yes |
| xdesk, xmouse | yes | yes | yes | yes | yes | yes | yes | yes | yes |
| xcluster, xnote, xstyle | partly | partly | TUI | partly | partly | partly | - | yes | yes |

Needs known now, to design early:

| Need | Asked by | Where |
| ---- | -------- | ----- |
| Durable PTY sessions with attach / detach | xtty, xscene | `term` |
| Secure job transfer to a paired machine | xmesh | `security` + `net` |
| MCP server with per-project permissions | xdraft, xnote, xcluster | `app` (or `mcp`, see extras) |
| Privileged helper (sudo / pkexec / UAC), one action shown at a time | xdump, xsuite | `app` |
| Window placement backends (GNOME, KDE, Hyprland, Sway, X11, Windows) | xscene, xmouse | `desktop` |
| Parity between a Qt view and a web view | xdraft | `ui` + `web` design tokens |

## Extra ideas (proposed, not validated)

| Idea | Value | Cost |
| ---- | ----- | ---- |
| `mcp`: JSON-RPC server, tool registry, permission levels (recommended) | 3 apps need it | M |
| `testkit`: fake network, fake PTY, end-to-end harness (recommended) | safer extractions | M |
| `doctor`: common `--doctor` report of dependencies and backends | less support | S |
| Shared HTML documentation assets | one doc look, less copy | S |
| Job runner with progress, cancel and resume | xmesh, xdump, xsuite | M |
| Single CLI convention (`--tty`, `--gui`, `--web`, completions) | consistency | S |

## Platforms

| Platform | First version | Later |
| -------- | :-----------: | :---: |
| Linux | yes | |
| Windows (MinGW cross build, CI) | compiles from the start | tested |
| Android | through `apk` | |
| macOS | not a target | maybe |

## Architecture
```text
libx/
  include/x/<section>/<module>/...   public headers, one folder level per concept
  src/x/<section>/<module>/...       same tree
  src/x/<section>/platform/{linux,unix,windows}/
  web/{theme,components,i18n}/
  android/shell/
  cmake/{modules,config}/            shared by the apps too
  tests/<section>/...
```
Namespace `x::<section>` `(assumed)`. `find_package(libx 0.1 COMPONENTS security net)` `(assumed)`. No C API in the
first version `(assumed)`.

## Rules
- libutils first: nothing libutils already offers (arguments, logging, IPC, threads, containers...).
- Extraction keeps behaviour and wire protocols: tests written on the app before the move.
- A section ships when one application uses it; forecasts shape the API, not the amount of code.
- Existing apps move one section at a time, after their current rework, in their own session `(assumed)`.

## Security
The library is in every app: a flaw spreads everywhere. Small audited surface, sanitizer builds, fuzzing of every
parser (protocol, pairing code, manifest), no custom cryptography (OpenSSL only).

## Risks and limits

| Risk | Answer |
| ---- | ------ |
| "Everything library", endless before any app ships | milestones tied to a first consumer |
| Conflicts with the ongoing rework of the existing repositories | read their code, move them only after it |
| One version change breaks all apps | semantic versions, same major only, CI building the consumers |
| Two apps with close but different behaviour | options, or keep the code in the app |

## Decisions

| Round | Decision |
| ----- | -------- |
| 1 | Common library `libx`, same working system as libutils, no duplicate of it |
| 2 | Production starts now, in a dedicated session |
| 2 | All ten sections kept |

## Open points
- Order with the ongoing rework of the existing repositories: which sections wait for it.
- Extra ideas above: which to add.
- Name: `libx` also exists on PyPI (unrelated JavaScript / Python space, no Linux package found).
