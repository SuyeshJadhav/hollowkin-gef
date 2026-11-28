#include <hollowkin/rules.hpp>
#include <hollowkin/rng.hpp>
#include <hollowkin/data.hpp>

#include <algorithm>

namespace hollowkin {
int computeDamage(const DamageInput &input) noexcept {
  if (input.effectX2 == 0)
    return 0;

  const std::int64_t level = input.level;
  const auto factor = 2 * level * (input.crit ? 2 : 1) / 5 + 2;
  auto damage = factor * input.power * input.attack / input.defence;
  damage = damage / 50 + 2;
  if (input.stab)
    damage = damage * 3 / 2;
  damage = damage * input.effectX2 / 2;
  damage = damage * input.roll / 255;
  return static_cast<int>(std::max<std::int64_t>(1, damage));
}

DamageInput makeDamageInput(int attackerSpecies, int moveId, int defenderSpecies, bool crit,
                            int roll) noexcept {
  const auto &attacker = species(attackerSpecies);
  const auto &defender = species(defenderSpecies);
  const auto &attack = move(moveId);
  return {kLevel, attack.power, attacker.attack, defender.defence, attack.type == attacker.type,
          effectivenessX2(attack.type, defender.type), crit, roll};
}

int estimateDamage(int attackerSpecies, int moveId, int defenderSpecies) noexcept {
  return computeDamage(makeDamageInput(attackerSpecies, moveId, defenderSpecies, false, 255));
}

int critThreshold(int speed) noexcept { return speed / 2; }
bool isCrit(int byte, int speed) noexcept { return byte < critThreshold(speed); }
int poisonTick(int maxHp) noexcept { return std::max(1, maxHp / 8); }

Side firstMover(MoveIntent player, MoveIntent warden, DrawSource &draws) {
  if (player.priority != warden.priority)
    return player.priority > warden.priority ? Side::Player : Side::Warden;
  if (player.speed != warden.speed)
    return player.speed > warden.speed ? Side::Player : Side::Warden;
  return draws.draw(2) == 0 ? Side::Player : Side::Warden;
}

bool canSwitch(const PartyView &party, int index) noexcept {
  return index >= 0 && index < kPartySize && index != party.active && party.hp[index] > 0;
}
int firstLivingBench(const PartyView &party) noexcept {
  for (int i = 0; i < kPartySize; ++i)
    if (canSwitch(party, i))
      return i;
  return -1;
}
int livingBench(const PartyView &party) noexcept {
  int living = 0;
  for (int i = 0; i < kPartySize; ++i)
    if (canSwitch(party, i))
      ++living;
  return living;
}
bool exhausted(const PartyView &party) noexcept {
  for (int hp : party.hp)
    if (hp > 0)
      return false;
  return true;
}

int DraftState::pickNumber(int species) const {
  for (int i = 0; i < count_; ++i)
    if (picks_[i] == species)
      return i + 1;
  return 0;
}
bool DraftState::pick(int species) {
  if (complete() || species < 0 || species >= kSpeciesCount || pickNumber(species) != 0)
    return false;
  picks_[count_++] = species;
  return true;
}
bool DraftState::undo() {
  if (count_ == 0)
    return false;
  picks_[--count_] = -1;
  return true;
}
Party DraftState::wardenParty() const {
  Party party{};
  int slot = 0;
  for (int id = 0; id < kSpeciesCount && slot < kPartySize; ++id)
    if (pickNumber(id) == 0)
      party[slot++] = id;
  return party;
}

int chooseWardenMove(int wardenSpecies, int playerVisibleSpecies) noexcept {
  const auto &moves = species(wardenSpecies).moves;
  const int signature = estimateDamage(wardenSpecies, moves[0], playerVisibleSpecies);
  const int quickTap = estimateDamage(wardenSpecies, moves[1], playerVisibleSpecies);
  return quickTap > signature ? 1 : 0;
}

EndOfTurn resolveEndOfTurn(SideSnapshot player, SideSnapshot warden) noexcept {
  const auto tick = [](SideSnapshot side) {
    return side.activeHp > 0 && side.activePoisoned ? poisonTick(side.activeMaxHp) : 0;
  };
  const int playerTick = tick(player);
  const int wardenTick = tick(warden);
  const bool playerDown = player.activeHp <= playerTick;
  const bool wardenDown = warden.activeHp <= wardenTick;
  const bool playerOut = playerDown && player.livingBench == 0;
  const bool wardenOut = wardenDown && warden.livingBench == 0;

  Outcome outcome = Outcome::None;
  if (playerOut && wardenOut)
    outcome = Outcome::Draw;
  else if (playerOut)
    outcome = Outcome::WardenWins;
  else if (wardenOut)
    outcome = Outcome::PlayerWins;

  return {playerTick, wardenTick, outcome, outcome == Outcome::None && playerDown,
          outcome == Outcome::None && wardenDown};
}
} // namespace hollowkin
