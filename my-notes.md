# My personal notes

## I am wondering why `beman.utf_view` is not using the export-using interface?

`beman.utf_view` deliberately follows the Boost modules design. The [commit that
added module
support](https://github.com/bemanproject/utf_view/commit/399bfd85dfabf9f7b1905ef31bc4fe67d27719cb)
cites the Boost guide and describes how the same headers serve the header-only
build, the module interface, and consumers that still write `#include`.

The important detail is **when the headers are parsed**:

| Style | Where the headers emit declarations | How dependencies are supplied |
| --- | --- | --- |
| `utf_view` today | After `export module`, inside an export block | `import std;` and `import beman.transform_view;` are already in effect. |
| `export using` | In the global module fragment | The headers need their prerequisites while they are being parsed. An import after `export module` comes too late to supply them. |

With `export using`, `utf_view` could reuse its **textual header path**,
including the `transform_view` headers, then explicitly re-export names such as
`to_utf16`. That would preserve global-module attachment for those declarations
and could support a header-only `transform_view` dependency. It would also
require maintaining the export list and testing that imported users can
instantiate the public templates with all the declarations they need.
[Clang](https://clang.llvm.org/docs/StandardCPlusPlusModules.html?utm_source=chatgpt.com)

So **`export using` is a plausible alternative**, especially if preserving
declaration identity with the header build or using a header-only dependency is
the priority. The commit documents why the current layout works with modular
dependencies. It does not record an evaluation that ruled out `export using`.

----

## Which variant of the library is installed is pinned to the `config.hpp`

The interesting part is that `config.hpp` lets the headers **report how the
package was built**. It uses `__has_include` to look for `config_generated.hpp`.
If present, that generated file defines `BEMAN_UTF_VIEW_USE_MODULES()` as `1`
for the module build or `0` for the header build. If the generated file is
absent, the header falls back to `0`, so the source headers can also be used
directly without a CMake build. [Pinned
`config.hpp`](https://github.com/bemanproject/utf_view/blob/399bfd85dfabf9f7b1905ef31bc4fe67d27719cb/include/beman/utf_view/config.hpp)

That gives the public header two independent signals:

| Signal | What it tells the header |
| --- | --- |
| `BEMAN_UTF_VIEW_USE_MODULES()` | Which variant of the library it belongs to. |
| `BEMAN_UTF_VIEW_INCLUDED_FROM_INTERFACE_UNIT` | Whether the module interface is currently including it to emit the declarations. |

The distinction explains both of my tests. The smoke test can query the first
macro to adapt to either installation, but setting the CMake option to `OFF` in
the consumer leaves the installed generated header unchanged. The source-level
marker describes the package variant. CMake still needs matching exported
targets and module metadata to build its import graph.

## Problems with `module :private;`

### g++-16 does not support this!

```cpp
// Global module fragment. Keep the existing header declarations
// attached to the global module so they can be re-exported below.
module;
#include <example/text_size.hpp>

export module example.text_size;
import std;

export namespace example {
    // Re-export the existing header function.
    using ::example::text_size;

    // Public API. Importers can call this function.
    [[nodiscard]] auto
    total_text_size(std::span<const std::string_view> texts) noexcept
        -> std::size_t;
} // namespace example

static_assert(std::same_as<decltype(example::text_size("abc")), std::size_t>);

// Private module fragment. This .cppm is the module's sole unit.
module :private;

namespace example {
namespace {
    // Internal helper. The unnamed namespace gives it internal linkage.
    [[nodiscard]] auto my_intern_helper(std::string_view text) noexcept
        -> std::size_t
    {
        return text_size(text);
    }
} // namespace

// Definition of the public function declared above.
// Importers call it through the exported declaration.
auto total_text_size(std::span<const std::string_view> texts) noexcept
    -> std::size_t
{
    std::size_t total = 0;
    for (auto text : texts) {
        total += my_intern_helper(text);
    }
    return total;
}
} // namespace example
```

### A possible solution is current example project!

Each consumer can build its own BMI from the installed module interface. The
`inline total_text_size()` definition eliminates the out-of-line symbol that
failed to link across libc++ and libstdc++.

```bash
bash-5.3$ gmake distclean
rm -rf .cache build *.html compile_commands.json

bash-5.3$ gmake check-installed-version
cmake -S example -G Ninja -B build/check-installed-version \
  -D CMAKE_CXX_STANDARD=26 \
  -D CMAKE_SKIP_TEST_ALL_DEPENDENCY=OFF --fresh
-- The CXX compiler identification is Clang 23.1.2
-- Detecting CXX compiler ABI info
-- Detecting CXX compiler ABI info - done
-- Check for working CXX compiler:
    /usr/local/Cellar/llvm/23.1.2/bin/clang++-23 - skipped
-- Detecting CXX compile features
-- Detecting CXX compile features - done
-- Configuring done (3.2s)
-- Generating done (0.0s)
-- Build files have been written to:
    /Users/clausklein/Downloads/beman/build/check-installed-version
ninja -C build/check-installed-version test
ninja: Entering directory `build/check-installed-version'
[11/12] Running tests...
Test project /Users/clausklein/Downloads/beman/build/check-installed-version
    Start 1: example_test
1/1 Test #1: example_test .....................   Passed    0.32 sec

100% tests passed out of 1

Total Test time (real) =   0.70 sec

bash-5.3$ CXX=g++-16 gmake check-installed-version
cmake -S example -G Ninja -B build/check-installed-version \
  -D CMAKE_CXX_STANDARD=26 \
  -D CMAKE_SKIP_TEST_ALL_DEPENDENCY=OFF --fresh
-- The CXX compiler identification is GNU 16.2.0
-- Checking whether CXX compiler has -isysroot
-- Checking whether CXX compiler has -isysroot - yes
-- Checking whether CXX compiler supports OSX deployment target flag
-- Checking whether CXX compiler supports OSX deployment target flag - yes
-- Detecting CXX compiler ABI info
-- Detecting CXX compiler ABI info - done
-- Check for working CXX compiler: /usr/local/bin/g++-16 - skipped
-- Detecting CXX compile features
-- Detecting CXX compile features - done
-- Configuring done (7.9s)
-- Generating done (0.0s)
-- Build files have been written to:
    /Users/clausklein/Downloads/beman/build/check-installed-version
ninja -C build/check-installed-version test
ninja: Entering directory `build/check-installed-version'
[11/12] Running tests...
Test project /Users/clausklein/Downloads/beman/build/check-installed-version
    Start 1: example_test
1/1 Test #1: example_test .....................   Passed    0.63 sec

100% tests passed out of 1

Total Test time (real) =   0.73 sec
bash-5.3$
```
