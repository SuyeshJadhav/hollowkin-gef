#pragma once

#include <cstddef>
#include <string>

namespace hollowkin {
struct BattleCombatant {
  BattleCombatant(int slot, int species);
  ~BattleCombatant();
  BattleCombatant(const BattleCombatant &) = delete;
  BattleCombatant &operator=(const BattleCombatant &) = delete;

  int slot, species, hp, maxHp;
  bool poisoned = false;

  static int instances() noexcept;
};

struct PoolUsage {
  bool pooled;
  std::size_t live, capacity;
};
struct PanelState {
  int slot = -1, hp = 0, maxHp = 0;
  bool poisoned = false;
};
struct LogLine {
  std::string text;
  PanelState player, warden;
};
} // namespace hollowkin
