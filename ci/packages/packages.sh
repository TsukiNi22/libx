#!/bin/bash
# shellcheck shell=bash disable=SC2034
# Package repository settings of this project, read by the other scripts of ci/packages: the only one to edit.
# The publish job of x-packages.yml runs them for the projects which call it too: the name and the owner are those of
# the repository of the run
set -euo pipefail # sourced by scripts which already run in strict mode
PKG_NAME="${GITHUB_REPOSITORY:-TsukiNi22/libx}" # name of the .repo file and of the pacman database
PKG_NAME="${PKG_NAME##*/}"
PKG_ORIGIN="${GITHUB_REPOSITORY_OWNER:-TsukiNi22}" # Origin field of the apt repository
PKG_DEB_FLOOR="debian:13"       # oldest Debian / Ubuntu image with Qt 6.5 (x::ui)
PKG_DEB_DEPS=""                 # other build dependencies of the .deb: ci/scripts/build-deps.sh has them
PKG_LIBUTILS="ON"               # the .deb build needs libutils (built by ci/scripts/build-deps.sh)
PKG_KEEP_PRE=5                  # pre-release versions kept of each package (unused: PKG_PRUNE has its own rule)
# the keep rule of the package sites; X_PRUNE=apply removes what it drops, else its list only is printed
PKG_PRUNE="bash $(realpath "$(dirname "${BASH_SOURCE[0]}")/../scripts/prune-packages.sh")"
if [[ "${X_PRUNE:-}" == apply ]]; then PKG_PRUNE+=" --apply"; fi
PKG_CHECK_RUN='bash ci/scripts/check-published.sh' # install check: every package, then the consumer of the tests
PKG_CHECK_SETUP=""              # install check: setup.sh adds the libutils repository itself
