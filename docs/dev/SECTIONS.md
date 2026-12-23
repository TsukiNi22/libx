# Adding a section

Every section has its sources, tests and dependencies in its own folders; no common file lists them.

| Folder | Content |
| ------ | ------- |
| `include/x/<section>/` | public headers |
| `src/x/<section>/` | sources, private headers, `section.cmake` |
| `tests/<section>/` | tests, `tests.cmake` |
| `include/x/testkit/<section>/`, `src/x/testkit/<section>/`, `tests/testkit/<section>/` | the testkit part of the section |

The dependencies allowed between sections are the table of [ARCHITECTURE.md](ARCHITECTURE.md). The order in which the
sections are read is `X_SECTION_ORDER` (`cmake/internal/XSections.cmake`), then the testkit parts.

## section.cmake

```cmake
x_section(net                                   # testkit part: x_section(testkit_net ...)
    SOURCES                                     # relative to this folder; none: header only section
        http/Server.cpp
        platform/${X_PLATFORM}/socket.cpp       # linux, windows or macos
    DEPENDS x::app x::security utils::utils     # used by the public headers
    PRIVATE_DEPENDS OpenSSL::SSL                # linked, not in the public headers
    FIND "OpenSSL 3.0"                          # find_package of each, here and in the installed package
    PKG_CONFIG libqrencode                      # pkg-config modules, when there is no CMake package
    PLATFORMS linux windows                     # optional: built nowhere else
    REQUIRES_RPM openssl-devel                  # packages needed to build against the section
    REQUIRES_DEB libssl-dev
    REQUIRES_ARCH openssl
)
```

- `x_section` gives the static library `x::<section>`. A section whose dependency is missing, or that needs a section
  which is off, is skipped with a warning; package builds (`PACKAGE_RELEASE`) and `-DX_STRICT=ON` make it an error.
- `-DX_WITH_<SECTION>=OFF` turns a section off.
- `HEAVY`: the section brings a heavy dependency (Qt). Its requirements are not those of `libx-dev` but of its own
  `libx-<section>-dev` package.
- `x_data(<section> <folder of the repository> <folder of share/libx>)` installs files beside the headers.
- Qt with moc: `find_package(Qt6 ...)` at the top of `section.cmake` (outside of a function), then
  `set_target_properties(x_<section> PROPERTIES AUTOMOC ON)`.

## tests.cmake

```cmake
x_tests(net
    SOURCES                                     # relative to this folder, one file per source file
        http/Server.cpp
    LIBRARIES x::testkit_net                    # beside x::<section>, x::testkit and GTest
)
```

It gives the binary `unit_tests_<section>`. `cmake --build <folder> --target get_unregistered_files` lists the `.cpp`
files that no list builds.
