# libx

Common C++20 library of the xsuite applications, beside [libutils](https://github.com/TsukiNi22/libutils).

Documentation: <https://tsukini22.github.io/libx/docs/> · [CHANGELOG](CHANGELOG.md)

## Features
| Section | Content |
| ------- | ------- |
| `x::app` | paths, settings (JSON / TOML), audit and text logs, command line and completions, user service, autostart, single instance, doctor |
| `x::testkit` | sandbox of a test, fuzzing |
| `ci` | reusable GitHub workflows, packaging CMake modules |

Planned: `security`, `net`, `mcp`, `term`, `ui`, `web`, `suite`, `desktop`, `apk` ([roadmap](docs/dev/ROADMAP.md)).

## Dependencies
- libutils 5
- [nlohmann/json](https://github.com/nlohmann/json) (public headers)
- [toml++](https://github.com/marzer/tomlplusplus) and GoogleTest, to build libx only

## Packages
| Package | Content |
| ------- | ------- |
| `libx` | headers and optimized libraries |
| `libx-dev` | headers and CMake configuration |
| `libx-op` / `-db` / `-as` | optimized, debug and AddressSanitizer libraries |
| `mingw64-libx*` | the same for Windows, without AddressSanitizer (RPM, DEB) |
| `*-pre` | pre-release channel |

## Quick Setup
Fedora, Debian / Ubuntu and Arch:
```bash
curl -fsSL https://raw.githubusercontent.com/TsukiNi22/libx/main/setup.sh | bash -s -- --install
```

> [!WARNING]
> Debian / Ubuntu: the packages can't be used yet. `apt` can't install the libutils 5 packages `libx` needs, and static libraries built on Fedora need its recent libstdc++ and nlohmann/json. Build libutils and `libx` from their sources meanwhile.

From the sources:
```bash
cmake -S . -B build
sudo cmake --build build --target install_release
```

## Usage
```cmake
find_package(utils 5.0.0 CONFIG REQUIRED)
find_package(libx 0.1 CONFIG REQUIRED COMPONENTS app)
target_link_libraries(my_app PRIVATE x::app utils::utils)
```
```cpp
#include <x/app/settings/Document.hpp>
#include <x/app/paths/Paths.hpp>

const x::app::Paths paths("my_app");
x::app::Document settings(paths.config() / "settings.toml");
(void)settings.load();
settings.set("window.width", settings.get("window.width", 800));
settings.save();
```

## Unit tests
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

## Workflows / Release
`CI/CD` runs on each push to `main` and `v*` tag, through the reusable workflows other projects can call
(`.github/workflows/x-*.yml`).

| Trigger | Runs |
| ------- | ---- |
| push to `main` | lint, tests (Linux Debug and ASan, Windows), documentation |
| `[build]` in the commit message | and the pre-release packages |
| tag `vX.Y.Z-pre` | tests, pre-release packages, GitHub pre-release |
| tag `vX.Y.Z` | tests, stable packages, GitHub release |

## License
[MIT](LICENSE), third party code in [THIRD_PARTY_NOTICES](THIRD_PARTY_NOTICES.md).
