# C++20/23 Modules – Quick Reference Cheat Sheet

## 1. Module unit layout

| Part | Introduced by | Purpose |
| --- | --- | --- |
| Global module fragment | `module;` | Optional. Put textual prerequisites and preprocessing directives here. |
| Module purview | `export module M;` or `module M;` | Starts at the named module declaration. Write the imports first. |
| Private module fragment | `module :private;` | Optional final fragment of the primary interface. If present, that interface must be the module’s only unit. |

A separate implementation unit is its own translation unit. Its `module M;` declaration implicitly imports the primary interface. [Module units][unit] · [Private module fragment][private]

## 2. Global module fragment and imports

Use `module;` before the textual includes and macro definitions needed by the interface. In portable C++20/23, write explicit named imports after the named module declaration. In a module unit, place imports and re-exports before ordinary declarations in the relevant declaration sequence. [Preprocessing rules][pre] · [Import declarations][import]

**`my_module.cppm`**

```cpp
module;
#include <cassert>

export module my.module;
import std;

export inline auto nonempty_size(std::string_view text) -> std::size_t
{
    assert(!text.empty());
    return text.size();
}
```

`import std;` requires C++23 standard library module support. It provides the standard C++ declarations. `<cassert>` provides the `assert` macro.

## 3. Includes and exports

- A textual include in the module purview can attach its declarations to the named module. An include alone does not export them. [Module attachment][unit] · [Export declarations][export]
- Export public declarations individually, or include suitable declaration-emitting headers in `export { ... }`. Such a header must expand to valid contents for the block. Among other restrictions, a forwarding `import` and a nested `export` cannot appear inside it. [Export declarations][export]
- Put legacy or platform prerequisites in the global module fragment when their declarations should stay in the global module. Use `import std;` for standard library declarations when the toolchain supports it.
- Ordinary macro definitions are preprocessing state. Importing a named module does not expose them. Header units have distinct macro rules and are outside this sheet. [Import declarations][import]

## 4. Header-only library with an export-using interface

The header provides a self-contained definition. The interface includes it in the global module fragment and makes the existing declaration visible through an exported using declaration. A larger wrapper needs an audit of declarations required by templates and specializations. [Clang’s export-using style][clang]

**`text_size.hpp`**

```cpp
#ifndef EXAMPLE_TEXT_SIZE_HPP
#define EXAMPLE_TEXT_SIZE_HPP

#include <cstddef>
#include <string_view>

namespace example {
    constexpr auto text_size(std::string_view text) noexcept -> std::size_t
    {
        return text.size();
    }
}

#endif
```

**`text_size.cppm`**

```cpp
module;
#include "text_size.hpp"

export module example.text_size;
import std;

export namespace example {
    using ::example::text_size;
}

static_assert(std::same_as<decltype(example::text_size("abc")), std::size_t>);
```

**`main.cpp`**

```cpp
import example.text_size;

auto main() -> int
{
    static_assert(example::text_size("abc") == 3);
    return 0;
}
```

The interface uses `import std;` for its type check. The header includes its own prerequisites because it must also work as a standalone header. A header consumer can include `"text_size.hpp"` in place of importing `example.text_size`.

## 5. Existing libraries with header and module variants

| Library | Module | Interface example |
| --- | --- | --- |
| Beman UTF View | `beman.utf_view` | [Imports `beman.transform_view` and `std`, then exports shared headers in the module purview][utf] |
| Beman Transform View | `beman.transform_view` | [Imports `std` and exports declarations from its shared header in the module purview][transform] |

Beman uses the module-attachment style Clang calls ABI-breaking. In a module-enabled installation, a public compatibility header can forward to the module. Use the separately built header variant for a toolchain without the required module support. [Clang’s transition guide][clang] · [UTF View public header][utf-header]

## 6. Quick rules

| Where | Rule |
| --- | --- |
| Before the module declaration | Introduce the optional global module fragment with `module;`, then put textual prerequisites there. |
| Immediately after the module declaration | Write `import` and `export import` before ordinary declarations. |
| In the interface body | Use `export` for public declarations. |
| At the end of a single-unit module | Use `module :private;` when the primary interface also contains private definitions. |

## Ceveats

Private module fragment is not supported by all compilers, e.g. g++-16!

Prefer header-only definitions for small helpers. See e.g.
[example/text_size.hpp](example/text_size.hpp)

## Glossary

| Term | Meaning |
| --- | --- |
| Translation unit | A source file and its included contents after preprocessing. |
| Global module fragment | The optional section before the named module declaration, introduced by `module;`. |
| Module purview | The portion beginning at the named module declaration. |
| Module interface | The declarations made available through the module’s exports. |
| Module interface unit | A unit whose named module declaration begins with `export module`. |
| Primary module interface unit | The interface unit whose module declaration has no partition suffix. |
| Internal partition unit | A unit declared as `module M:part;`, importable by other units of `M`. |
| Module implementation unit | A unit whose module declaration does not begin with `export`. A non-partition implementation unit implicitly imports the primary interface. |
| Private module fragment | The optional final fragment of the sole unit of a module, introduced by `module :private;`. |

[pre]: https://timsong-cpp.github.io/cppwp/std23/cpp.pre
[unit]: https://timsong-cpp.github.io/cppwp/std23/module.unit
[private]: https://timsong-cpp.github.io/cppwp/std23/module.private.frag
[import]: https://timsong-cpp.github.io/cppwp/std23/module.import
[export]: https://timsong-cpp.github.io/cppwp/std23/module.interface
[clang]: https://clang.llvm.org/docs/StandardCPlusPlusModules.html#transitioning-to-modules
[utf]: https://github.com/bemanproject/utf_view/blob/main/include/beman/utf_view/utf_view.cppm
[utf-header]: https://github.com/bemanproject/utf_view/blob/main/include/beman/utf_view/utf_view.hpp
[transform]: https://github.com/bemanproject/transform_view/blob/main/include/beman/transform_view/transform_view.cppm
