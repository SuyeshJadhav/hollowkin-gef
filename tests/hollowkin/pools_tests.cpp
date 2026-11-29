#include "hollowkin_harness.hpp"
#include "test_support.hpp"

#include <limits>

#define req(...) test::require((__VA_ARGS__), __FILE__ ": " #__VA_ARGS__)

using namespace hollowkin;
using namespace hollowkin_test;

int main() {
  return test::run([] {
    const int base = BattleCombatant::instances();
    for (auto mode : {AllocationMode::Pool, AllocationMode::Heap}) {
      Harness h(mode);
      const auto &allocator = h.world.combatantAllocator();
      const bool pooled = mode == AllocationMode::Pool;
      req(h.world.phase() == Phase::Draft && h.world.battleId() == 1);
      req(allocator.size() == 0 && allocator.pooled() == pooled);
      req(allocator.capacity() == (pooled ? 6 : std::numeric_limits<std::size_t>::max()));
      req(!h.world.lockDraft(h.scene, h.tick));
      auto &draft = h.world.draft();
      req(draft.pick(0) && draft.pick(1) && draft.pick(2) && !draft.pick(3));
      req(allocator.size() == 0);
      req(h.world.lockDraft(h.scene, h.tick) && !h.world.lockDraft(h.scene, h.tick));
      req(allocator.size() == 6 && BattleCombatant::instances() == base + 6);
      req(allocator.full() == pooled);
      const int hp[] = {140, 155, 125, 150, 160, 170};
      for (int i = 0; i < kRosterSize; ++i) {
        const auto *member = h.world.combatant(i);
        req(member && member->slot == i && member->species == i);
        req(member->hp == hp[i] && member->maxHp == hp[i] && !member->poisoned);
      }
      req(h.world.active(Side::Player) == 0 && h.world.active(Side::Warden) == 3);
      req(h.world.phase() == Phase::Choose);
      const auto usage = h.world.poolUsage();
      req(usage.live == 6 && usage.pooled == pooled && usage.capacity == allocator.capacity());

      for (int i = 0; i < 3; ++i) {
        h.world.requestRestart();
        h.idle(1);
        req(allocator.size() == 0 && BattleCombatant::instances() == base);
        req(h.world.phase() == Phase::Draft && h.world.draft().count() == 0);
        req(h.world.battleId() == 2 + i && h.world.turnId() == 0);
        for (int slot = 0; slot < kRosterSize; ++slot)
          req(h.world.combatant(slot) == nullptr);
        req(picksApi(h, {4, 0, 5}));
        req(h.world.combatant(0)->species == 4 && h.world.combatant(3)->species == 1);
        req(allocator.size() == 6);
      }
    }
    req(BattleCombatant::instances() == base);

    {
      Harness h(AllocationMode::Heap);
      req(picksApi(h, {0, 1, 2}));
      req(h.world.submitMove(0, h.tick));
      h.idle(1);
      const auto opening = h.world.turnLog();
      const auto openingDraws = h.world.drawsConsumed();
      req(!opening.empty() && openingDraws > 0);
      h.world.start(h.scene, h.tick);
      req(h.world.combatantAllocator().size() == 0 && h.world.battleId() == 2);
      req(h.world.drawsConsumed() == 0);
      req(picksApi(h, {0, 1, 2}));
      req(h.world.submitMove(0, h.tick));
      h.idle(1);
      req(h.world.turnLog() == opening && h.world.drawsConsumed() == openingDraws);
    }
    req(BattleCombatant::instances() == base);

    auto rng = std::make_unique<Rng>(5489);
    auto *source = rng.get();
    Harness h(AllocationMode::Pool, std::move(rng), 37);
    const auto first = source->nextRaw();
    req(picksApi(h, {4, 0, 5}));
    h.step(K(SC::SDL_SCANCODE_R));
    req(h.world.phase() == Phase::Choose);
    h.world.events().raise(LogReveal{{}, h.world.battleId(), h.world.turnId(), 0}, h.tick + 30);
    h.idle(1);
    req(h.world.phase() == Phase::Draft && h.world.battleId() == 2);
    req(h.world.events().queued() == 1 && source->nextRaw() == first);
    h.idle(30);
    req(h.world.events().queued() == 0 && h.world.battleId() == 2);
    req(BattleCombatant::instances() == base);
  });
}
