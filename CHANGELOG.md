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
