#pragma once

#include <hollowkin/types.hpp>

namespace hollowkin {
struct DamageInput {
  int level, power, attack, defence;
  bool stab;
  int effectX2;
  bool crit;
  int roll;
};

int computeDamage(const DamageInput &input) noexcept;
DamageInput makeDamageInput(int attackerSpecies, int moveId, int defenderSpecies, bool crit,
                            int roll) noexcept;
int estimateDamage(int attackerSpecies, int moveId, int defenderSpecies) noexcept;
int critThreshold(int speed) noexcept;
bool isCrit(int byte, int speed) noexcept;
int poisonTick(int maxHp) noexcept;

class DrawSource;
struct MoveIntent { int priority, speed; };
Side firstMover(MoveIntent player, MoveIntent warden, DrawSource &draws);

struct PartyView {
  int hp[kPartySize];
  int active;
};
bool canSwitch(const PartyView &party, int index) noexcept;
int firstLivingBench(const PartyView &party) noexcept;
int livingBench(const PartyView &party) noexcept;
bool exhausted(const PartyView &party) noexcept;

class DraftState {
public:
  bool pick(int species);
  bool undo();
  bool complete() const { return count_ == kPartySize; }
  int count() const { return count_; }
  int pickNumber(int species) const;
  Party playerParty() const { return picks_; }
  Party wardenParty() const;
  void reset() { *this = DraftState{}; }

private:
  Party picks_{-1, -1, -1};
  int count_ = 0;
};

int chooseWardenMove(int wardenSpecies, int playerVisibleSpecies) noexcept;

struct SideSnapshot {
  int activeHp, activeMaxHp;
  bool activePoisoned;
  int livingBench;
};

struct EndOfTurn {
  int playerTick, wardenTick;
  Outcome outcome;
  bool playerMustReplace, wardenMustReplace;
};
EndOfTurn resolveEndOfTurn(SideSnapshot player, SideSnapshot warden) noexcept;
} // namespace hollowkin
