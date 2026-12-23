# libx: roadmap

| Milestone | Content | Done when | First consumer |
| --------- | ------- | --------- | -------------- |
| M0 | Repository skeleton, CMake, tests, CI, packages, docs | empty library installs on the 3 distro families, Windows cross build passes | - |
| M1 | `app` + `ci` | paths, settings, log, service; reusable workflows | xtty, xdump |
| M2 | `security` + `net` | pairing and TLS extracted, protocol tests identical | xtty, xmesh |
| M3 | `term` | PTY, VT, TUI widgets | xtty, xscene |
| M4 | `ui` + `web` | shared theme on Qt and web, EN / FR | xdraft, xsuite |
| M5 | `suite` | manifest, status, signed update check | xsuite |
| M6 | `desktop` + `apk` | window and input backends, Android shell | xscene, xtty |
| M7 | Existing apps moved, section by section | each app builds on libx, same tests | xdesk, xmouse, xnote, xcluster, xstyle |
| `v1.0.0` | API frozen | 3 apps released on it | - |
