#include "hollowkin_harness.hpp"
#include "scripted_draws.hpp"
#include "test_support.hpp"

#define req(...) test::require((__VA_ARGS__), __FILE__ ": " #__VA_ARGS__)
using namespace hollowkin;
using namespace hollowkin_test;
using Lines = std::vector<std::string>;

namespace {
void waitChoose(Harness &h) {
  for (int i = 0; i < 500 && h.world.phase() == Phase::Resolve; ++i)
    h.idle(1);
  req(h.world.phase() == Phase::Choose);
}

void fasterKo() {
  auto draws = std::make_unique<ScriptedDraws>(std::initializer_list<int>{200,38,100,0,200,0});
  auto *script = draws.get();
  Harness h(AllocationMode::Pool, std::move(draws));
  auto &w = h.world;
  req(picksApi(h, {0,1,2}));
  req(!w.submitMove(2,h.tick));
  req(!w.submitSwitch(1,h.tick));
  h.tap(SC::SDL_SCANCODE_TAB);
  req(!w.submitMove(0,h.tick));
  req(!w.submitSwitch(0,h.tick) && !w.submitSwitch(3,h.tick));
  req(w.turnId() == 0 && w.drawsConsumed() == 0 && w.events().queued() == 0);
  h.tap(SC::SDL_SCANCODE_ESCAPE);
  req(w.turnId() == 0 && w.submitMove(0,h.tick));
  req(!w.submitMove(1,h.tick) && !w.submitSwitch(1,h.tick) && w.turnId() == 1);
  h.idle(1);
  req(w.turnLog() == Lines{"CINDREL USED EMBER LASH","IT IS SUPER EFFECTIVE!",
      "THORNET LOST 120 HP","THORNET USED VENOM THORN","IT IS NOT VERY EFFECTIVE",
      "CINDREL LOST 22 HP","CINDREL WAS POISONED!","CINDREL LOST 17 HP TO POISON"});
  req(w.combatant(3)->hp == 30 && w.combatant(0)->hp == 101 && w.combatant(0)->poisoned);
  req(script->requested == std::vector<int>{256,39,256,39} && w.drawsConsumed() == 4);
  waitChoose(h);
  req(w.submitMove(0,h.tick));
  h.idle(1);
  req(w.turnLog() == Lines{"CINDREL USED EMBER LASH","IT IS SUPER EFFECTIVE!",
      "THORNET LOST 30 HP","THORNET FAINTED!","CINDREL LOST 17 HP TO POISON",
      "THE WARDEN SENDS OUT CRAGGOL!"});
  req(w.combatant(0)->hp == 84 && w.active(Side::Warden) == 4 && w.drawsConsumed() == 6);
}

Harness scripted() {
  return Harness(AllocationMode::Pool, std::make_unique<ScriptedDraws>(
      std::initializer_list<int>{255,38,255,38}));
}

void priority() {
  auto h = scripted();
  req(picksApi(h,{1,2,3}) && h.world.submitMove(1,h.tick));
  h.idle(1);
  req(h.world.turnLog() == Lines{"BROOKEL USED QUICK TAP","CINDREL LOST 21 HP",
      "CINDREL USED EMBER LASH","IT IS NOT VERY EFFECTIVE","BROOKEL LOST 28 HP"});
  req(h.world.combatant(3)->hp == 119 && h.world.combatant(0)->hp == 127);
}

void speedTie(int tick, int coin) {
  auto draws = std::make_unique<ScriptedDraws>(
      std::initializer_list<int>{coin, 255, 0, 255, 38});
  const auto *script = draws.get();
  Harness h(AllocationMode::Pool, std::move(draws), tick);
  auto &w = h.world;
  req(picksApi(h, {0, 1, 2}));

  // Legal drafts have distinct speeds. Mirror Cindrel in this fixture so the
  // TurnCommitted handler must break a real priority and speed tie.
  const auto &player = *w.combatant(w.active(Side::Player));
  auto &warden = *const_cast<BattleCombatant *>(w.combatant(w.active(Side::Warden)));
  warden.species = player.species;
  warden.hp = warden.maxHp = player.maxHp;
  req(w.submitMove(0, h.tick));
  h.idle(1);

  req(script->requested == std::vector<int>{2, 256, 39, 256, 39});
  // The first Ember Lash deals 29 HP with the low roll, the second deals 35.
  req(player.hp == (coin == 0 ? 105 : 111));
  req(warden.hp == (coin == 0 ? 111 : 105));
}

void immunity() {
  auto h = scripted();
  auto &w = h.world;
  req(picksApi(h,{0,1,4}));
  h.tap(SC::SDL_SCANCODE_TAB);
  req(w.submitSwitch(2,h.tick));
  h.idle(1);
  req(w.turnLog() == Lines{"COME BACK CINDREL! GO CRAGGOL!","SPARKIT USED ARC BOLT",
      "IT HAS NO EFFECT ON CRAGGOL"});
  req(w.drawsConsumed() == 0 && w.combatant(2)->hp == 160);
  waitChoose(h);
  req(w.submitMove(0,h.tick));
  h.idle(1);
  req(w.turnLog() == Lines{"SPARKIT USED QUICK TAP","CRAGGOL LOST 18 HP","CRAGGOL USED QUAKE SLAM",
      "IT IS SUPER EFFECTIVE!","SPARKIT LOST 125 HP","SPARKIT FAINTED!",
      "THE WARDEN SENDS OUT THORNET!"});
  req(w.active(Side::Warden) == 4);
}

void benchPoison() {
  auto h = scripted();
  auto &w = h.world;
  req(picksApi(h,{0,1,2}));
  h.tap(SC::SDL_SCANCODE_TAB);
  req(w.submitSwitch(1,h.tick));
  h.idle(1);
  req(w.turnLog() == Lines{"COME BACK CINDREL! GO BROOKEL!","THORNET USED VENOM THORN",
      "IT IS SUPER EFFECTIVE!","BROOKEL LOST 86 HP","BROOKEL WAS POISONED!",
      "BROOKEL LOST 19 HP TO POISON"});
  req(w.combatant(0)->hp == 140 && w.combatant(1)->hp == 50);
  waitChoose(h);
  h.tap(SC::SDL_SCANCODE_TAB);
  req(w.submitSwitch(0,h.tick));
  h.idle(1);
  req(w.turnLog() == Lines{"COME BACK BROOKEL! GO CINDREL!","THORNET USED VENOM THORN",
      "IT IS NOT VERY EFFECTIVE","CINDREL LOST 27 HP","CINDREL WAS POISONED!",
      "CINDREL LOST 17 HP TO POISON"});
  req(w.combatant(0)->hp == 96 && w.combatant(1)->hp == 50 && w.combatant(1)->poisoned);
}
}

int main() {
  return test::run([] {
    fasterKo();
    priority();
    for (int tick : {0, 1, 37, 82})
      for (int coin : {0, 1})
        speedTie(tick, coin);
    immunity();
    benchPoison();
  });
}
