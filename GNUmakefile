# GNUmakefile
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

MAKEFLAGS+= --no-builtin-rules          # Disable the built-in implicit rules.
MAKEFLAGS+= --no-builtin-variables      # Disable the built-in variable settings.
MAKEFLAGS+= --warn-undefined-variables  # Warn when an undefined variable is referenced.
.SUFFIXES:                              # Disable all suffix rules.
########################################################################################

ifeq ($(origin CXX),default)
  export CXX:= clang++
  export CC:= clang
endif

.PHONY: all doc distclean

# default target rule
all: CMakeLists.txt
	cmake --version
	cmake -S . -B build -G Ninja -D CMAKE_CXX_STANDARD=26 \
  -D CMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=$(CURDIR)/stagedir \
  -D CMAKE_SKIP_TEST_ALL_DEPENDENCY=OFF \
  --debug-find-pkg=beman.utf_view --debug-find-pkg=beman.transform_view \
  -D BEMAN_UTF_VIEW_USE_MODULES=OFF -D BEMAN_TRANSFORM_VIEW_USE_MODULES=OFF
	cmake --build build
	ctest --test-dir build --output-on-failure

doc: cpp-library-modules-with-cmake.md
	pandoc cpp-library-modules-with-cmake.md -s --toc -o cpp-library-modules-with-cmake.html

distclean:
	rm -rf build *.html

# Anything we don't know how to build will use this rule.
% ::
	ninja --version
	ninja -C build $(@) -v
