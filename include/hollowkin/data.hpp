#pragma once

#include <hollowkin/types.hpp>
#include <string_view>

namespace hollowkin {
struct MoveData {
  std::string_view name;
  Element type;
  int power, priority;
  bool poisons;
};
struct SpeciesData {
  std::string_view name;
  Element type;
  int hp, attack, defence, speed;
  int moves[2];
};

const SpeciesData &species(int id);
const MoveData &move(int id);
int effectivenessX2(Element attack, Element defend) noexcept;
std::string_view elementName(Element element) noexcept;
} // namespace hollowkin
