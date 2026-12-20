// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <algorithm>
#include <string_view>
//
// only to test what happens if already included by other library headers
//
#include <beman/transform_view/transform_view.hpp>
#include <beman/utf_view/utf_view.hpp>

// to get BEMAN_UTF_VIEW_USE_MODULES()
#include <beman/utf_view/config.hpp>

#if BEMAN_UTF_VIEW_USE_MODULES()
import std;
import beman.utf_view;
#else
#error "should not happen!"
#endif

auto main() -> int
{
  constexpr std::u8string_view input = u8"A\U0001F642";
  constexpr std::u16string_view expected = u"A\U0001F642";
  return std::ranges::equal(input | beman::utf_view::to_utf16, expected) ? 0 : 1;
}
