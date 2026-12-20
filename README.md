# Transitioning C++23 libraries to named modules

This project documents how to add named modules to a C++23 library while keeping
its public headers usable. It is aimed at maintainers who need to ship and test
both forms, including libraries whose dependencies still have to be consumed
through a header-only interface.

CMake 4.5 makes `import std;` available through ordinary module dependency
scanning on supported toolchains. The examples use CMake 4.5 or later and Ninja,
with no experimental CMake switches. Enable the module build when the compiler,
standard library, and generator can build both the library’s named modules and
`import std;`. Keep a header-based build for other environments. [CMake 4.5
module manual][cmake]

## Choose how each dependency enters the module

A library can migrate to modules before all of its dependencies do. The decision
belongs to each dependency edge in the build.

| Dependency available to the build | How the module uses it |
| --- | --- |
| Named module | Link to the CMake target that provides the module and import it after the module declaration. |
| Header-only interface | Link to its CMake `INTERFACE` target for usage requirements. Where the library supports this arrangement, include the dependency in the global module fragment of the unit that needs it. Keep the dependency’s declarations out of your module’s export block. |
| Both forms offered by the dependency | Select and test the required variant explicitly. If a third-party header exposes dependency types, test that path alongside the module consumer and check declaration ownership and ABI. |

A private dependency is often easiest to keep in an implementation unit. If an
exported signature or template exposes dependency types, test that a consumer
can use and instantiate it. Whether a declaration is reachable to an importer
and whether its name is visible to lookup are separate questions. Document any
dependency header or import the consumer must use directly. [C++ module
reachability][reach]

## What the Beman examples show

`beman.utf_view` and `beman.transform_view` build either a header-based
`INTERFACE` library or a compiled module variant. The module interface of
`utf_view` explicitly imports `beman.transform_view`. A header-only installation
of `transform_view` can satisfy `find_package()` and still leave that import
unresolved. Supporting that mixed pair would require a distinct textual
dependency path in the `utf_view` module, with its own tests. [UTF View
interface][utf] · [Transform View build][transform]

The reverse problem also matters. In a module-enabled installation, a Beman
compatibility header can forward an `#include` to an `import`. A consumer that
needs a genuinely header-only build must select a header-only installation of
the relevant libraries. Setting `*_USE_MODULES=OFF` in the consuming project
cannot change the installed package’s generated headers or exported CMake
targets. A common `BEMAN_USE_MODULE` option could coordinate source builds.
Installed packages still need a separate check that the required variant was
found. [UTF View public header][utf-header]

## Migration checklist

1. Keep public headers self-contained. In the header build, use `VERIFY_INTERFACE_HEADER_SETS` to compile each public header independently.
2. Decide which declarations belong to the named module and which stay in the global module. Keep textual prerequisites and required macros in the global module fragment, then place named imports before ordinary declarations in the module purview.
3. Export the public API deliberately. When reusing class bodies, review `inline`. In-class definitions attached to a named module only gain inline status through rules such as explicit `inline` or `constexpr`.
4. Register module interfaces in a CMake `CXX_MODULES` file set. Export the required targets and their dependency information through the package configuration.
5. Test installed consumers in separate build trees. Cover explicit imports, standalone header use, and compatibility headers included directly or through another dependency. Also test any supported module-to-header dependency and reject unsupported package combinations with a clear diagnostic.

## Start here

- [Build and packaging guide](cpp-library-modules-with-cmake.md) covers the Beman examples, compatibility headers, installed consumers, and the proposed shared source-build option.
- [Transition styles and review notes](transitioning-to-modules.md) compares export-using, linkage-specification, and named-module attachment styles.
- [C++20/23 modules cheat sheet](cpp20-23-modules-cheat-sheet.md) summarizes source layout, import placement, and exports.

[cmake]: https://cmake.org/cmake/help/v4.5/manual/cmake-cxxmodules.7.html
[reach]: https://timsong-cpp.github.io/cppwp/std23/module.reach
[utf]: https://github.com/bemanproject/utf_view/blob/main/include/beman/utf_view/utf_view.cppm
[transform]: https://github.com/bemanproject/transform_view/blob/main/CMakeLists.txt
[utf-header]: https://github.com/bemanproject/utf_view/blob/main/include/beman/utf_view/utf_view.hpp
