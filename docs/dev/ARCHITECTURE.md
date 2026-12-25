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
│   │   ├── settings/         TOML and JSON load, check, save
│   │   ├── log/              application and audit log
│   │   ├── cli/              common options, completions
│   │   ├── service/          user service, autostart, single instance
│   │   ├── doctor/           report of dependencies and backends
│   │   ├── job/              progress, cancel, resume (with its first consumer)
│   │   ├── privilege/        one shown action run as root / administrator (with its first consumer)
│   │   ├── process/          a program run without shell, its output read
│   │   └── platform/         linux/, windows/, macos/, posix/
│   ├── security/
│   │   ├── crypto/           OpenSSL wrappers, secret store
│   │   ├── tls/              certificates, post-quantum TLS 1.3, pinning
│   │   └── pairing/          one-time code, device registry, QR
│   ├── net/
│   │   ├── http/             server, WebSocket
│   │   ├── socket/           TCP, UDP, local (same account only)
│   │   ├── discovery/        LAN
│   │   └── exposure/         UPnP, Tailscale, tunnels, relay
│   ├── xid/                  one key per device, paired devices and rights shared by the applications
│   ├── term/
│   │   ├── pty/              process behind a terminal
│   │   ├── vt/               screen model
│   │   ├── console           raw mode and hidden input of the own terminal
│   │   └── tui/              widgets, keys, mouse, themes
│   ├── desktop/
│   │   ├── window/           list, place, close
│   │   ├── input/            injection, keymaps
│   │   ├── clipboard/
│   │   ├── screen/           monitors, pictures, masks
│   │   ├── accessibility/    elements of a window
│   │   ├── hidden/           desktop nobody sees
│   │   ├── notifications/    and audio/: PCM in and out, voice
│   │   └── platform/         linux/, windows/, macos/
│   ├── eyes/                 browser driven by protocol, payment guard, masks, replay, routines, OCR
│   ├── ui/                   Qt: theme/, widgets/, tray/
│   ├── web/                  asset embedding and serving
│   ├── suite/
│   │   ├── manifest/         xsuite.toml
│   │   ├── status/           version, running, service
│   │   └── update/           check, signature
│   ├── mcp/                  JSON-RPC server, tool registry, permission levels
│   └── testkit/              sandbox, fuzz, fakes, drivers of a running app, security checks
├── design/                   colours, spacing, shortcuts, texts (EN / FR): read by ui/ and web/
├── web/                      components/, theme/
├── android/shell/            webview, camera, QR, self-update
├── android/xid/              x::xid on a phone: Java library, JNI on the PAKE of x::security
├── cmake/                    modules/, config/: shared with the apps
└── ci/                       reusable workflows, install and package scripts
```
`platform/<os>/` also exists inside `app/`, `term/` and `security/` when a part differs per system.

## Dependencies between sections

| Section | May use |
| ------- | ------- |
| `app` | libutils |
| `design` | `app` |
| `security`, `desktop` | `app` |
| `term` | `app`, `design` |
| `net` | `security`, `app` |
| `xid` | `net`, `security`, `app` |
| `eyes` | `desktop`, `net`, `security`, `app` |
| `web` | `net`, `app`, `design` |
| `ui` | `app`, `term` (terminal widget), `design` |
| `suite` | `app`; `security` inside (not in its headers) |
| `mcp` | `net`, `security`, `app` |
| `testkit` | `app`, and the section it fakes or drives |

No arrow goes the other way. No section uses `testkit`: only tests and tools link it.

## Conventions
- Namespace `x::<section>`; `find_package(libx 0.9 COMPONENTS app testkit)`.
- One CMake target and one `find_package` component per section, declared in the section's own folder
  ([SECTIONS.md](SECTIONS.md)).
- Packages: `libx-op` / `-db` / `-as` hold every section, `libx-dev` the headers and CMake files; a section gets
  a `libx-<section>-dev` package of its requirements only when they are heavy (Qt).
- Errors: `utils::exception::ErrorException` with libutils codes; no external exception header (one per program,
  left to the application).
- No C API in the first version `(assumed)`.
