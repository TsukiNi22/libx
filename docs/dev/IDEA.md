# libx: idea

Status: idea validated on 2026-12-23. Production starts now, before the other new projects.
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

Existing apps are xdesk, xmouse, xnote, xcluster and xstyle. The last column is a first reading of their code;
the rework session confirms it.

| Section | Content | First source | Drop their copy |
| ------- | ------- | ------------ | --------------- |
| `security` | TLS 1.3 post-quantum, certificates, pairing code, device registry, QR, secret store | xdesk, xmouse | xdesk, xmouse, xnote |
| `net` | HTTP / WebSocket server, LAN discovery, exposure (UPnP, Tailscale, tunnels), relay | xdesk, xmouse | xdesk, xmouse, xnote, xcluster |
| `term` | PTY (Unix, ConPTY), VT screen, TUI widgets, themes, keys and mouse | xdesk, xnote | xdesk, xnote, xcluster, xmouse |
| `ui` | Qt theme (auto / light / dark), widgets, tray, tooltips | xdesk, xmouse | xdesk, xmouse, xcluster |
| `web` | Embedded assets, CSS theme, components, EN / FR strings | xnote, xdesk | xnote, xdesk, xmouse, xcluster |
| `apk` | Android shell: webview, camera and QR hooks, self-update | existing APKs | xdesk, xmouse, xcluster |
| `desktop` | Windows list and placement, input injection, keymaps, clipboard | xmouse, xdesk | xmouse, xdesk |
| `app` | Paths, TOML settings, audit log, service and autostart, single instance, CLI conventions | all | all five |
| `suite` | App manifest `xsuite.toml`, status report, update check, signature check | new | all five (add manifest) |
| `ci` | Reusable workflows, CPack and MinGW CMake modules, install scripts | existing repos | all five |
| `testkit` | Test support and the tools to try a running app: sandbox, fakes, drivers, security checks | tests of the apps | all five |
| `mcp` | JSON-RPC server, tool registry, permission levels | xcluster, xnote | xcluster, xnote |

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

## Extras (all validated, round 3)

| Extra | Content | Where | When |
| ----- | ------- | ----- | ---- |
| `testkit` | tools an agent or a test uses to try an app by itself: sandbox, fuzz, fake network, fake PTY, end-to-end harness, driver of a real instance (screen read and keys, Qt, web), security checks (parsers, pairing, permissions, TLS, open ports) | `testkit` | grows with each milestone, from what the tests need |
| `mcp` | JSON-RPC server, tool registry, permission levels | `mcp` | M2 (needs `security` and `net`) |
| `doctor` | common `--doctor` report of dependencies and backends | `app` | M1 |
| Command line | one convention (`--tty`, `--gui`, `--web`, `--json`, completions); existing options keep working | `app` | M1 |
| Job runner | progress, cancel, resume | `app` | first consumer; its API is foreseen in M1 |
| Shared design | one source of colours, spacing, type and light / dark modes for Qt, web and HTML docs; common components (buttons, forms, popups, tables, toasts, settings page, pairing page) | `design`, `ui`, `web` | survey now, code in M4 |

`testkit` takes the common part of what the apps' own test harnesses already do: no second framework.

## Platforms

| Platform | First version | Later |
| -------- | :-----------: | :---: |
| Linux | yes | |
| Windows (MinGW cross build, CI) | compiles from the start | tested |
| Android | through `apk` | |
| macOS | not a target | maybe |

## Architecture
See [ARCHITECTURE](ARCHITECTURE.md).

## Rules
- libutils first: nothing libutils already offers (arguments, logging, IPC, threads, containers...).
- Extraction keeps behaviour and wire protocols: tests written on the app before the move.
- A section ships when one application uses it; forecasts shape the API, not the amount of code.
- libx is applied to every existing app, by their rework session.
- A section ready in time enters the current rework; else the app moves right after it.

## Security
The library is in every app: a flaw spreads everywhere. Small audited surface, sanitizer builds, fuzzing of every
parser (protocol, pairing code, manifest), no custom cryptography (OpenSSL only).

## Risks and limits

| Risk | Answer |
| ---- | ------ |
| "Everything library", endless before any app ships | milestones tied to a first consumer |
| Conflicts with the ongoing rework of the existing repositories | only the rework session edits them |
| One version change breaks all apps | semantic versions, same major only, CI building the consumers |
| Two apps with close but different behaviour | options, or keep the code in the app |

## Decisions

| Round | Decision |
| ----- | -------- |
| 1 | Common library `libx`, same working system as libutils, no duplicate of it |
| 2 | Production starts now, in a dedicated session |
| 2 | All ten sections kept |
| after 2 | libx is applied to all existing apps, after each release, by their rework session |
| 3 | All six extras kept; `testkit` also serves agents trying an app; design tokens and components shared by Qt, web and docs |

## Open points
- Which sections are ready before the current rework of the existing apps ends.
- Name: `libx` also exists on PyPI (unrelated JavaScript / Python space, no Linux package found).
