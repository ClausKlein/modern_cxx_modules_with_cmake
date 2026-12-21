// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef EXAMPLE_TEXT_SIZE_HPP
#define EXAMPLE_TEXT_SIZE_HPP

#include <cstddef>
#include <span>
#include <string_view>

namespace example {
[[nodiscard]] constexpr auto text_size(std::string_view text) noexcept
  -> std::size_t
{ return text.size(); }

[[nodiscard]] constexpr auto
total_text_size(std::span<const std::string_view> texts) noexcept -> std::size_t
{
  // As a teaching artifact it demonstrates "helper scoped to the function",
  const auto scoped_test_size = [](std::string_view text) noexcept {
    return text_size(text);
  };

  std::size_t total = 0;
  for (auto text : texts) {
    total += scoped_test_size(text);
  }
  return total;
}
} // namespace example

#endif
