#include <hollowkin/objects.hpp>
#include <hollowkin/data.hpp>

#include <atomic>

namespace hollowkin {
namespace {
std::atomic<int> liveCombatants{0};
}

BattleCombatant::BattleCombatant(int rosterSlot, int speciesId)
    : slot(rosterSlot), species(speciesId), hp(hollowkin::species(speciesId).hp), maxHp(hp) {
  ++liveCombatants;
}

BattleCombatant::~BattleCombatant() { --liveCombatants; }

int BattleCombatant::instances() noexcept { return liveCombatants.load(); }
} // namespace hollowkin
