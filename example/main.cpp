// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

import example.text_size;

auto main() -> int
{
    static_assert(example::text_size("abc") == 3);
    return 0;
}
