module example.text_size;
import std;

namespace example {
auto total_text_size(std::span<const std::string_view> texts) noexcept
  -> std::size_t
{
  std::size_t total = 0;
  for (auto text : texts) {
    total += text_size(text);
  }
  return total;
}
} // namespace example
