# Architecture

The rules below apply to libx, to the new applications and to the existing ones. Goal: clean, small, in folders and
sub-folders, optimised, ergonomic, modular.

## Rules

### Folders
- One folder per domain, sub-folders inside, recursively.
- `include/`, `src/`, `tests/` (and `web/` where it applies) mirror each other.
- No flat folder holding everything; no folder for a single file without a reason.
- One responsibility per file; no giant file.

### Layers
```text
ui (TTY, Qt) · web · apk      thin, no logic
        └──> core             no interface code
              └──> small interfaces <── platform/<os>/
```
- Platform code lives only in `platform/<os>/`.
- Dependencies go one way, without cycles; modules talk through small interfaces.
- `main` only wires the parts together.

### Reuse
- libutils first, then libx, own code last.
- Needed by two applications: it goes into libx, it is never copied.

### Size and speed
- No dead code, no duplicate, no option without a use.
- Tables and shared systems instead of repeated code.
- Clarity and a sound architecture win over line count.
- Hot paths are measured; no needless copy, allocation or redraw.

### Ergonomics
- Same command line, shortcuts, settings, themes and texts in every application.
- Command line: `--tty`, `--gui`, `--web`, `--json`, `--help`, `--version` `(assumed)`.

### Style
- The author's coding style: `xstyle --rtk` reports 0 issue.

## libx tree
`include/x/`, `src/x/` and `tests/` share the same sub-tree.

```text
libx/
├── include/x/ · src/x/ · tests/
│   ├── app/                  base of every program
│   │   ├── paths/            config, data, cache, runtime folders
│   │   ├── settings/         TOML load, check, save
│   │   ├── log/              application and audit log
│   │   ├── cli/              common options and messages
│   │   ├── service/          autostart, single instance
│   │   └── privilege/        one shown action run as root / administrator
│   ├── security/
│   │   ├── crypto/           OpenSSL wrappers, secret store
│   │   ├── tls/              certificates, post-quantum TLS 1.3, pinning
│   │   └── pairing/          one-time code, device registry, QR
│   ├── net/
│   │   ├── http/             server, WebSocket
│   │   ├── discovery/        LAN
│   │   └── exposure/         UPnP, Tailscale, tunnels, relay
│   ├── term/
│   │   ├── pty/              process behind a terminal
│   │   ├── vt/               screen model
│   │   └── tui/              widgets, keys, mouse, themes
│   ├── desktop/
│   │   ├── window/           list, place, close
│   │   ├── input/            injection, keymaps
│   │   ├── clipboard/
│   │   └── platform/         linux/, windows/, macos/
│   ├── ui/                   Qt: theme/, widgets/, tray/
│   ├── web/                  asset embedding and serving
│   └── suite/
│       ├── manifest/         xsuite.toml
│       ├── status/           version, running, service
│       └── update/           check, signature
├── design/                   colours, spacing, shortcuts, texts (EN / FR): read by ui/ and web/
├── web/                      components/, theme/
├── android/shell/            webview, camera, QR, self-update
├── cmake/                    modules/, config/: shared with the apps
└── ci/                       reusable workflows, install and package scripts
```
`platform/<os>/` also exists inside `app/`, `term/` and `security/` when a part differs per system.

## Dependencies between sections

| Section | May use |
| ------- | ------- |
| `app` | libutils |
| `security`, `term`, `desktop` | `app` |
| `net` | `security`, `app` |
| `web` | `net`, `app` |
| `ui` | `app`, `term` (terminal widget) |
| `suite` | `net`, `security`, `app` |

No arrow goes the other way.

## Conventions
- Namespace `x::<section>`; `find_package(libx 0.1 COMPONENTS app security)` `(assumed)`.
- One CMake target and one package component per section.
- No C API in the first version `(assumed)`.
