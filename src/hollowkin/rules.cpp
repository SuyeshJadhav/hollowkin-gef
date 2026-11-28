#include <hollowkin/rules.hpp>
#include <hollowkin/data.hpp>

#include <algorithm>

namespace hollowkin {
int computeDamage(const DamageInput &input) noexcept {
  if (input.effectX2 == 0)
    return 0;

  const std::int64_t level = input.level;
  const auto factor = 2 * level * (input.crit ? 2 : 1) / 5 + 2;
  auto damage = factor * input.power * input.attack / input.defence;
  damage = damage / 50 + 2;
  if (input.stab)
    damage = damage * 3 / 2;
  damage = damage * input.effectX2 / 2;
  damage = damage * input.roll / 255;
  return static_cast<int>(std::max<std::int64_t>(1, damage));
}

DamageInput makeDamageInput(int attackerSpecies, int moveId, int defenderSpecies, bool crit,
                            int roll) noexcept {
  const auto &attacker = species(attackerSpecies);
  const auto &defender = species(defenderSpecies);
  const auto &attack = move(moveId);
  return {kLevel, attack.power, attacker.attack, defender.defence, attack.type == attacker.type,
          effectivenessX2(attack.type, defender.type), crit, roll};
}

int estimateDamage(int attackerSpecies, int moveId, int defenderSpecies) noexcept {
  return computeDamage(makeDamageInput(attackerSpecies, moveId, defenderSpecies, false, 255));
}

int critThreshold(int speed) noexcept { return speed / 2; }
bool isCrit(int byte, int speed) noexcept { return byte < critThreshold(speed); }
int poisonTick(int maxHp) noexcept { return std::max(1, maxHp / 8); }
} // namespace hollowkin
