#pragma once

#include <cstdint>
#include <optional>
#include <random>

namespace hollowkin {
class DrawSource {
public:
  virtual ~DrawSource() = default;
  virtual int draw(int n) = 0;
  virtual void restart() = 0;
};

std::optional<std::uint32_t> acceptDraw(std::uint32_t raw, std::uint32_t n) noexcept;
class Rng final : public DrawSource {
public:
  explicit Rng(std::uint32_t seed = 481);
  std::uint32_t nextRaw();
  int draw(int n) override;
  void restart() override;

private:
  std::uint32_t seed_;
  std::mt19937 engine_;
};
} // namespace hollowkin
