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

#### Either

```bash
bash-5.3$ gmake install-build-with-clang -n
CXX=clang++-23 CXXFLAGS=-stdlib=libc++ gmake GNUMAKEFLAGS= mostlyclean all install
gmake[1]: Entering directory '/Users/clausklein/Downloads/beman'
rm -rf .cache build *.html compile_commands.json
find . -name '*~' -delete
cmake --version
cmake -S . -B build -G Ninja -D CMAKE_CXX_STANDARD=26 \
  -D CMAKE_SKIP_TEST_ALL_DEPENDENCY=OFF \
  --log-level=VERBOSE \
  # --debug-find-pkg=beman.utf_view --debug-find-pkg=beman.transform_view \
  # -D BEMAN_UTF_VIEW_USE_MODULES=ON -D BEMAN_TRANSFORM_VIEW_USE_MODULES=ON \
  # XXX -D CMAKE_PROJECT_TOP_LEVEL_INCLUDES=/Users/clausklein/Downloads/beman/cmake/provide_dependency.cmake
ln -fs build/compile_commands.json .
cmake --build build
ctest --test-dir build --output-on-failure
ninja --version
ninja -C build install -v
gmake[1]: Leaving directory '/Users/clausklein/Downloads/beman'

CXX=g++-16 CXXFLAGS='' gmake GNUMAKEFLAGS= check-installed-version
gmake[1]: Entering directory '/Users/clausklein/Downloads/beman'
rm -rf .cache build *.html compile_commands.json
find . -name '*~' -delete
cmake -S example -G Ninja -B build/check-installed-version -D CMAKE_CXX_STANDARD=26 \
  -D CMAKE_SKIP_TEST_ALL_DEPENDENCY=OFF --fresh
ninja -C build/check-installed-version test
gmake[1]: Leaving directory '/Users/clausklein/Downloads/beman'
bash-5.3$
```

#### Or

```bash
bash-5.3$ gmake install-build-with-gcc -n
CXX=g++-16 CXXFLAGS='' gmake GNUMAKEFLAGS= mostlyclean all install
gmake[1]: Entering directory '/Users/clausklein/Downloads/beman'
rm -rf .cache build *.html compile_commands.json
find . -name '*~' -delete
cmake --version
cmake -S . -B build -G Ninja -D CMAKE_CXX_STANDARD=26 \
  -D CMAKE_SKIP_TEST_ALL_DEPENDENCY=OFF \
  --log-level=VERBOSE \
  # --debug-find-pkg=beman.utf_view --debug-find-pkg=beman.transform_view \
  # -D BEMAN_UTF_VIEW_USE_MODULES=ON -D BEMAN_TRANSFORM_VIEW_USE_MODULES=ON \
  # XXX -D CMAKE_PROJECT_TOP_LEVEL_INCLUDES=/Users/clausklein/Downloads/beman/cmake/provide_dependency.cmake
ln -fs build/compile_commands.json .
cmake --build build
ctest --test-dir build --output-on-failure
ninja --version
ninja -C build install -v
gmake[1]: Leaving directory '/Users/clausklein/Downloads/beman'

CXX=clang++-23 CXXFLAGS=-stdlib=libc++ gmake GNUMAKEFLAGS= check-installed-version
gmake[1]: Entering directory '/Users/clausklein/Downloads/beman'
rm -rf .cache build *.html compile_commands.json
find . -name '*~' -delete
cmake -S example -G Ninja -B build/check-installed-version -D CMAKE_CXX_STANDARD=26 \
  -D CMAKE_SKIP_TEST_ALL_DEPENDENCY=OFF --fresh
ninja -C build/check-installed-version test
gmake[1]: Leaving directory '/Users/clausklein/Downloads/beman'
bash-5.3$ 
```
