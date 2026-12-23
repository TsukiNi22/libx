# libx: roadmap

Each release is followed by the move of the existing apps to its sections. A move is done when the app builds on
libx, its copy is deleted and its tests still pass. The rework session does the moves: during the current rework when
the section is ready in time, else right after it.

| Milestone | Content | Done when | First consumer | Existing apps that then move |
| --------- | ------- | --------- | -------------- | ---------------------------- |
| M0 | Skeleton, CMake, tests, CI, packages, docs | installs on the 3 distro families, Windows cross build passes | - | - |
| M1 | `app`, `ci` | paths, settings, log, service; reusable workflows | xtty, xdump | all five |
| M2 | `security`, `net` | pairing and TLS extracted, protocol tests identical | xtty, xmesh | xmouse, xdesk; then xnote, xcluster |
| M3 | `term` | PTY, VT, TUI widgets | xtty, xscene | xdesk, xnote, xcluster, xmouse |
| M4 | `ui`, `web`, `design` | shared theme on Qt and web, EN / FR | xdraft, xsuite | xdesk, xmouse, xnote, xcluster |
| M5 | `suite` | manifest, status, signed update check | xsuite | all five |
| M6 | `desktop`, `apk` | window and input backends, Android shell | xscene, xtty | xmouse, xdesk, xcluster |
| `v1.0.0` | API frozen | 3 new apps released on it, existing apps moved | - | - |
