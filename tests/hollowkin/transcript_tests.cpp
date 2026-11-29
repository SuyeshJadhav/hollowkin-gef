#include "hollowkin_harness.hpp"
#include "test_support.hpp"

#include <algorithm>
#include <array>
#include <string>
#include <vector>

#define req(...) test::require((__VA_ARGS__), __FILE__ ": " #__VA_ARGS__)

using namespace hollowkin;
using namespace hollowkin_test;

namespace {
constexpr Outcome kGoldenOutcome = Outcome::PlayerWins;
constexpr int kGoldenTurns = 9;
constexpr int kGoldenDraws = 28;
constexpr char kGoldenLastLine[] = "YOU WIN!";

struct Duel {
  std::vector<std::string> transcript;
  Outcome outcome;
  int turns;
  int draws;
  std::array<int, kRosterSize> hp;

  bool operator==(const Duel &) const = default;
};

void playTurns(Harness &h, int limit, int idleBeforeCommit) {
  auto &world = h.world;
  while (world.phase() != Phase::Result && world.turnId() < limit) {
    const int turn = world.turnId();
    h.idle(idleBeforeCommit);
    if (world.phase() == Phase::ForcedReplace) {
      PartyView player{{}, world.active(Side::Player)};
      for (int slot = 0; slot < kPartySize; ++slot)
        player.hp[slot] = world.combatant(slot)->hp;
      req(world.submitSwitch(firstLivingBench(player), h.tick));
      h.idle(1);
    }
    req(world.phase() == Phase::Choose && world.turnId() == turn);
    req(world.submitMove(0, h.tick));
    req(world.turnId() == turn + 1);
    h.idle(1);
    for (int i = 0; i < 2000 && world.phase() == Phase::Resolve; ++i)
      h.idle(1);
    req(world.phase() != Phase::Resolve);
  }
}

Duel playDuel(AllocationMode mode, std::int64_t startTick, int idleBeforeCommit,
              bool restart = false) {
  Harness h(mode, 481, startTick);
  auto &world = h.world;
  req(picksApi(h, {0, 1, 2}));
  if (restart) {
    playTurns(h, 2, idleBeforeCommit);
    req(world.turnId() == 2 && world.drawsConsumed() > 0);
    h.tap(SC::SDL_SCANCODE_R);
    req(world.phase() == Phase::Draft && world.turnId() == 0);
    req(world.battleTranscript().empty() && world.drawsConsumed() == 0);
    req(picksApi(h, {0, 1, 2}));
  }

  playTurns(h, 60, idleBeforeCommit);
  req(world.phase() == Phase::Result && world.outcome() != Outcome::None);
  Duel result{world.battleTranscript(), world.outcome(), world.turnId(),
              world.drawsConsumed(), {}};
  for (int slot = 0; slot < kRosterSize; ++slot)
    result.hp[slot] = world.combatant(slot)->hp;

  const auto hits = std::ranges::count_if(result.transcript, [](const std::string &line) {
    return line.find(" LOST ") != std::string::npos && !line.ends_with("TO POISON");
  });
  req(hits > 0 && result.draws == 2 * hits);
  return result;
}

void checkRedrafts(AllocationMode mode, int baseline) {
  Harness h(mode);
  req(picksApi(h, {0, 1, 2}));
  for (int i = 0; i < 3; ++i) {
    req(BattleCombatant::instances() == baseline + kRosterSize);
    h.tap(SC::SDL_SCANCODE_R);
    req(h.world.phase() == Phase::Draft && BattleCombatant::instances() == baseline);
    req(picksApi(h, {0, 1, 2}));
  }
}
} // namespace

int main() {
  return test::run([] {
    const int baseline = BattleCombatant::instances();
    const Duel golden = playDuel(AllocationMode::Pool, 0, 0);
    req(golden == playDuel(AllocationMode::Heap, 0, 0));
    req(golden == playDuel(AllocationMode::Pool, 37, 45));
    req(golden == playDuel(AllocationMode::Heap, 1, 7));
    req(golden == playDuel(AllocationMode::Pool, 0, 0, true));
    req(golden.outcome == kGoldenOutcome);
    req(golden.turns == kGoldenTurns);
    req(golden.draws == kGoldenDraws);
    req(golden.transcript.back() == kGoldenLastLine);
    req(BattleCombatant::instances() == baseline);
    for (auto mode : {AllocationMode::Pool, AllocationMode::Heap}) {
      checkRedrafts(mode, baseline);
      req(BattleCombatant::instances() == baseline);
    }
  });
}
