#include <hollowkin/rng.hpp>
#include <stdexcept>

namespace hollowkin {
namespace {
constexpr int maxDrawSize = 65536;
}

std::optional<std::uint32_t> acceptDraw(std::uint32_t raw, std::uint32_t n) noexcept {
  if (n == 0 || n > maxDrawSize)
    return std::nullopt;
  constexpr auto range = std::uint64_t{1} << 32;
  const auto limit = range - range % n;
  if (raw >= limit)
    return std::nullopt;
  return raw % n;
}

Rng::Rng(std::uint32_t seed) : seed_(seed), engine_(seed) {}
std::uint32_t Rng::nextRaw() { return engine_(); }
void Rng::restart() { engine_.seed(seed_); }
int Rng::draw(int n) {
  if (n < 1 || n > maxDrawSize)
    throw std::invalid_argument("Hollowkin draw size must be in [1, 65536]");
  for (;;) {
    if (auto result = acceptDraw(nextRaw(), n))
      return static_cast<int>(*result);
  }
}
} // namespace hollowkin
