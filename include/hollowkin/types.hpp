#pragma once

#include <array>
#include <cstdint>

namespace hollowkin {
enum class Element : std::uint8_t { Fire, Water, Electric, Grass, Ground, Normal };
enum class Side { Player, Warden };
enum class Phase { Draft, Choose, Resolve, ForcedReplace, Result };
enum class Menu { Moves, Party };
enum class Outcome { None, PlayerWins, WardenWins, Draw };
enum class AllocationMode { Pool, Heap };

inline constexpr int kLevel = 50, kSpeciesCount = 6, kPartySize = 3, kRosterSize = 6, kMoveCount = 7;
using Party = std::array<int, kPartySize>;
struct Config {
  std::int64_t logPaceTicks = 30;
};
} // namespace hollowkin
