// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef EXAMPLE_TEXT_SIZE_HPP
#define EXAMPLE_TEXT_SIZE_HPP

#include <cstddef>
#include <string_view>

namespace example {
[[nodiscard]] constexpr auto text_size(std::string_view text) noexcept
  -> std::size_t
{ return text.size(); }
} // namespace example

#endif
