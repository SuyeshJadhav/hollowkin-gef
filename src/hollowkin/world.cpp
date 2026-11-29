#include <hollowkin/world.hpp>
#include <hollowkin/data.hpp>

#include <engine/entity.hpp>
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

  events_.subscribe<engine::events::inputEvent>(
      [this](const auto &e, engine::Scene &scene) { onInput(e, scene); });

  const auto dispatch = [this](const auto &event, engine::Scene &) { on(event); };
  events_.subscribe<TurnCommitted>(dispatch);
  events_.subscribe<SwitchExecuted>(dispatch);
  events_.subscribe<MoveExecuted>(dispatch);
  events_.subscribe<DamageDealt>(dispatch);
  events_.subscribe<TurnEnded>(dispatch);
  events_.subscribe<BattleEnded>(dispatch);
  events_.subscribe<LogReveal>(dispatch);
}

BattleWorld::CountedDraws::CountedDraws(std::unique_ptr<DrawSource> source)
    : source_(std::move(source)) {
  if (!source_)
    throw std::invalid_argument("BattleWorld needs a draw source");
}

int BattleWorld::CountedDraws::draw(int n) {
  const int value = source_->draw(n);
  ++count;
  return value;
}

void BattleWorld::CountedDraws::restart() {
  source_->restart();
  count = 0;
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
  outcome_ = Outcome::None;
  lines_.clear();
  transcript_.clear();
  revealed_.clear();
  shown_ = {};
  active_ = {-1, -1};
  enterPhase(Phase::Draft);
  turnId_ = 0;
  restartPending_ = false;
  ++battleId_;
  engine::log::info("hollowkin: draft opened battle={}", battleId_);
}

void BattleWorld::attachHud(engine::Scene &scene, engine::FontId font, const SpriteSet &sprites) {
  attachHud(scene, HudFonts{font}, sprites);
}

void BattleWorld::attachHud(engine::Scene &scene, HudFonts fonts, const SpriteSet &sprites,
                            const UiSet &ui) {
  if (!hud_)
    hud_ = createHud(scene, fonts, sprites, ui);
  refreshHud(scene);
}

void BattleWorld::refreshHud(engine::Scene &scene) const {
  if (hud_)
    updateHud(scene, *hud_, *this);
}

void BattleWorld::start(engine::Scene &scene, std::int64_t) {
  if (battleId_ == 0)
    openDraft();
  else
    restartToDraft();
  refreshHud(scene);
}

bool BattleWorld::lockDraft(engine::Scene &scene, std::int64_t) {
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
  shown_ = {panel(Side::Player), panel(Side::Warden)};
  enterPhase(Phase::Choose);
  refreshHud(scene);
  engine::log::info("hollowkin: draft locked mode={} player={},{},{} warden={},{},{} battle={}",
                    combatants_.pooled() ? "pool" : "heap", species(player[0]).name,
                    species(player[1]).name, species(player[2]).name, species(warden[0]).name,
                    species(warden[1]).name, species(warden[2]).name, battleId_);
  if (hud_) {
    const auto hasSprite = [&](Side side) {
      const auto id = hud_->panels[static_cast<std::size_t>(side)].sprite;
      const auto *shape = id ? scene.getShape(*id) : nullptr;
      return shape && shape->texture.has_value();
    };
    engine::log::info("hollowkin: active sprites player={} warden={}", hasSprite(Side::Player),
                      hasSprite(Side::Warden));
  }
  return true;
}

void BattleWorld::restartToDraft() {
  draws_.restart();
  openDraft();
  engine::log::info("hollowkin: restart to draft battle={}", battleId_);
}

void BattleWorld::step(engine::Scene &scene, const engine::KeyboardState &now,
                       const engine::KeyboardState &prev, std::int64_t tick, float) {
  if (std::exchange(restartPending_, false))
    restartToDraft();
  phaseAtTickStart_ = phase_;
  engine::events::raiseInputEvents(events_, now, prev, tick);
  events_.run(scene, tick);
  refreshHud(scene);
}

const BattleCombatant *BattleWorld::combatant(int slot) const {
  return slot >= 0 && slot < kRosterSize ? roster_[slot] : nullptr;
}

PoolUsage BattleWorld::poolUsage() const {
  return {combatants_.pooled(), combatants_.size(), combatants_.capacity()};
}
} // namespace hollowkin
