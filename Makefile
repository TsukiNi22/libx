#**************************************************************#
#Edition:
#**  23/12/2026 by Tsukini
#
#File Name:
#**  Makefile
#
#File Description:
#**  Shortcuts to the CMake targets (build, tests, release, packages)
#**************************************************************#

BUILD_DIR := build
JOBS ?= 2

all: optimized

debug asan optimized:
	cmake -S . -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=$(MODE)
	cmake --build $(BUILD_DIR) --parallel $(JOBS)

debug: MODE = Debug
asan: MODE = Asan
optimized: MODE = Optimized

tests:
	cmake -S . -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTS=ON
	cmake --build $(BUILD_DIR) --parallel $(JOBS)
	ctest --test-dir $(BUILD_DIR) --output-on-failure

# Debug, Asan & Optimized builds / packages of every variant (RPM, DEB, Arch)
release package:
	cmake -S . -B $(BUILD_DIR)
	cmake --build $(BUILD_DIR) --target $(TARGET_NAME) --parallel $(JOBS)

release: TARGET_NAME = release
package: TARGET_NAME = package_release

clean:
	@[ ! -d $(BUILD_DIR) ] || cmake --build $(BUILD_DIR) --target clean

fclean:
	rm -rf $(BUILD_DIR)

re: fclean all

.PHONY: all debug asan optimized tests release package clean fclean re
