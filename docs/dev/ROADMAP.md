# libx: roadmap

M0 to M6 are written (`v0.6.0`); the moves of the existing apps are what is left before `v1.0.0`.

Each release is followed by the move of the existing apps to its sections. A move is done when the app builds on
libx, its copy is deleted and its tests still pass. The rework session does the moves: during the current rework when
the section is ready in time, else right after it.

| Milestone | Content | Done when | First consumer | Existing apps that then move |
| --------- | ------- | --------- | -------------- | ---------------------------- |
| M0 | Skeleton, CMake, tests, CI, packages, docs | installs on the 3 distro families, Windows cross build passes | - | - |
| M1 | `app`, `ci`, `testkit` | paths, settings, log, service, command line, `doctor`; reusable workflows; sandbox, fuzz | xtty, xdump | all five |
| M2 | `security`, `net`, `mcp`, `testkit` | pairing and TLS extracted, protocol tests identical; fake network, security checks | xtty, xmesh | xmouse, xdesk; then xnote, xcluster |
| M3 | `term`, `testkit` | PTY, VT, TUI widgets; fake PTY, driver of a terminal app | xtty, xscene | xdesk, xnote, xcluster, xmouse |
| M4 | `ui`, `web`, `design`, `testkit` | shared theme and components on Qt, web and docs, EN / FR; drivers of Qt and web apps | xdraft, xsuite | xdesk, xmouse, xnote, xcluster |
| M5 | `suite` | manifest, status, signed update check | xsuite | all five |
| M6 | `desktop`, `apk` | window and input backends, Android shell | xscene, xtty | xmouse, xdesk, xcluster |
| `v1.0.0` | API frozen | 3 new apps released on it, existing apps moved | - | - |

The job runner of `app` (progress, cancel, resume) comes with its first consumer (xmesh, xdump or xsuite).

## Wanted after 0.9.0
- `x::xid`: the pairing window over the transport of an application (bytes in, bytes out, no socket of its own). The
  window is one with its TLS listener: it needs TLS over memory buffers first. Meanwhile an application relays the bytes
  between its link and the window, opened on `127.0.0.1` (the accept request then shows this address).
