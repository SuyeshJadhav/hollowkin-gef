#include "hollowkin_harness.hpp"
#include "scripted_draws.hpp"
#include "test_support.hpp"

#define req(...) test::require((__VA_ARGS__), __FILE__ ": " #__VA_ARGS__)
using namespace hollowkin;
using namespace hollowkin_test;
using Lines = std::vector<std::string>;

namespace {
Harness scripted(std::int64_t start) {
  return Harness(
      AllocationMode::Pool,
      std::make_unique<ScriptedDraws>(std::initializer_list<int>{200, 38, 100, 0, 200, 38, 100, 0}),
      start);
}
void commit(Harness &h) {
  req(picksApi(h, {0, 1, 2}));
  req(h.world.submitMove(0, h.tick));
}
Lines paced(int start, int delay, int dispatchDelay = 0) {
  auto h = scripted(start);
  h.idle(delay);
  commit(h);
  // Simulate skipping ticks before the queued turn is first dispatched.
  h.tick += dispatchDelay;
  auto &w = h.world;
  const Lines expected{"CINDREL USED EMBER LASH",  "IT IS SUPER EFFECTIVE!",
                       "THORNET LOST 120 HP",      "THORNET USED VENOM THORN",
                       "IT IS NOT VERY EFFECTIVE", "CINDREL LOST 22 HP",
                       "CINDREL WAS POISONED!",    "CINDREL LOST 17 HP TO POISON"};
  for (int offset = dispatchDelay; offset <= 240; ++offset) {
    h.idle(1);
    const int count = offset / 30;
    req(w.revealedLog() ==
        Lines(expected.begin() + std::max(0, count - 4), expected.begin() + count));
    req(w.shown(Side::Warden).hp == (offset < 90 ? 150 : 30));
    req(w.shown(Side::Player).hp == (offset < 180 ? 140 : offset < 240 ? 118 : 101));
    req(w.shown(Side::Player).poisoned == (offset >= 210));
    req(w.phase() == (offset < 240 ? Phase::Resolve : Phase::Choose));
    req(w.drawsConsumed() == 4);
  }
  req(w.turnLog() == expected && w.battleTranscript() == expected);
  req(w.combatant(3)->hp == 30 && w.combatant(0)->hp == 101);
  return w.turnLog();
}

void stale(bool redraft) {
  auto h = scripted(73);
  auto &w = h.world;
  const auto a = h.tick;
  commit(h);
  h.idle(5);
  if (redraft)
    w.requestRestart();
  else
    h.tap(SC::SDL_SCANCODE_R);
  while (h.tick < a + 10)
    h.idle(1);
  req(w.phase() == Phase::Draft && w.revealedLog().empty() && w.battleTranscript().empty());
  req(w.drawsConsumed() == 0 && w.shown(Side::Player).slot == -1);
  if (redraft)
    commit(h);
  for (int offset = 10; offset <= 250; ++offset) {
    h.idle(1);
    if (!redraft) {
      req(w.phase() == Phase::Draft && w.revealedLog().empty());
      continue;
    }
    if (offset < 40)
      req(w.revealedLog().empty());
    if (offset == 40)
      req(w.revealedLog() == Lines{"CINDREL USED EMBER LASH"});
    req(w.phase() == (offset < 250 ? Phase::Resolve : Phase::Choose));
  }
}

void previousTurnReveal() {
  auto h = scripted(0);
  auto &w = h.world;
  commit(h);
  req(waitPhase(h, Phase::Choose));
  const int previousTurn = w.turnId();
  const auto visible = w.revealedLog();

  req(w.submitMove(0, h.tick));
  h.idle(1);
  req(w.turnId() == previousTurn + 1 && w.turnLog().size() == 6);
  // Index 5 is valid in both turns and would finish the current turn early.
  w.events().raise(LogReveal{{}, w.battleId(), previousTurn, 5}, h.tick);
  h.idle(1);
  req(w.revealedLog() == visible);
  req(w.phase() == Phase::Resolve && w.shown(Side::Warden).hp == 30);
  h.idle(29);
  req(w.revealedLog().back() == "CINDREL USED EMBER LASH");
}

void enterOnFinalReveal() {
  auto h = scripted(0);
  auto &w = h.world;
  commit(h);
  h.idle(1);
  const auto log = w.turnLog();
  const int turn = w.turnId();
  const int draws = w.drawsConsumed();
  const auto finalReveal = static_cast<int>(log.size() * Config{}.logPaceTicks);
  h.idle(finalReveal - 1);
  req(w.phase() == Phase::Resolve);
  req(w.revealedLog().back() == log[log.size() - 2]);

  h.step(K(SC::SDL_SCANCODE_RETURN));
  req(w.turnId() == turn);
  req(w.phase() == Phase::Choose && w.menu() == Menu::Moves && w.cursor() == 0);
  req(w.revealedLog().back() == log.back());
  req(w.turnLog() == log && w.drawsConsumed() == draws);

  // Supply a fresh press edge on the following tick.
  w.step(h.scene, K(SC::SDL_SCANCODE_RETURN), K(), h.tick, 1.f / 60.f);
  req(w.phase() == Phase::Resolve && w.turnId() == turn + 1);
}
} // namespace

int main() {
  return test::run([] {
    const auto reference = paced(0, 0);
    for (int start : {0, 1, 2})
      for (int delay : {0, 17})
        req(paced(start, delay) == reference);
    req(paced(100, 0, 5) == reference);
    req(paced(100, 0, 35) == reference);
    stale(true);
    stale(false);
    previousTurnReveal();
    enterOnFinalReveal();
  });
}
