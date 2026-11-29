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
  shown_ = {line.player, line.warden};
}

void BattleWorld::finishTurn(std::int64_t commitTick) {
  const int count = static_cast<int>(lines_.size());
  if (count == 0) {
    enterPhase(nextPhase_);
    return;
  }
  enterPhase(Phase::Resolve);
  for (int i = 0; i < count; ++i)
    events_.raise(LogReveal{{}, battleId_, turnId_, i},
                  commitTick + config_.logPaceTicks * (i + 1));
}

void BattleWorld::on(const LogReveal &e) {
  if (!current(e.battle, e.turn) || phase_ != Phase::Resolve ||
      e.index < 0 || static_cast<std::size_t>(e.index) >= lines_.size())
    return;
  showLine(lines_[e.index]);
  if (static_cast<std::size_t>(e.index + 1) == lines_.size())
    enterPhase(nextPhase_);
}
} // namespace hollowkin
