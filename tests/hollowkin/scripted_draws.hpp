#pragma once

#include <hollowkin/rng.hpp>
#include <cstddef>
#include <initializer_list>
#include <stdexcept>
#include <vector>

namespace hollowkin_test {
class ScriptedDraws final : public hollowkin::DrawSource {
public:
  ScriptedDraws(std::initializer_list<int> values) : values_(values) {}
  int draw(int n) override {
    requested.push_back(n);
    if (next_ == values_.size())
      throw std::runtime_error("Draw script exhausted");
    const int value = values_[next_++];
    if (value < 0 || value >= n)
      throw std::runtime_error("Scripted draw outside requested range");
    return value;
  }
  void restart() override {}
  std::vector<int> requested;

private:
  std::vector<int> values_;
  std::size_t next_ = 0;
};
} // namespace hollowkin_test
