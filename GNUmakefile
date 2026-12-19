# GNUmakefile
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

MAKEFLAGS+= --no-builtin-rules          # Disable the built-in implicit rules.
MAKEFLAGS+= --no-builtin-variables      # Disable the built-in variable settings.
MAKEFLAGS+= --warn-undefined-variables  # Warn when an undefined variable is referenced.
.SUFFIXES:                              # Disable all suffix rules.
########################################################################################

ifeq ($(origin CXX),default)
  export CXX:= g++-16
  export CC:= gcc-16
  export CXXFLAGS:= -stdlib=libc++
endif

# TODO: export CMAKE_CXX_COMPILER_LAUNCHER=ccache
# TODO: export CMAKE_C_COMPILER_LAUNCHER=ccache
export CMAKE_CONFIG_TYPE=Release
export CMAKE_CONFIGURATION_TYPES="Release;Debug"
export CMAKE_EXPORT_COMPILE_COMMANDS=YES
export CMAKE_GENERATOR=Ninja

export CMAKE_INSTALL_PREFIX:=$(CURDIR)/stagedir
export CMAKE_PREFIX_PATH:=$(CURDIR)/stagedir:${CMAKE_PREFIX_PATH}

.PHONY: all doc distclean

# default target rule
all: CMakeLists.txt
	cmake --version
	cmake -S . -B build -G Ninja -D CMAKE_CXX_STANDARD=26 \
  -D CMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=$(CURDIR)/stagedir \
  -D CMAKE_SKIP_TEST_ALL_DEPENDENCY=OFF \
  --log-level=VERBOSE \
  --debug-find-pkg=beman.utf_view --debug-find-pkg=beman.transform_view \
  -D BEMAN_UTF_VIEW_USE_MODULES=ON -D BEMAN_TRANSFORM_VIEW_USE_MODULES=ON \
  # XXX -D CMAKE_PROJECT_TOP_LEVEL_INCLUDES=$(CURDIR)/cmake/provide_dependency.cmake
	ln -fs build/compile_commands.json .
	cmake --build build
	ctest --test-dir build --output-on-failure

doc: cpp-library-modules-with-cmake.html transitioning-to-modules.html

cpp-library-modules-with-cmake.html: cpp-library-modules-with-cmake.md
	pandoc $< -s --toc -o $@

transitioning-to-modules.html: transitioning-to-modules.md
	pandoc $< -s --toc -o $@

distclean:
	rm -rf .cache build *.html compile_commands.json *~ .*~

# Anything we don't know how to build will use this rule.
% ::
	ninja --version
	ninja -C build $(@) -v
