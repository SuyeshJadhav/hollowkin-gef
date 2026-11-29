#include <engine/events/commonEvents.hpp>
#include <hollowkin/world.hpp>

#include <algorithm>

namespace hollowkin {
int BattleWorld::benchSlot(int row) const {
  const int lead = active(Side::Player);
  if (lead < 0 || row < 0 || row >= kPartySize - 1)
    return -1;
  return row < lead ? row : row + 1;
}

void BattleWorld::openMenu(Menu menu) {
  menu_ = menu;
  cursor_ = 0;
  switchRefused_ = false;
}

void BattleWorld::enterPhase(Phase phase) {
  phase_ = phase;
  if (phase == Phase::ForcedReplace) {
    openMenu(Menu::Party);
    const int slot = firstLivingBench(party(Side::Player));
    cursor_ = slot > active(Side::Player) ? slot - 1 : slot;
  } else {
    openMenu(Menu::Moves);
  }
}

void BattleWorld::onInput(const engine::events::inputEvent &e, engine::Scene &scene) {
  using namespace engine::SC;
  if (!e.pressed)
    return;
  if (e.key == SDL_SCANCODE_R) {
    requestRestart();
    return;
  }
  // Queued events can open a menu before this tick's key presses are dispatched.
  if (phaseAtTickStart_ == Phase::Resolve || phaseAtTickStart_ == Phase::Result ||
      phase_ == Phase::Resolve || phase_ == Phase::Result)
    return;
  if (e.key == SDL_SCANCODE_UP || e.key == SDL_SCANCODE_DOWN) {
    const int rows = phase_ == Phase::Draft ? kSpeciesCount
                     : menu_ == Menu::Party ? kPartySize - 1
                                            : 2;
    cursor_ = std::clamp(cursor_ + (e.key == SDL_SCANCODE_DOWN ? 1 : -1), 0, rows - 1);
    switchRefused_ = false;
    return;
  }
  if (phase_ == Phase::Draft) {
    if (e.key == SDL_SCANCODE_ESCAPE)
      draft_.undo();
    if (e.key == SDL_SCANCODE_RETURN) {
      if (draft_.complete())
        lockDraft(scene, e.tick);
      else
        draft_.pick(cursor_);
    }
    return;
  }
  if (phase_ == Phase::Choose && e.key == SDL_SCANCODE_TAB) {
    openMenu(menu_ == Menu::Moves ? Menu::Party : Menu::Moves);
  } else if (phase_ == Phase::Choose && e.key == SDL_SCANCODE_ESCAPE && menu_ == Menu::Party) {
    openMenu(Menu::Moves);
  } else if (e.key == SDL_SCANCODE_RETURN) {
    if (menu_ == Menu::Moves)
      submitMove(cursor_, e.tick);
    else
      switchRefused_ = !submitSwitch(benchSlot(cursor_), e.tick);
  }
}
} // namespace hollowkin
