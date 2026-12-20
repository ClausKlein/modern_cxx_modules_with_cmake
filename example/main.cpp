// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

//
// only to test what happens if already included by other library headers
//
#include <example/text_size.hpp>
//
#include <cassert>

import std;

import example.text_size;

auto main(int argc, char** argv) -> int
{
  static_assert(example::text_size("abc") == 3);

  const auto texts = std::array{
    std::string_view{std::span{"0123456789"}},
    std::string_view{std::span{"ABC"}},
  };
  std::println("{}", example::total_text_size(texts));

  assert(example::total_text_size(texts) == 15);
  return 0;
}
