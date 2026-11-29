#include <hollowkin/world.hpp>
#include <hollowkin/data.hpp>
#include <algorithm>
#include <string>

namespace hollowkin {
namespace {
Side sideOf(int slot) { return slot < kPartySize ? Side::Player : Side::Warden; }
Side other(Side side) { return side == Side::Player ? Side::Warden : Side::Player; }
std::string name(const BattleCombatant &c) { return std::string(species(c.species).name); }
}

bool BattleWorld::current(int battle, int turn) const {
  return battle == battleId_ && turn == turnId_ && active(Side::Player) >= 0;
}

PartyView BattleWorld::party(Side side) const {
  const int base = side == Side::Player ? 0 : kPartySize;
  PartyView view{{}, active(side) - base};
  for (int i = 0; i < kPartySize; ++i)
    view.hp[i] = roster_[base + i]->hp;
  return view;
}

bool BattleWorld::submitMove(int slot, std::int64_t tick) {
  if (phase_ != Phase::Choose || menu_ != Menu::Moves || slot < 0 || slot >= 2)
    return false;
  commit(slot, false, tick);
  return true;
}

bool BattleWorld::submitSwitch(int slot, std::int64_t tick) {
  if (menu_ != Menu::Party || (phase_ != Phase::Choose && phase_ != Phase::ForcedReplace) ||
      !canSwitch(party(Side::Player), slot))
    return false;
  if (phase_ == Phase::ForcedReplace) {
    enterPhase(Phase::Resolve);
    events_.raise(SwitchExecuted{{}, battleId_, turnId_, Side::Player, slot, true},
                  tick, kSwitchPriority);
  } else {
    commit(slot, true, tick);
  }
  return true;
}

void BattleWorld::commit(int choice, bool switching, std::int64_t tick) {
  playerChoice_ = choice;
  switching_ = switching;
  const auto &p = *roster_[active(Side::Player)];
  const auto &w = *roster_[active(Side::Warden)];
  wardenMove_ = species(w.species).moves[chooseWardenMove(w.species, p.species)];
  ++turnId_;
  lines_.clear();
  enterPhase(Phase::Resolve);
  events_.raise(TurnCommitted{{}, battleId_, turnId_}, tick);
}

void BattleWorld::on(const TurnCommitted &e) {
  if (!current(e.battle, e.turn) || outcome_ != Outcome::None)
    return;
  const int p = active(Side::Player), w = active(Side::Warden);
  int wardenPriority = kFirstMovePriority;
  if (switching_) {
    events_.raise(SwitchExecuted{{}, e.battle, e.turn, Side::Player, playerChoice_, false},
                  e.tick, kSwitchPriority);
  } else {
    const auto &player = species(roster_[p]->species);
    const int moveId = player.moves[playerChoice_];
    const Side first = firstMover({move(moveId).priority, player.speed},
                                  {move(wardenMove_).priority, species(roster_[w]->species).speed},
                                  draws_);
    if (first == Side::Player)
      wardenPriority = kSecondMovePriority;
    events_.raise(MoveExecuted{{}, e.battle, e.turn, p, moveId}, e.tick,
                  first == Side::Player ? kFirstMovePriority : kSecondMovePriority);
  }
  events_.raise(MoveExecuted{{}, e.battle, e.turn, w, wardenMove_}, e.tick, wardenPriority);
  events_.raise(TurnEnded{{}, e.battle, e.turn}, e.tick, kTurnEndPriority);
}

void BattleWorld::on(const SwitchExecuted &e) {
  if (!current(e.battle, e.turn) || outcome_ != Outcome::None)
    return;
  const int base = e.side == Side::Player ? 0 : kPartySize;
  if (!canSwitch(party(e.side), e.toSlot - base))
    return;
  const std::string previous = name(*roster_[active(e.side)]);
  active_[static_cast<std::size_t>(e.side)] = e.toSlot;
  const auto incoming = name(*roster_[e.toSlot]) + "!";
  if (e.side == Side::Warden) {
    appendLine("THE WARDEN SENDS OUT " + incoming);
    finishTurn(e.tick);
  } else if (e.forced) {
    appendLine("GO " + incoming);
    showLine(lines_.back());
    enterPhase(Phase::Choose);
  } else {
    appendLine("COME BACK " + previous + "! GO " + incoming);
  }
}

void BattleWorld::on(const MoveExecuted &e) {
  if (!current(e.battle, e.turn) || outcome_ != Outcome::None)
    return;
  const Side side = sideOf(e.actorSlot);
  if (active(side) != e.actorSlot || roster_[e.actorSlot]->hp == 0)
    return;
  const auto &actor = *roster_[e.actorSlot];
  const auto &target = *roster_[active(other(side))];
  const auto &attack = move(e.moveId);
  appendLine(name(actor) + " USED " + std::string(attack.name));
  engine::log::info("hollowkin: move used {} {}", species(actor.species).name, attack.name);
  auto input = makeDamageInput(actor.species, e.moveId, target.species, false, 255);
  if (input.effectX2 == 0) {
    appendLine("IT HAS NO EFFECT ON " + name(target));
    return;
  }
  input.crit = isCrit(draws_.draw(256), species(actor.species).speed);
  input.roll = 217 + draws_.draw(39);
  events_.raise(DamageDealt{{}, e.battle, e.turn, target.slot, computeDamage(input),
                            input.effectX2, input.crit, attack.poisons}, e.tick, e.priority + 1);
}

void BattleWorld::on(const DamageDealt &e) {
  if (!current(e.battle, e.turn) || outcome_ != Outcome::None || !combatant(e.targetSlot))
    return;
  auto &target = *roster_[e.targetSlot];
  if (target.hp == 0)
    return;
  if (e.crit)
    appendLine("A CRITICAL HIT!");
  if (e.effectX2 == 4)
    appendLine("IT IS SUPER EFFECTIVE!");
  if (e.effectX2 == 1)
    appendLine("IT IS NOT VERY EFFECTIVE");
  const int lost = std::clamp(e.amount, 0, target.hp);
  target.hp -= lost;
  const auto who = name(target);
  appendLine(who + " LOST " + std::to_string(lost) + " HP");
  if (target.hp == 0) {
    appendLine(who + " FAINTED!");
    const Side side = sideOf(e.targetSlot);
    if (exhausted(party(side)))
      events_.raise(BattleEnded{{}, e.battle, side == Side::Player ? Outcome::WardenWins
                                                                : Outcome::PlayerWins},
                    e.tick, e.priority + 1);
  } else if (e.poisons && !target.poisoned) {
    target.poisoned = true;
    appendLine(who + " WAS POISONED!");
  }
}

void BattleWorld::on(const TurnEnded &e) {
  if (!current(e.battle, e.turn) || outcome_ != Outcome::None)
    return;
  const auto snapshot = [this](Side side) {
    const auto &c = *roster_[active(side)];
    return SideSnapshot{c.hp, c.maxHp, c.poisoned, livingBench(party(side))};
  };
  const auto end = resolveEndOfTurn(snapshot(Side::Player), snapshot(Side::Warden));
  const auto tickPoison = [this](Side side, int amount) {
    auto &c = *roster_[active(side)];
    if (amount > 0) {
      const int lost = std::min(c.hp, amount);
      c.hp -= lost;
      appendLine(name(c) + " LOST " + std::to_string(lost) + " HP TO POISON");
    }
  };
  tickPoison(Side::Player, end.playerTick);
  tickPoison(Side::Warden, end.wardenTick);
  for (Side side : {Side::Player, Side::Warden}) {
    const auto &c = *roster_[active(side)];
    if (c.hp == 0 && (side == Side::Player ? end.playerTick : end.wardenTick) > 0)
      appendLine(name(c) + " FAINTED!");
  }
  if (end.outcome != Outcome::None) {
    events_.raise(BattleEnded{{}, e.battle, end.outcome}, e.tick, e.priority + 1);
    return;
  }
  nextPhase_ = end.playerMustReplace ? Phase::ForcedReplace : Phase::Choose;
  if (end.wardenMustReplace) {
    const int slot = kPartySize + firstLivingBench(party(Side::Warden));
    events_.raise(SwitchExecuted{{}, e.battle, e.turn, Side::Warden, slot, true},
                  e.tick, e.priority + 1);
  } else {
    finishTurn(e.tick);
  }
}

void BattleWorld::on(const BattleEnded &e) {
  if (e.battle != battleId_ || outcome_ != Outcome::None)
    return;
  outcome_ = e.outcome;
  const char *result = outcome_ == Outcome::Draw ? "BOTH SIDES FELL. DRAW!" :
                       outcome_ == Outcome::PlayerWins ? "YOU WIN!" : "THE WARDEN WINS!";
  appendLine(result);
  engine::log::info("hollowkin: result {}", result);
  nextPhase_ = Phase::Result;
  finishTurn(e.tick);
}
} // namespace hollowkin
