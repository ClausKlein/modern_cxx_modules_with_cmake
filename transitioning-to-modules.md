# Transitioning to [StandardCPlusPlusModules](https://clang.llvm.org/docs/StandardCPlusPlusModules.html#transitioning-to-modules)

## Transitioning to modules

It is best for new code and libraries to use modules from the start if
possible. However, it may be a breaking change for existing code or
libraries to switch to modules. As a result, many existing libraries
need to provide both _headers_ and _module interfaces_ for a while to not
break existing users.

This section provides some suggestions on how to ease the transition
process for existing libraries.

**NOTE:** that this information is only intended as guidance, rather than as
requirements to use modules in Clang. It presumes the project is starting with
no module-based dependencies.

### ABI non-breaking styles

#### export-using style

```cpp
module;
#include "header_1.h"
#include "header_2.h"
...
#include "header_n.h"
export module your_library;
export namespace your_namespace {
  using decl_1;
  using decl_2;
  ...
  using decl_n;
}
```

This example shows how to include all the headers containing
declarations which need to be exported, and uses **using declarations** in
an _export block_ to produce the _module interface_.

> **Review note — qualify the using declarations.** The ellipses stand for
> omitted code. The using declarations also need qualified names, for example
> `export namespace your_namespace { using ::your_namespace::decl_1; }`. Audit
> the exported API for templates, customization points and specializations.
> Making a name visible through a using declaration alone does not establish
> that all declarations needed by an importer are reachable. [Module
> reachability](https://timsong-cpp.github.io/cppwp/std23/module.reach)

#### export extern-C++ style

```cpp
module;
#include "third_party/A/headers.h"
#include "third_party/B/headers.h"
...
#include "third_party/Z/headers.h"
export module your_library;
#define IN_MODULE_INTERFACE
extern "C++" {
  #include "header_1.h"
  #include "header_2.h"
  ...
  #include "header_n.h"
}
```

Headers (from `header_1.h` to `header_n.h`) need to define the macro:

```c
#ifdef IN_MODULE_INTERFACE
#define EXPORT export
#else
#define EXPORT
#endif
```

It is also recommended to refactor headers to include third-party
headers conditionally:

```c
#ifndef IN_MODULE_INTERFACE
#include "third_party/A/headers.h"
#endif

#include "header_x.h"
...
```

This approach works because the declarations with _language linkage_ are
attached to the _global module_. Thus, the **ABI** of the modular form of the
library does not change.

> **Review note — scope of the ABI claim.** The relevant exception is for
> declarations appearing *within a linkage specification*. Ordinary C++ language
> linkage alone does not imply global-module attachment. Apply `EXPORT` where
> each public declaration is introduced. Also check the exported symbols, link
> requirements, and mixed header/import use with the toolchains you support
> before claiming binary compatibility. [Module
> attachment](https://timsong-cpp.github.io/cppwp/std23/module.unit) · [Clang's
> export extern-C++
> style](https://clang.llvm.org/docs/StandardCPlusPlusModules.html#export-extern-c-style)

**NOTE:** that the _private module fragment_ can only be in the _primary module
interface unit_ and the _primary module interface unit_ containing the
_private module fragment_ should be the only _module unit_ of the
corresponding module.

> **Review note — this is a requirement.** A module with a private module
> fragment must have exactly one module unit. The separate implementation-unit
> example below is an alternative layout. [Private module
> fragment](https://timsong-cpp.github.io/cppwp/std23/module.private.frag)

In this case, source files (.cpp files) must be converted to _module
implementation units_:

```cpp
#ifndef IN_MODULE_INTERFACE
// List all the includes here.
#include "third_party/A/headers.h"
...
#include "header.h"
#endif

module your_library;

// Following off should be unchanged.
...
```

The _module implementation unit_ will import the _primary module_
implicitly.

**HINT:** Do not include any headers in the _module implementation units_ as it
avoids duplicated declarations between _translation units_.

This is why **non-exported using declarations** should be added from
third-party libraries in the _primary module interface unit_.

If the library is provided as `libyour_library.so`, a modular library
(e.g., `libyour_library_modules.so`) may also need to be provided for
**ABI** compatibility.

> **Review note — implementation unit structure.** If the includes preceding
> `module your_library;` emit declarations, introduce them with `module;` at the
> start of the file. The implementation unit implicitly imports the primary
> interface, so avoid including its declaration-emitting headers again. It can
> still include its own textual prerequisites in the global module fragment and
> import its own named dependencies after the module declaration. A separate
> shared library is a packaging decision based on the object code and link
> requirements. The filename itself does not establish ABI compatibility.
> [Module units](https://timsong-cpp.github.io/cppwp/std23/module.unit) ·
> [Global module
> fragment](https://timsong-cpp.github.io/cppwp/std23/module.global.frag)

### Importing modules

When there are library dependencies providing modules, the module
dependencies should be imported in your module as well. Many existing
libraries will fall into this category once the `std` module is more
widely available.

#### All library dependencies providing modules

Headers need to be converted to include third-party headers
conditionally. Then, for the export-using style:

```cpp
module;
import modules_from_third_party;
#define IN_MODULE_INTERFACE
#include "header_1.h"
#include "header_2.h"
...
#include "header_n.h"
export module your_library;
export namespace your_namespace {
  using decl_1;
  using decl_2;
  ...
  using decl_n;
}
```

> **Review note — C++23 portability.** The explicitly written named-module
> import before `export module your_library;` does not fit the C++23
> global-module-fragment syntax. Moving it below the module declaration also
> moves it after the headers in this example. If those headers need the imported
> names while they are being parsed, use a different structure, such as the
> linkage-specification approach below. [C++23 global module
> fragment](https://timsong-cpp.github.io/cppwp/std23/module.global.frag)

or, for the export **extern-C++ style**:

```cpp
export module your_library;
import modules_from_third_party;
#define IN_MODULE_INTERFACE
extern "C++" {
  #include "header_1.h"
  #include "header_2.h"
  ...
  #include "header_n.h"
}
```

or, for the **ABI-breaking style**,

```cpp
export module your_library;
import modules_from_third_party;
#define IN_MODULE_INTERFACE
#include "header_1.h"
#include "header_2.h"
...
#include "header_n.h"

#if the number of .cpp files in your project are small
module :private;
#include "source_1.cpp"
#include "source_2.cpp"
...
#include "source_n.cpp"
#endif
```

**Non-exported** `using` declarations are unnecessary if using
_implementation module units_. Instead, third-party modules can be
imported directly in _implementation module units_.

> **Review note — exports, macros, and source fragments.** The ABI-breaking
> skeleton still needs explicit exports for its public declarations. Treat the
> English `#if` as pseudocode. Any source fragment included into `module
> :private;` must be suitable for inclusion there. Keep prerequisites such as
> `<cassert>` in the global module fragment and named imports after the module
> declaration. `import std;` supplies standard declarations, while `<cassert>`
> supplies the `assert` macro. If you reuse class definitions in both variants,
> review `inline` explicitly. An in-class definition attached to a named module
> does not gain implicit inline status from its position in the class. [Member
> functions](https://timsong-cpp.github.io/cppwp/std23/class.mfct)

#### Partial library dependencies providing modules

If the library has to mix the use of `include` and `import` in its
module, the primary goal is still the removal of duplicated declarations
in _translation units_ as much as possible.

**HINT:** If the imported modules provide headers to skip parsing their headers,
those should be included after the import:

```cpp
// a.cpp
import B;
int main()
{
    g<void>();
}

// b.cppm
export module B;
import :C;
export template <typename T> inline void g() noexcept
{
    return f<T>();
}

// c.cppm
module B:C;
template<typename> inline void f() noexcept {}
```

> **Review note — the example illustrates partition reachability.** It contains
> no header inclusion and therefore does not illustrate the preceding
> include-order hint. If a library supplies a header to accompany an import,
> follow that library's contract. A compatibility header in a Beman-style module
> installation may itself forward to an import. Its behavior depends on the
> configuration of the installed package.

The _internal partition unit_ `c.cppm` is not necessarily reachable by
`a.cpp` because `c.cppm` is not a _module interface unit_ and `a.cpp`
doesn't import `c.cppm`. This leaves it up to the compiler to decide if
`c.cppm` is reachable by `a.cpp` or not. Clang's behavior is that
indirectly imported _internal partition units_ are not reachable.

The suggested approach for using an _internal partition unit_ in Clang is
to only import them in the _implementation unit_.

> **Review note — keep exported templates independent of optional
> reachability.** Place the needed definition in `B`'s public interface unit, or
> put it in an interface partition reachable through `B`. Alternatively, place
> the implementation behind an out-of-line function when the consumer does not
> need its definition for template instantiation or constant evaluation. A
> consumer outside `B` cannot import `:C` directly.
> [Reachability](https://timsong-cpp.github.io/cppwp/std23/module.reach) ·
> [Import declarations](https://timsong-cpp.github.io/cppwp/std23/module.import)

## Module styles in existing projects

The examples below distinguish how declarations are attached from how public
names are exported.

| Project | Module style | Source |
| --- | --- | --- |
| {fmt} via my fmt-module | The default build attaches declarations to the named module and uses export macros. Defining `FMT_ATTACH_TO_GLOBAL_MODULE` enables the export extern-C++ style. The supplied CMake configuration leaves this macro disabled. | [Module interface](https://github.com/ClausKlein/fmt-module/blob/HEAD/module/fmt.cppm) · [CMake configuration](https://github.com/ClausKlein/fmt-module/blob/HEAD/CMakeLists.txt) |
| `magic_enum` | Includes its declaration headers inside `extern "C++"` for global-module attachment, then exports selected names through `using` declarations. | [Module interface](https://github.com/Neargye/magic_enum/blob/HEAD/module/magic_enum.cppm) |
| Boost | The Boost module guide recommends the ABI-breaking style. Library declarations are emitted in the named-module purview and public declarations are marked with export macros. | [Boost module guide](https://github.com/anarthal/boost-cmake/blob/e29bc2a5bd3493d353bf597610d4b32b5a11d0dc/modules.md) |
| Beman UTF View and Transform View | Both emit their declarations inside an export block in the named-module purview. This follows the ABI-breaking style, with compatibility headers that can forward to the module. | [UTF View interface](https://github.com/bemanproject/utf_view/blob/HEAD/include/beman/utf_view/utf_view.cppm) · [Transform View interface](https://github.com/bemanproject/transform_view/blob/HEAD/include/beman/transform_view/transform_view.cppm) |

## Notes about the used Beman `CXX_MODULES` concept

Beman `utf_view` and `transform_view` use Clang’s ABI-breaking style. Their
`.cppm` files include the headers that emit the library declarations inside an
export { ... } block after export module. Those declarations are attached to the
named module.

Their compatibility headers are a separate part of the design. In a
module-enabled installation, `#include <beman/utf_view/utf_view.hpp>` forwards
to `import beman.utf_view;`. This lets #include and import coexist in the same
consumer source because both reach the same module.

It gives no ABI guarantee between the separately built header-only and module
variants.

## A general requirement for `CXX_MODULES` should be

A module that claims compatibility with its existing headers must pass both
usage orders in a single translation unit: `#include` followed by `import`, and
`import` followed by `#include`. Each test must use the public API and compile and
link on every supported toolchain.
