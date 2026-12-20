module;
#include "text_size.hpp"

export module example.text_size;
import std;

export namespace example {
    using ::example::text_size;
}

static_assert(std::same_as<decltype(example::text_size("abc")), std::size_t>);
