#include <hollowkin/world.hpp>

namespace hollowkin {
PanelState BattleWorld::panel(Side side) const {
  const auto *c = combatant(active(side));
  return c ? PanelState{c->slot, c->hp, c->maxHp, c->poisoned} : PanelState{};
}

void BattleWorld::appendLine(std::string text) {
  transcript_.push_back(text);
  lines_.push_back({std::move(text), panel(Side::Player), panel(Side::Warden)});
}

std::vector<std::string> BattleWorld::turnLog() const {
  std::vector<std::string> text;
  for (const auto &line : lines_)
    text.push_back(line.text);
  return text;
}

void BattleWorld::showLine(const LogLine &line) {
  if (revealed_.size() == 4)
    revealed_.erase(revealed_.begin());
  revealed_.push_back(line.text);
}

void BattleWorld::finishTurn() {
  phase_ = nextPhase_;
}
} // namespace hollowkin
