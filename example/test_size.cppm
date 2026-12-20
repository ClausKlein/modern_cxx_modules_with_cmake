module;
#include <example/text_size.hpp>

export module example.text_size;
import std;

export namespace example {
using ::example::text_size;

// NOTE: module :private; interface only; static implemented!
[[nodiscard]] auto
total_text_size(std::span<const std::string_view> texts) noexcept
  -> std::size_t;
} // namespace example

static_assert(std::same_as<decltype(example::text_size("abc")), std::size_t>);
