#pragma once

#include <hollowkin/types.hpp>
#include <engine/events/simpleEvent.hpp>

namespace hollowkin {
inline constexpr int kSwitchPriority = 10, kFirstMovePriority = 20, kSecondMovePriority = 30,
                     kTurnEndPriority = 90;

struct TurnCommitted : engine::events::simpleEvent {
  int battle, turn;
};
struct SwitchExecuted : engine::events::simpleEvent {
  int battle, turn;
  Side side;
  int toSlot;
  bool forced;
};
struct MoveExecuted : engine::events::simpleEvent {
  int battle, turn, actorSlot, moveId;
};
struct DamageDealt : engine::events::simpleEvent {
  int battle, turn, targetSlot, amount, effectX2;
  bool crit, poisons;
};
struct TurnEnded : engine::events::simpleEvent {
  int battle, turn;
};
struct BattleEnded : engine::events::simpleEvent {
  int battle;
  Outcome outcome;
};
struct LogReveal : engine::events::simpleEvent {
  int battle, turn, index;
};
} // namespace hollowkin
