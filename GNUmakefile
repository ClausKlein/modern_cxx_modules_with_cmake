# GNUmakefile
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

MAKEFLAGS+= --no-builtin-rules          # Disable the built-in implicit rules.
MAKEFLAGS+= --no-builtin-variables      # Disable the built-in variable settings.
MAKEFLAGS+= --warn-undefined-variables  # Warn when an undefined variable is referenced.
.SUFFIXES:                              # Disable all suffix rules.
########################################################################################

ifeq ($(origin CXX),default)
  export CXX:= clang++-23
  export CC:= clang-23
  export CXXFLAGS:= -stdlib=libc++
endif

# TODO: export CMAKE_CXX_COMPILER_LAUNCHER=ccache
# TODO: export CMAKE_C_COMPILER_LAUNCHER=ccache
export CMAKE_BUILD_TYPE?=Release
export CMAKE_CONFIG_TYPE?=Release
export CMAKE_CONFIGURATION_TYPES="Release;Debug"
export CMAKE_EXPORT_COMPILE_COMMANDS:=YES
export CMAKE_GENERATOR?=Ninja

export CTEST_OUTPUT_ON_FAILURE=YES

export CMAKE_INSTALL_PREFIX:=$(CURDIR)/stagedir
export CMAKE_PREFIX_PATH:=$(CURDIR)/stagedir:${CMAKE_PREFIX_PATH}

.PHONY: all install-build-with-gcc install-build-with-clang \
	check-installed-version doc mostlyclean distclean

# default target rule
all: CMakeLists.txt
	cmake --version
	cmake -S . -B build -G Ninja -D CMAKE_CXX_STANDARD=26 \
  -D CMAKE_SKIP_TEST_ALL_DEPENDENCY=OFF \
  --log-level=VERBOSE \
  # --debug-find-pkg=beman.utf_view --debug-find-pkg=beman.transform_view \
  # -D BEMAN_UTF_VIEW_USE_MODULES=ON -D BEMAN_TRANSFORM_VIEW_USE_MODULES=ON \
  # XXX -D CMAKE_PROJECT_TOP_LEVEL_INCLUDES=$(CURDIR)/cmake/provide_dependency.cmake
	ln -fs build/compile_commands.json .
	cmake --build build
	ctest --test-dir build --output-on-failure

check-installed-version: mostlyclean
	cmake -S example -G Ninja -B build/$@ -D CMAKE_CXX_STANDARD=26 \
  -D CMAKE_SKIP_TEST_ALL_DEPENDENCY=OFF --fresh
	ninja -C build/$@ test

install-build-with-clang:
	CXX=clang++-23 CXXFLAGS=-stdlib=libc++ $(MAKE) GNUMAKEFLAGS= mostlyclean all install
	CXX=g++-16 CXXFLAGS='' $(MAKE) GNUMAKEFLAGS= check-installed-version

install-build-with-gcc:
	CXX=g++-16 CXXFLAGS='' $(MAKE) GNUMAKEFLAGS= mostlyclean all install
	CXX=clang++-23 CXXFLAGS=-stdlib=libc++ $(MAKE) GNUMAKEFLAGS= check-installed-version

MD_FILES := $(wildcard *.md)
HTML_FILES := $(MD_FILES:.md=.html)

doc: $(HTML_FILES)

%.html: %.md
	pandoc $< -s --wrap=auto --columns=87 --toc -o $@

distclean: mostlyclean
	rm -rf stagedir

mostlyclean:
	rm -rf .cache build *.html compile_commands.json
	find . -name '*~' -delete

# Anything we don't know how to build will use this rule.
% ::
	ninja --version
	ninja -C build $(@) -v
