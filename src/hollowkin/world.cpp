#include <hollowkin/world.hpp>
#include <hollowkin/data.hpp>

#include <engine/events/commonEvents.hpp>
#include <engine/log.hpp>
#include <stdexcept>
#include <utility>

namespace hollowkin {
namespace {
engine::memory::objectAllocator<BattleCombatant> makeAllocator(AllocationMode mode) {
  if (mode == AllocationMode::Pool)
    return engine::memory::objectAllocator<BattleCombatant>(kRosterSize);
  return {};
}
} // namespace

BattleWorld::BattleWorld(Config config, AllocationMode mode, std::uint32_t seed)
    : BattleWorld(config, mode, std::make_unique<Rng>(seed)) {}

BattleWorld::BattleWorld(Config config, AllocationMode mode, std::unique_ptr<DrawSource> draws)
    : config_(config), draws_(std::move(draws)), combatants_(makeAllocator(mode)) {
  if (!draws_)
    throw std::invalid_argument("BattleWorld needs a draw source");

  events_.subscribe<engine::events::inputEvent>(
      [this](const engine::events::inputEvent &event, engine::Scene &) {
        if (event.pressed && event.key == engine::SC::SDL_SCANCODE_R)
          requestRestart();
      });

  // Reserve each local event's single subscription while the turn and log handlers are stubs.
  const auto pending = [](const auto &, engine::Scene &) {};
  events_.subscribe<TurnCommitted>(pending);
  events_.subscribe<SwitchExecuted>(pending);
  events_.subscribe<MoveExecuted>(pending);
  events_.subscribe<DamageDealt>(pending);
  events_.subscribe<TurnEnded>(pending);
  events_.subscribe<BattleEnded>(pending);
  events_.subscribe<LogReveal>(pending);
}

BattleWorld::~BattleWorld() { releaseCombatants(); }

void BattleWorld::releaseCombatants() noexcept {
  for (auto &member : roster_) {
    combatants_.destroy(member);
    member = nullptr;
  }
}

void BattleWorld::openDraft() {
  releaseCombatants();
  draft_.reset();
  active_ = {-1, -1};
  phase_ = Phase::Draft;
  turnId_ = 0;
  restartPending_ = false;
  ++battleId_;
  engine::log::info("hollowkin: draft opened battle={}", battleId_);
}

void BattleWorld::start(engine::Scene &, std::int64_t) { openDraft(); }

bool BattleWorld::lockDraft(engine::Scene &, std::int64_t) {
  if (phase_ != Phase::Draft || !draft_.complete())
    return false;

  const Party player = draft_.playerParty();
  const Party warden = draft_.wardenParty();
  try {
    for (int slot = 0; slot < kRosterSize; ++slot) {
      if (combatants_.size() >= kRosterSize || combatants_.full())
        throw std::logic_error("BattleWorld: combatant roster is full");
      const int id = slot < kPartySize ? player[slot] : warden[slot - kPartySize];
      roster_[slot] = combatants_.create(slot, id);
    }
  } catch (...) {
    releaseCombatants();
    throw;
  }
  active_ = {0, kPartySize};
  phase_ = Phase::Choose;
  engine::log::info("hollowkin: draft locked player={},{},{} warden={},{},{} battle={}",
                    species(player[0]).name, species(player[1]).name, species(player[2]).name,
                    species(warden[0]).name, species(warden[1]).name, species(warden[2]).name,
                    battleId_);
  return true;
}

void BattleWorld::restartToDraft() {
  draws_->restart();
  openDraft();
  engine::log::info("hollowkin: restart to draft battle={}", battleId_);
}

void BattleWorld::step(engine::Scene &scene, const engine::KeyboardState &now,
                       const engine::KeyboardState &prev, std::int64_t tick, float) {
  if (std::exchange(restartPending_, false))
    restartToDraft();
  engine::events::raiseInputEvents(events_, now, prev, tick);
  events_.run(scene, tick);
}

const BattleCombatant *BattleWorld::combatant(int slot) const {
  return slot >= 0 && slot < kRosterSize ? roster_[slot] : nullptr;
}

PoolUsage BattleWorld::poolUsage() const {
  return {combatants_.pooled(), combatants_.size(), combatants_.capacity()};
}
} // namespace hollowkin
