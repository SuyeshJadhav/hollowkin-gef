#pragma once

#include <hollowkin/types.hpp>

namespace hollowkin {
struct DamageInput {
  int level, power, attack, defence;
  bool stab;
  int effectX2;
  bool crit;
  int roll;
};

int computeDamage(const DamageInput &input) noexcept;
DamageInput makeDamageInput(int attackerSpecies, int moveId, int defenderSpecies, bool crit,
                            int roll) noexcept;
int estimateDamage(int attackerSpecies, int moveId, int defenderSpecies) noexcept;
int critThreshold(int speed) noexcept;
bool isCrit(int byte, int speed) noexcept;
int poisonTick(int maxHp) noexcept;
} // namespace hollowkin
