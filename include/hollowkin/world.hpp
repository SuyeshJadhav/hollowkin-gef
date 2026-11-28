#pragma once

#include <hollowkin/events.hpp>
#include <hollowkin/objects.hpp>
#include <hollowkin/rng.hpp>
#include <hollowkin/rules.hpp>

#include <engine/events/eventManager.hpp>
#include <engine/memory/objectAllocator.hpp>
#include <memory>

namespace engine { class KeyboardState; }

namespace hollowkin {
class BattleWorld {
public:
  BattleWorld(Config config, AllocationMode mode, std::uint32_t seed);
  BattleWorld(Config config, AllocationMode mode, std::unique_ptr<DrawSource> draws);
  ~BattleWorld();
  BattleWorld(const BattleWorld &) = delete;
  BattleWorld &operator=(const BattleWorld &) = delete;
  BattleWorld(BattleWorld &&) = delete;
  BattleWorld &operator=(BattleWorld &&) = delete;

  void start(engine::Scene &scene, std::int64_t tick);
  void step(engine::Scene &scene, const engine::KeyboardState &now,
            const engine::KeyboardState &prev, std::int64_t tick, float dt);
  bool lockDraft(engine::Scene &scene, std::int64_t tick);
  void requestRestart() { restartPending_ = true; }

  DraftState &draft() { return draft_; }
  const DraftState &draft() const { return draft_; }
  Phase phase() const { return phase_; }
  int battleId() const { return battleId_; }
  int turnId() const { return turnId_; }
  int active(Side side) const { return active_[static_cast<std::size_t>(side)]; }
  const BattleCombatant *combatant(int slot) const;
  PoolUsage poolUsage() const;
  const engine::memory::objectAllocator<BattleCombatant> &combatantAllocator() const {
    return combatants_;
  }
  engine::events::eventManager &events() { return events_; }

private:
  void openDraft();
  void restartToDraft();
  void releaseCombatants() noexcept;

  Config config_;
  std::unique_ptr<DrawSource> draws_;
  engine::events::eventManager events_;
  engine::memory::objectAllocator<BattleCombatant> combatants_;
  std::array<BattleCombatant *, kRosterSize> roster_{};
  std::array<int, 2> active_{-1, -1};
  DraftState draft_;
  Phase phase_ = Phase::Draft;
  int battleId_ = 0, turnId_ = 0;
  bool restartPending_ = false;
};
} // namespace hollowkin
