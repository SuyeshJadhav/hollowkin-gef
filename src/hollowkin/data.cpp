#include <hollowkin/data.hpp>

namespace hollowkin {
namespace {
using enum Element;

constexpr std::array<SpeciesData, kSpeciesCount> speciesTable{{
    {"CINDREL", Fire,     140, 110,  85, 105, {1, 0}},
    {"BROOKEL", Water,    155,  95, 105,  80, {2, 0}},
    {"SPARKIT", Electric, 125, 100,  80, 120, {3, 0}},
    {"THORNET", Grass,    150,  95, 100,  75, {4, 0}},
    {"CRAGGOL", Ground,   160, 105, 110,  60, {5, 0}},
    {"MIMKIN",  Normal,   170,  90,  90,  95, {6, 0}},
}};
constexpr std::array<MoveData, kMoveCount> moveTable{{
    {"QUICK TAP",   Normal,   40, 1, false},
    {"EMBER LASH",  Fire,     80, 0, false},
    {"TIDE RAM",    Water,    80, 0, false},
    {"ARC BOLT",    Electric, 80, 0, false},
    {"VENOM THORN", Grass,    70, 0, true},
    {"QUAKE SLAM",  Ground,   80, 0, false},
    {"HOLLOW BITE", Normal,   70, 0, true},
}};
constexpr int chart[][6] = {
    {1, 1, 2, 4, 2, 2},
    {4, 1, 2, 1, 4, 2},
    {2, 4, 1, 1, 0, 2},
    {1, 4, 2, 1, 4, 2},
    {4, 2, 4, 1, 2, 2},
    {2, 2, 2, 2, 2, 2},
};
constexpr std::string_view names[] = {"FIRE", "WATER", "ELECTRIC", "GRASS", "GROUND", "NORMAL"};
} // namespace

const SpeciesData &species(int id) { return speciesTable.at(id); }
const MoveData &move(int id) { return moveTable.at(id); }
int effectivenessX2(Element attack, Element defend) noexcept {
  return chart[static_cast<int>(attack)][static_cast<int>(defend)];
}
std::string_view elementName(Element element) noexcept { return names[static_cast<int>(element)]; }
} // namespace hollowkin
