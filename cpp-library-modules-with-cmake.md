# Shipping C++ libraries with named modules and CMake

## Abstract

A public header and a named module can provide the same C++ API. The design starts with the module interface: decide which declarations it owns, which dependencies it imports, and which names it exports. A compatibility header then selects the correct path for each build. This paper uses `beman.utf_view`, which imports `beman.transform_view` in module builds and uses its headers in header builds.

## 1. Write the primary module interface

Begin with one primary interface unit. The following excerpt shows the structure of the `utf_view` interface, with diagnostic directives omitted for clarity. [Primary module interface][utf-module]

**`include/beman/utf_view/utf_view.cppm`**

```cpp
module;

#include <beman/utf_view/detail/constexpr_unless_msvc.hpp>
#include <cassert>

export module beman.utf_view;

import beman.transform_view;
import std;

#define BEMAN_UTF_VIEW_INCLUDED_FROM_INTERFACE_UNIT
export {
#include <beman/utf_view/detail/concepts.hpp>
#include <beman/utf_view/detail/fake_inplace_vector.hpp>
#include <beman/utf_view/utf_view.hpp>
}
```

- **Global module fragment.** `module;` starts the portion before the named module declaration. Put textual dependencies here when the interface needs their macros or when their declarations must stay attached to the global module. For example, `import std;` does not provide the `assert` macro.
- **Module declaration and imports.** `export module beman.utf_view;` names the primary interface. Place the imports it needs immediately after this declaration. Plain `import` makes a dependency available to the interface. Use `export import` only when its API is deliberately part of what importers should see. An exported function may use a dependency type without making all of the dependency’s names visible to the importer.
- **Public exports.** Start with the documented API. Export its declarations, including the primary templates consumers instantiate. Keep helpers outside the exported surface where practical. The Beman example builds a shared header implementation inside an export block, including some detail headers. In a new design, prefer a narrow export boundary so that a change to an internal header cannot accidentally add a public name. Template definitions and other declarations needed by importers may need to be reachable even when their names are not exported.
- **Declaration ownership.** Include only intentionally shared library declarations in the module purview. Keep third-party textual declarations in the global module fragment or import their named module.

### Preserve inline semantics

A member function defined inside its class is implicitly inline when it is attached to the global module, as in an ordinary header inclusion. The same definition attached to a named module does not gain implicit inline status from its position in the class. In shared declarations, spell `inline` on non-`constexpr` members whose inline semantics should be preserved. This includes constructors and destructors with bodies where appropriate. A function declared `constexpr` or `consteval` on its first declaration is already inline. [C++ draft, member functions][cpp-members] · [C++ draft, inline specifier][cpp-inline]

**`decoder_state.hpp`**

```cpp
// Shared class definition used by a public header and the module interface.
class decoder_state {
public:
    inline explicit decoder_state(unsigned pending) noexcept
        : pending_(pending) {}

    [[nodiscard]] inline auto pending() const noexcept -> unsigned
    {
        return pending_;
    }

    [[nodiscard]] constexpr auto empty() const noexcept -> bool
    {
        return pending_ == 0;
    }

private:
    unsigned pending_;
};
```

An ordinary non-template free function defined in a shared public header needs `inline` if the header can contribute that definition to multiple translation units. Similarly, use `inline constexpr` for a header-defined namespace-scope constant intended to denote a single externally linked object. Keep intentionally out-of-line definitions in one implementation unit. Function templates can be defined in the shared header and do not need `inline` merely because they are templates. `inline` describes language semantics. Optimizers can inline calls independently. Explicit `inline` does not make different module attachments equivalent.

### Place compiled definitions and internal declarations

For a compiled library, use a named implementation unit (`module example.library;`) for definitions belonging to the module. It implicitly imports the primary interface. Keep an ordinary source entry point for the header build when necessary. Both entry points can reuse an internal implementation fragment provided it emits the intended definitions once in each build and leaves imports and third-party includes to the enclosing translation unit.

- If a detail header's declarations already belong to the primary interface, use those declarations through the implementation unit's implicit import. Including a second textual copy can cause redefinition or attachment problems.
- If several units need the same internal declarations, consider a module partition. A partition can import a lower-level partition for its prerequisites. If the primary interface imports a partition, that partition cannot import the primary interface back.
- Keep ordinary implementation units in regular CMake sources. Put importable partitions in a `CXX_MODULES` file set. A partition required by a public interface must be available to the build of that interface and its installed consumers. Reserve private file sets for partitions used only within the implementation.

### Choose declaration ownership and linking deliberately

Declaring library entities in the module purview attaches them to that named module. Consumers should treat the module-enabled and header builds as distinct package variants with potentially different ABI. A compatibility header in the module build forwards to the same module. It does not publish an independent textual copy of those declarations. Other modularization styles preserve existing global-module declarations, but they have different reachability and ABI trade-offs. [Clang module interface styles][clang-styles] · [Original design paper][boost-paper]

A module interface compilation can produce an object with initialization code or other definitions in addition to the BMI. Keep the compiled CMake target in the link graph even for a library whose original variant was header-only. An installed interface source lets a consumer build a BMI for its toolchain. Any compiled objects still have to satisfy the platform's link and ABI requirements.

## 2. Write the compatibility header

A public compatibility header is the existing include path with a configuration-dependent entry point. The `utf_view` umbrella header uses this pattern. Its build-generated configuration tells it whether the library was built with modules. The interface-unit marker has a narrower purpose: it tells the same header to emit the declarations while the library builds its own module. [Public header][utf-header]

**`include/beman/utf_view/utf_view.hpp`**

```cpp
#ifndef BEMAN_UTF_VIEW_UTF_VIEW_HPP
#define BEMAN_UTF_VIEW_UTF_VIEW_HPP

#include <beman/utf_view/config.hpp>

#if BEMAN_UTF_VIEW_USE_MODULES() && \
    !defined(BEMAN_UTF_VIEW_INCLUDED_FROM_INTERFACE_UNIT)
import beman.utf_view;
#else
#include <beman/utf_view/code_unit_view.hpp>
#include <beman/utf_view/endian_view.hpp>
#include <beman/utf_view/null_term.hpp>
#include <beman/utf_view/to_utf_view.hpp>
#endif

#endif
```

| Where the header is included | What it provides |
| --- | --- |
| Ordinary consumer source, header build | The textual API, with its own prerequisites. |
| Ordinary consumer source, module build | An import of the installed or in-tree module. |
| The library’s primary interface unit | The shared declarations to attach to the module and export. |

Use the same convention for directly includable public leaf headers. Otherwise a transitive include can emit textual declarations even if the umbrella header forwards correctly. Give every header its own include guard and include the prerequisites it needs in the textual build. Within the interface unit, keep the declaration-emitting headers out of the global module fragment so an earlier inclusion cannot set their guards before the export block. The interface-unit marker stays local to the module source. The generated configuration is installed with the selected variant.

In an ordinary consumer translation unit, a dependency can include the forwarding header before the application explicitly imports the same module. Both paths lead to one module. Test the reverse order too. This guarantee applies to the selected package variant. Mixing independently built textual and module variants in one program requires a separate declaration-identity and ABI design. Inside other named module units, use explicit imports in their permitted position. Keep macro APIs in self-contained headers suitable for the global module fragment where needed.

### Follow the marker through the header graph

`BEMAN_UTF_VIEW_INCLUDED_FROM_INTERFACE_UNIT` is defined in `utf_view.cppm` **after** `import beman.transform_view;` and `import std;`, **before** the export block. The preprocessor carries it through every nested `#include` in that block. It is local to that preprocessing run and is absent when a consumer imports the module. Defining it on a CMake target as a public compile definition would make consumers emit the textual declarations in a module build.

The umbrella header is only the first branch. `code_unit_view.hpp`, `endian_view.hpp`, `null_term.hpp` and `to_utf_view.hpp` check the same marker. So do shared detail headers such as `detail/concepts.hpp` and `detail/fake_inplace_vector.hpp`. Without that check in the leaf headers, a direct include can bypass the compatibility behavior or a nested include from the interface can try to import the module currently being defined. [Code-unit view header][utf-code-unit] · [Detail concepts header][utf-concepts]

**`include/beman/utf_view/code_unit_view.hpp`**

```cpp
// code_unit_view.hpp, excerpts
#include <beman/utf_view/config.hpp>

#if BEMAN_UTF_VIEW_USE_MODULES() && \
    !defined(BEMAN_UTF_VIEW_INCLUDED_FROM_INTERFACE_UNIT)
import beman.utf_view;
#else
#include <beman/utf_view/detail/concepts.hpp>
#if !BEMAN_UTF_VIEW_USE_MODULES()
#include <beman/transform_view/transform_view.hpp>
#include <concepts>
#include <cstddef>
#include <limits>
#include <ranges>
#include <type_traits>
#endif
// Shared declarations follow.
#endif
```

Read the two conditions independently. The outer one chooses **import or emit**. The inner one chooses **which prerequisites to include textually**. In the header build, `code_unit_view.hpp` includes its dependencies and emits its declarations. In the interface unit, it emits those same declarations, its detail header emits its own definitions, and the two earlier imports supply the dependency names. In an ordinary consumer of the module package, the outer branch imports the module even if the leaf header arrives through a third-party header. `BEMAN_UTF_VIEW_USE_MODULES()` comes from the selected build or installation. `BEMAN_UTF_VIEW_INCLUDED_FROM_INTERFACE_UNIT` answers who is compiling the header right now.

Headers belonging to **another project** should never set or test the Beman interface-unit marker. In an ordinary source file, another project’s header can include the Beman compatibility header in the usual way. In another named module, put `import beman.utf_view;` in that module unit’s import sequence and structure its shared declaration headers so they can skip the textual Beman include in that context. A family of libraries may agree on an additional *module-purview* marker so compatibility headers suppress forwarding imports in foreign purviews. The Boost paper describes that convention separately from its per-library interface-unit marker. It depends on cooperation from the participating module authors. There is no portable preprocessor test that tells an arbitrary header it is in another module’s purview. [Original design paper][boost-paper]

### Select public exports explicitly

An `export { ... }` block is convenient when the included headers form the desired public interface. An export block around an entire header tree also risks exposing unrelated declarations. A library with a substantial detail API can instead place an export annotation before individual public declarations. A private config header can expand that annotation to `export` when the owning interface-unit marker is set, and to nothing in the header build. Place the annotation on public primary template declarations and keep specializations where the compiler can reach them when needed. For example, an unexported helper can still support an exported template. Details needed by a consumer’s instantiation must remain reachable through the interface.

## 3. Use standard and system headers deliberately

### Separate C++ declarations from preprocessing dependencies

| What shared code needs | Header-only build | Named module build |
| --- | --- | --- |
| Standard C++ declarations such as `std::ranges` | Include the defining standard headers in each self-contained header. | Import `std` in the module unit. |
| A dependency with a named module | Include its public header where used. | Import the dependency after the module declaration. Suppress that textual include in the shared declaration headers. |
| Standard or platform macros such as `assert` or `HUGE_VAL` | Include the header that defines the macro. | Include the macro’s defining header in the global module fragment, even when the unit also imports `std`. |
| Platform declarations from headers such as `<windows.h>` | Include the platform header where the textual implementation needs it. | Include it in the global module fragment of the unit that uses it. Keep platform-only implementation in an implementation unit where feasible. |
| Public library macros | Provide a guarded macro header that consumers can include. | Keep that header usable as an explicit include alongside the import. |

In `utf_view`, `<cassert>` and `detail/constexpr_unless_msvc.hpp` are included in the global module fragment. `import std;` supplies standard declarations, while those includes supply preprocessing definitions. Under the header-only configuration, `to_utf_view.hpp` includes `<cassert>` along with the standard headers it uses. This keeps the textual path self-contained. [Primary module interface][utf-module] · [Transcoding header][utf-to-header]

### Expose public macros through headers

A simple version or configuration macro can live in a guarded header containing only preprocessor definitions. A compatibility header can include that macro header before forwarding to the named module so existing `#include` consumers continue to see the macro. Import-only consumers who test the macro with `#if` must include the macro header explicitly. Include guards protect textual inclusion. They neither carry macro definitions through an import nor substitute for the interface-unit marker.

Some macro headers also include a system header that introduces C++ declarations. For example, a macro derived from `LDBL_MANT_DIG` needs `<cfloat>`. In a module unit, include that macro header in the global module fragment. If the project has an explicit module-purview marker, it can diagnose the first inclusion in a named-module purview by checking the marker and the absence of the header’s include guard. A later inclusion can safely be a guarded no-op after the prerequisites have been loaded in the global fragment. For new APIs, use an exported constant where consumers need a C++ value and reserve a macro for cases that genuinely require preprocessing. [Original design paper][boost-paper]

## 4. Select the build variant with CMake

Require **CMake 4.5 or later**. Enable the module variant only when the compiler, standard library and generator together support **both named C++ modules and `import std;`**. Otherwise use the header variant with `VERIFY_INTERFACE_HEADER_SETS`. The examples use Ninja 1.11 or later and C++23. In CMake 4.5, `import std;` is handled through module scanning on supported toolchains. Ordinary sources that import modules must be scanned. Sources in `CXX_MODULES` file sets are scanned automatically. [CMake 4.5 module manual][cmake-modules] · [CMake 4.5 release notes][cmake-release]

Use an opt-in module configuration. If the toolchain cannot build the required modules, select the header configuration. Validate the module configuration by building a representative consumer that exercises both a named project module and `import std;`. Choose the configuration before resolving the dependency and generating the public configuration header. For an in-tree dependency, set its module option before configuring it. For an installed dependency, select a prefix containing the matching variant.

The following CMake excerpt shows both branches for a previously header-only library. The source and generated header list belongs in the shared `HEADERS` file set. The example uses an independently installed `transform_view` package. [Upstream build][utf-cmake]

**`utf_view/CMakeLists.txt`**

```cmake
cmake_minimum_required(VERSION 4.5)
project(beman.utf_view VERSION 0.3.0 LANGUAGES CXX)

option(BEMAN_UTF_VIEW_USE_MODULES "Build the named module" OFF)
find_package(beman.transform_view 0.2.2 CONFIG REQUIRED)

if(BEMAN_UTF_VIEW_USE_MODULES)
    add_library(beman.utf_view STATIC)
    set(api_scope PUBLIC)
    target_sources(beman.utf_view PUBLIC
        FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/include"
        FILES "${CMAKE_CURRENT_SOURCE_DIR}/include/beman/utf_view/utf_view.cppm"
    )
    target_link_libraries(beman.utf_view PRIVATE beman::transform_view)
else()
    add_library(beman.utf_view INTERFACE)
    set(api_scope INTERFACE)
    target_link_libraries(beman.utf_view INTERFACE beman::transform_view)
    set_target_properties(beman.utf_view PROPERTIES
        VERIFY_INTERFACE_HEADER_SETS "${PROJECT_IS_TOP_LEVEL}"
    )
endif()
add_library(beman::utf_view ALIAS beman.utf_view)
target_compile_features(beman.utf_view ${api_scope} cxx_std_23)

configure_file(
    include/beman/utf_view/config_generated.hpp.in
    include/beman/utf_view/config_generated.hpp
    @ONLY
)

# Populate utf_view_headers with the complete public and support header list.
# Include the generated header from CMAKE_CURRENT_BINARY_DIR.
target_sources(beman.utf_view ${api_scope}
    FILE_SET HEADERS
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/include"
              "${CMAKE_CURRENT_BINARY_DIR}/include"
    FILES ${utf_view_headers}
)
```

The CMake link dependency supplies the module to the build graph. The C++ import supplies its declarations to the module interface. Keep both. For the header configuration, explicitly build `beman.utf_view_verify_interface_header_sets` or `all_verify_interface_header_sets` in CI. CMake compiles each registered header in its own test translation unit with the target’s usage requirements. The verification target disables module scanning, so test forwarding headers in the module configuration through ordinary scanned consumer targets. [CMake header verification][cmake-verify]

### Match the dependency variant before building the module

Both projects publish a CMake target under the same name in either configuration. In `transform_view`, `BEMAN_TRANSFORM_VIEW_USE_MODULES=OFF` creates an `INTERFACE` library with a header file set. With the option on, the target is `STATIC` and gets a `CXX_MODULES` file set. The module source itself imports `std`, sets its own `BEMAN_TRANSFORM_VIEW_INCLUDED_FROM_INTERFACE_UNIT` marker and exports declarations from `transform_view.hpp`. That header forwards to `import beman.transform_view;` for an ordinary consumer of the module variant. It includes `<functional>`, `<iterator>`, `<optional>` and `<ranges>` for the textual variant. This is the same two-stage decision as in `utf_view`, with a separate generated configuration and a separate interface-unit marker. [Transform view build][transform-cmake] · [Transform view header][transform-header] · [Transform view module][transform-module]

| `utf_view` build | `transform_view` selected | What happens |
| --- | --- | --- |
| Headers | Headers | `code_unit_view.hpp` and `endian_view.hpp` get the textual `transform_view` declarations. |
| Module | Module | `utf_view.cppm` imports `beman.transform_view`. CMake can schedule both interfaces. |
| Module | Headers | `find_package()` can succeed and the link target can exist, but the dependency has no provider for the named import. The module build fails. |
| Headers | Module | The textual `utf_view` headers include the `transform_view` compatibility header, which forwards to an import. A suitably configured consumer might build, but this combination needs module scanning and is unsuitable for the header fallback on a toolchain without module support. CMake’s header verification disables scanning. |

In the failing combination, `utf_view.cppm` imports `beman.transform_view` unconditionally. At the same time, the shared `utf_view` headers omit the textual dependency include when `BEMAN_UTF_VIEW_USE_MODULES()` is true. They therefore have no alternate declaration path for `transform_view`. Making `utf_view` consume a header-only `transform_view` while remaining a named module would require a distinct design. It could acquire the dependency through a guarded textual include in the global module fragment in place of that import, but would need its own compilation, template reachability, and interoperability tests. Neither Beman project currently implements that combination. [UTF view module][utf-module] · [UTF view dependency use][utf-code-unit]

The upstream `utf_view` build sets `BEMAN_TRANSFORM_VIEW_USE_MODULES ON` before `find_package(beman.transform_view REQUIRED)` when its own module option is on. This can select the right variant when the dependency is configured from source as part of the call. The dependency provider can also apply per-dependency lockfile options before calling `FetchContent_MakeAvailable()`, so option precedence matters. The assignment cannot rebuild an installed package or change a target that was already configured. In those cases this mismatch should produce a configure-time diagnostic identifying the dependency and the required variant. [UTF view build][utf-cmake] · [Source dependency provider][utf-provider]

## 5. Coordinate source builds with `BEMAN_USE_MODULE`

The separate project options mean that every module-enabled library has to know how each source dependency selects modules, and each dependency may already have been configured by another project. A top-level **`BEMAN_USE_MODULE`** option would give a source build a common default. This is a proposed convention. The two projects currently use `BEMAN_UTF_VIEW_USE_MODULES` and `BEMAN_TRANSFORM_VIEW_USE_MODULES`.

- **Set it before configuring dependencies.** With `ON`, module-capable projects default to the module variant. With `OFF`, they default to headers. Existing project-specific options can remain deliberate overrides. Diagnose an override that breaks a named import rather than silently accepting a mismatched graph.
- **Keep generated header settings per library.** The umbrella and leaf headers must describe the variant of the package they belong to. A shared consumer compile definition cannot turn textual headers into module interfaces. Each module also keeps its own interface-unit marker.
- **Check installed capabilities independently.** An installed package has a fixed variant. A common cache option only coordinates source configuration. Installed module packages need a way to require module-capable dependencies, such as a package component or an explicit capability published by the package. Check that requirement both when configuring `utf_view` against an installed `transform_view` and when loading the installed `utf_view` package in another project. A plain version requirement alone can select either variant.

In CI, exercise both matching combinations and run a negative configure test for module `utf_view` against header-only `transform_view` once a variant check is implemented. Use separate build and install trees so package search cannot silently pick up the module variant during the negative test.

## 6. Install through a shared CMake helper

Put installation and export logic in a reusable CMake module. It should install registered header sets for either variant and, when present, the compiled library and module interfaces. It should also export the target with module metadata and generate the package configuration, including dependency discovery before loading the exported targets. Both variants then use the same target name at the consumer site.

The Beman example delegates this work to `beman_install_library()`. This call leaves `transform_view` as a separate installed dependency. Each dependency entry holds the arguments for one generated `find_dependency()` call. [Beman installation helper][utf-install]

**`utf_view/CMakeLists.txt`**

```cmake
include(infra/cmake/beman-install-library.cmake)

beman_install_library(
    beman.utf_view
    TARGETS beman.utf_view
    DEPENDENCIES "beman.transform_view 0.2.2 CONFIG"
)
```

The module interface sources and export metadata allow CMake to build BMIs for the installed consumer with its chosen compiler and flags. Any linked archive still has the usual binary compatibility requirements. [CMake module manual][cmake-modules]

## 7. Verify an installed consumer

Install a module-enabled `transform_view` first and then a module-enabled `utf_view` against it. The upstream switches are `BEMAN_TRANSFORM_VIEW_USE_MODULES` and `BEMAN_UTF_VIEW_USE_MODULES`. Use a separate staging prefix for this variant and use the same compatible toolchain and configuration across the initial test. The smoke-test project needs only the installation prefix and its own sources. [Transform view build][transform-cmake] · [UTF view build][utf-cmake]

**`consumer/CMakeLists.txt`**

```cmake
cmake_minimum_required(VERSION 4.5)
project(utf_view_smoke LANGUAGES CXX)

enable_testing()
find_package(beman.utf_view CONFIG REQUIRED)

add_executable(utf_view_smoke main.cpp)
target_compile_features(utf_view_smoke PRIVATE cxx_std_23)
set_target_properties(utf_view_smoke PROPERTIES
    CXX_EXTENSIONS OFF
    CXX_SCAN_FOR_MODULES ON
)
target_link_libraries(utf_view_smoke PRIVATE beman::utf_view)
add_test(NAME utf_view_smoke COMMAND utf_view_smoke)
```

**`consumer/main.cpp`**

```cpp
import std;
import beman.utf_view;

auto main() -> int
{
    constexpr std::u8string_view input = u8"A\U0001F642";
    constexpr std::u16string_view expected = u"A\U0001F642";
    return std::ranges::equal(input | beman::utf_view::to_utf16, expected) ? 0 : 1;
}
```

**`consumer/GNUmakefile`**

```makefile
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

.PHONY: all distclean

# default target rule
all: CMakeLists.txt
	cmake --version
	cmake -S . -B build -G Ninja -D CMAKE_CXX_STANDARD=20 \
  -D CMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=$(CURDIR)/stagedir \
  -D CMAKE_SKIP_TEST_ALL_DEPENDENCY=OFF \
  --debug-find-pkg=beman.utf_view --debug-find-pkg=beman.transform_view
	cmake --build build
	ctest --test-dir build --output-on-failure

distclean:
	rm -rf build

# Anything we don't know how to build will use this rule.
% ::
	ninja --version
	ninja -C build $(@) -v
```

Place the two installed packages under `consumer/stagedir` and run `gmake` from `consumer/`. The makefile sets the initial standard to C++20. The smoke-test target explicitly requires `cxx_std_23`, so its effective language mode is at least C++23. Use `gmake -n all` to see the configure, build and test commands.

Build and run the same public API test in the following configurations.

| Test | What it verifies |
| --- | --- |
| Header-only package, public header included by itself | The header provides its own prerequisites. |
| Module package, explicit import | The installed target supplies the module and its dependencies. |
| Module package, public header included without an explicit library import | The public header forwards to the module. |
| Module package, direct and indirect include before explicit import | A dependency can include the library’s header without breaking the application’s import. |
| Module package, explicit import before the same header | The documented coexistence also holds in the reverse order in an ordinary translation unit. |
| Installed consumer built from an independent project | The package resolves dependencies and supplies the module sources outside the producer build tree. |

For the indirect case, have a small consumer-side header include `<beman/utf_view/utf_view.hpp>`, then include that header before `import beman.utf_view;` in the smoke test. Run the tests on each claimed toolchain. Expand the smoke test into public API coverage so missing exports, template instantiations and link errors can be caught independently.

### A module installation still requires modules when included as a header

A module-enabled Beman installation contains the generated configuration headers and CMake targets for that variant. Its public headers are compatibility headers. For example, an ordinary consumer that writes `#include <beman/utf_view/utf_view.hpp>` still reaches `import beman.utf_view;`. Using only include directives in the application therefore still requires module support.

Passing `-DBEMAN_UTF_VIEW_USE_MODULES=OFF` and `-DBEMAN_TRANSFORM_VIEW_USE_MODULES=OFF` while configuring an installed-package consumer leaves both exported targets and both generated headers as installed. Likewise, `CMAKE_CXX_STANDARD=17` supplies an initial target setting and does not change the package variant. Turning module scanning off cannot give a forwarding header textual declarations.

In the reported CMake 4.5.1 run, package lookup located the installed `beman.utf_view-config.cmake`. Generation then failed because CMake could not discover the import graph with the selected compiler configuration. The diagnostic named both synthesized module targets, `beman__utf_view@synth_0` and `beman__transform_view@synth_0`, as well as the smoke-test target. This illustrates the package-selection failure even when `find_package()` succeeds. The exact diagnostic can vary with the toolchain. [CMake module manual][cmake-modules]

For a header-only consumer, configure and install both libraries with their module options off into a separate prefix. Point a fresh consumer build directory at that prefix and use textual includes, including the standard headers the application needs. Select a language mode supported by the header API. This tests the header-only variant independently of the module installation.

## References

- [C++20 modules in Boost][boost-paper] informed the treatment of compatibility headers, module interfaces and dependency ordering.
- [Beman UTF View][utf-repo] and [Beman Transform View][transform-repo] provide the library and dependency example.
- [CMake 4.5 module manual][cmake-modules], [CMake 4.5 release notes][cmake-release] and [CMake 4.5 install command][cmake-install] describe scanning and packaging.

[boost-paper]: https://github.com/anarthal/boost-cmake/blob/e29bc2a5bd3493d353bf597610d4b32b5a11d0dc/modules.md
[utf-repo]: https://github.com/bemanproject/utf_view
[transform-repo]: https://github.com/bemanproject/transform_view
[utf-header]: https://github.com/bemanproject/utf_view/blob/main/include/beman/utf_view/utf_view.hpp
[utf-module]: https://github.com/bemanproject/utf_view/blob/main/include/beman/utf_view/utf_view.cppm
[utf-cmake]: https://github.com/bemanproject/utf_view/blob/main/CMakeLists.txt
[transform-cmake]: https://github.com/bemanproject/transform_view/blob/main/CMakeLists.txt
[cmake-modules]: https://cmake.org/cmake/help/v4.5/manual/cmake-cxxmodules.7.html
[cmake-release]: https://cmake.org/cmake/help/v4.5/release/4.5.html
[cmake-install]: https://cmake.org/cmake/help/v4.5/command/install.html
[cmake-verify]: https://cmake.org/cmake/help/v4.5/prop_tgt/VERIFY_INTERFACE_HEADER_SETS.html
[utf-install]: https://github.com/bemanproject/utf_view/blob/main/infra/cmake/beman-install-library.cmake

[utf-code-unit]: https://github.com/bemanproject/utf_view/blob/main/include/beman/utf_view/code_unit_view.hpp
[utf-concepts]: https://github.com/bemanproject/utf_view/blob/main/include/beman/utf_view/detail/concepts.hpp
[utf-to-header]: https://github.com/bemanproject/utf_view/blob/main/include/beman/utf_view/to_utf_view.hpp

[transform-header]: https://github.com/bemanproject/transform_view/blob/main/include/beman/transform_view/transform_view.hpp
[transform-module]: https://github.com/bemanproject/transform_view/blob/main/include/beman/transform_view/transform_view.cppm
[utf-provider]: https://github.com/bemanproject/utf_view/blob/main/infra/cmake/use-fetch-content.cmake

[cpp-members]: https://eelis.net/c++draft/class.mfct
[cpp-inline]: https://eelis.net/c++draft/dcl.inline
[clang-styles]: https://clang.llvm.org/docs/StandardCPlusPlusModules.html#abi-breaking-style
