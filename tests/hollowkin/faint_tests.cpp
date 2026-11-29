#include "hollowkin_harness.hpp"
#include "scripted_draws.hpp"
#include "test_support.hpp"

#include <algorithm>

#define req(...) test::require((__VA_ARGS__), __FILE__ ": " #__VA_ARGS__)
using namespace hollowkin;
using namespace hollowkin_test;
using Lines = std::vector<std::string>;

namespace {
Harness scripted(std::initializer_list<int> rolls) {
  return Harness(AllocationMode::Pool, std::make_unique<ScriptedDraws>(rolls));
}
void damage(Harness &h, int slot, int amount, bool poison = false) {
  auto &w = h.world;
  w.events().raise(DamageDealt{{},w.battleId(),w.turnId(),slot,amount,2,false,poison},h.tick);
  h.idle(1);
}
void settle(Harness &h) {
  for (int i = 0; i < 1000 && h.world.phase() == Phase::Resolve; ++i)
    h.idle(1);
}
void finishAt(Harness &h, std::int64_t lastReveal, Phase phase, const std::string &lastLine) {
  h.idle(static_cast<int>(lastReveal - h.tick));
  req(h.world.phase() == Phase::Resolve);
  h.idle(1);
  req(h.world.phase() == phase && h.world.revealedLog().back() == lastLine);
}
void forced() {
  auto h = scripted({255,38});
  auto &w = h.world;
  req(picksApi(h,{0,1,4}));
  damage(h,0,100);
  req(w.combatant(0)->hp == 40 && w.submitMove(0,h.tick));
  req(!w.submitSwitch(2,h.tick));
  h.idle(1);
  req(w.turnLog() == Lines{"SPARKIT USED ARC BOLT","CINDREL LOST 40 HP","CINDREL FAINTED!"});
  req(w.drawsConsumed() == 2);
  settle(h);
  req(w.phase() == Phase::ForcedReplace);
  req(!w.submitSwitch(0,h.tick) && !w.submitSwitch(3,h.tick));
  req(w.submitSwitch(2,h.tick));
  h.idle(1);
  req(w.turnLog().back() == "GO BURROWL!" && w.revealedLog().back() == "GO BURROWL!");
  req(w.phase() == Phase::Choose && w.turnId() == 1 && w.active(Side::Player) == 2);
  req(w.combatant(2)->hp == 160 && w.drawsConsumed() == 2);
}

void immediateWin() {
  auto h = scripted({200,0});
  auto &w = h.world;
  req(picksApi(h,{0,1,2}));
  damage(h,4,999);
  damage(h,5,999);
  damage(h,3,120);
  damage(h,0,0,true);
  const auto commitTick = h.tick;
  req(w.combatant(0)->poisoned && w.submitMove(0,commitTick));
  h.tick += 5;
  h.idle(1);
  req(w.turnLog() == Lines{"CINDREL USED EMBER LASH","IT IS SUPER EFFECTIVE!",
      "THORNET LOST 30 HP","THORNET FAINTED!","YOU WIN!"});
  req(w.outcome() == Outcome::PlayerWins && w.combatant(0)->hp == 140 && w.drawsConsumed() == 2);
  finishAt(h, commitTick + 150, Phase::Result, "YOU WIN!");
}

void poisonSettlement(bool lastPlayer, bool lastWarden, bool poisonPlayer) {
  auto h = scripted({});
  auto &w = h.world;
  req(picksApi(h,{3,0,1}));
  damage(h,1,999);
  damage(h,4,999);
  if (lastPlayer)
    damage(h,2,999);
  if (lastWarden)
    damage(h,5,999);
  if (poisonPlayer)
    damage(h,0,140,true);
  damage(h,3,115,true);
  const auto before = w.turnLog().size();
  const auto endTick = h.tick;
  w.events().raise(TurnEnded{{},w.battleId(),w.turnId()},endTick);
  h.tick += 5;
  h.idle(1);
  Lines expected;
  if (poisonPlayer)
    expected.push_back("THORNET LOST 10 HP TO POISON");
  expected.push_back("SPARKIT LOST 10 HP TO POISON");
  if (poisonPlayer)
    expected.push_back("THORNET FAINTED!");
  expected.push_back("SPARKIT FAINTED!");
  if (!lastWarden) {
    expected.push_back("THE WARDEN SENDS OUT MIMKIN!");
    req(w.active(Side::Warden) == 5 && w.combatant(5)->hp == 170 && !w.combatant(5)->poisoned);
    req(w.outcome() == Outcome::None);
  } else if (poisonPlayer && lastPlayer) {
    expected.push_back("BOTH SIDES FELL. DRAW!");
    req(w.outcome() == Outcome::Draw);
  } else {
    expected.push_back("YOU WIN!");
    req(w.outcome() == Outcome::PlayerWins && w.combatant(0)->hp == 150);
  }
  const auto lines = w.turnLog();
  req(Lines(lines.begin() + before, lines.end()) == expected && w.drawsConsumed() == 0);
  finishAt(h, endTick + 30 * static_cast<std::int64_t>(lines.size()),
           lastWarden ? Phase::Result : Phase::ForcedReplace, expected.back());
}
}

int main() {
  return test::run([] {
    forced();
    immediateWin();
    poisonSettlement(true,true,true);
    poisonSettlement(false,false,true);
    poisonSettlement(false,true,false);
  });
}
