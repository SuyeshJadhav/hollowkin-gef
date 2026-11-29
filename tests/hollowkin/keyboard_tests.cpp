#include "hollowkin_harness.hpp"
#include "test_support.hpp"

#define req(...) test::require((__VA_ARGS__), __FILE__ ": " #__VA_ARGS__)
using namespace hollowkin;
using namespace hollowkin_test;
using namespace engine::SC;

namespace {
void draftAndHold() {
  Harness h;
  auto &w = h.world;
  h.tap(SDL_SCANCODE_UP);
  req(w.cursor() == 0);
  for (int i = 0; i < 9; ++i)
    h.tap(SDL_SCANCODE_DOWN);
  req(w.cursor() == 5);
  h.tap(SDL_SCANCODE_RETURN);
  h.tap(SDL_SCANCODE_RETURN);
  req(w.draft().count() == 1 && w.draft().pickNumber(5) == 1);
  h.tap(SDL_SCANCODE_ESCAPE);
  req(w.draft().count() == 0 && w.draft().pickNumber(5) == 0);
  draftKeys(h, {0, 1, 2});
  req(w.phase() == Phase::Draft && w.draft().playerParty() == Party{0, 1, 2});
  h.hold({SDL_SCANCODE_RETURN}, 10);
  req(w.phase() == Phase::Choose && w.turnId() == 0 && w.poolUsage().live == 6);
  h.step(K());
  req(w.turnId() == 0 && w.cursor() == 0 && w.menu() == Menu::Moves);
}

void menus() {
  Harness h;
  auto &w = h.world;
  req(picksApi(h, {0, 1, 2}));
  w.events().raise(DamageDealt{{}, w.battleId(), w.turnId(), 1, 999, 2, false, false}, h.tick);
  h.idle(1);
  h.tap(SDL_SCANCODE_TAB);
  req(w.menu() == Menu::Party && w.cursor() == 0);
  h.tap(SDL_SCANCODE_RETURN);
  req(w.menu() == Menu::Party && w.phase() == Phase::Choose && w.turnId() == 0);
  req(w.switchRefused());
  h.tap(SDL_SCANCODE_ESCAPE);
  req(w.menu() == Menu::Moves && w.cursor() == 0 && !w.switchRefused());
  h.tap(SDL_SCANCODE_RETURN);
  req(w.phase() == Phase::Resolve && w.turnId() == 1);
  h.tap(SDL_SCANCODE_DOWN);
  h.tap(SDL_SCANCODE_TAB);
  h.tap(SDL_SCANCODE_RETURN);
  req(waitPhase(h, Phase::Choose));
  req(w.menu() == Menu::Moves && w.cursor() == 0 && w.turnId() == 1);
  h.tap(SDL_SCANCODE_TAB);
  h.tap(SDL_SCANCODE_DOWN);
  h.tap(SDL_SCANCODE_RETURN);
  req(w.active(Side::Player) == 2 && w.phase() == Phase::Resolve && w.turnId() == 2);
  h.step(K(SDL_SCANCODE_R));
  req(w.phase() == Phase::Resolve);
  h.step(K(SDL_SCANCODE_DOWN));
  req(w.phase() == Phase::Draft && w.menu() == Menu::Moves);
  req(w.cursor() == 1);
}

void forcedMenu() {
  Harness h;
  auto &w = h.world;
  req(picksApi(h, {0, 1, 4}));
  for (int slot : {0, 1})
    w.events().raise(DamageDealt{{}, w.battleId(), w.turnId(), slot, 999, 2, false, false}, h.tick);
  w.events().raise(TurnEnded{{}, w.battleId(), w.turnId()}, h.tick, kTurnEndPriority);
  h.idle(1);
  req(waitPhase(h, Phase::ForcedReplace));
  req(w.menu() == Menu::Party && w.cursor() == 1);
  h.tap(SDL_SCANCODE_ESCAPE);
  h.tap(SDL_SCANCODE_TAB);
  req(w.phase() == Phase::ForcedReplace && w.menu() == Menu::Party && w.cursor() == 1);
  h.tap(SDL_SCANCODE_RETURN);
  req(w.active(Side::Player) == 2 && w.phase() == Phase::Choose && w.turnId() == 0);
  req(w.menu() == Menu::Moves && w.cursor() == 0);
}

void fullDuel(AllocationMode mode) {
  Harness h(mode, 481);
  auto &w = h.world;
  draftKeys(h, {0, 1, 2});
  h.tap(SDL_SCANCODE_RETURN);
  req(w.phase() == Phase::Choose && w.poolUsage().live == 6);
  while (h.tick < 20000 && w.phase() != Phase::Result) {
    if (w.phase() == Phase::Choose || w.phase() == Phase::ForcedReplace)
      h.tap(SDL_SCANCODE_RETURN);
    else
      h.idle(1);
  }
  req(w.phase() == Phase::Result && w.outcome() != Outcome::None && w.drawsConsumed() > 0);
  h.step(K(SDL_SCANCODE_R));
  req(w.phase() == Phase::Result);
  h.step(K(SDL_SCANCODE_RETURN));
  req(w.phase() == Phase::Draft && w.poolUsage().live == 0);
  req(w.draft().count() == 1 && w.draft().pickNumber(0) == 1);
}

} // namespace

int main() {
  return test::run([] {
    draftAndHold();
    menus();
    forcedMenu();
    fullDuel(AllocationMode::Pool);
    fullDuel(AllocationMode::Heap);
  });
}
