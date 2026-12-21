module;
#include <example/text_size.hpp>

export module example.text_size;
import std;

export namespace example {
using ::example::text_size;
using ::example::total_text_size;
} // namespace example

static_assert(std::same_as<decltype(example::text_size("abc")), std::size_t>);
