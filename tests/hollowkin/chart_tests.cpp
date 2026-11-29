#include <hollowkin/data.hpp>
#include "test_support.hpp"

#define req(...) test::require((__VA_ARGS__), __FILE__ ": " #__VA_ARGS__)

using namespace hollowkin;

int main() {
  return test::run([] {
    using enum Element;
    const int chart[6][6] = {
        {1,1,2,4,2,2}, {4,1,2,1,4,2}, {2,4,1,1,0,2},
        {1,4,2,1,4,2}, {4,2,4,1,2,2}, {2,2,2,2,2,2}};
    for (int a = 0; a < 6; ++a)
      for (int d = 0; d < 6; ++d)
        req(effectivenessX2(Element(a), Element(d)) == chart[a][d]);

    req(species(4).name == "CRAGGOL");

    const SpeciesData roster[] = {
        {"CINDREL", Fire, 140,110,85,105,{1,0}}, {"BROOKEL", Water, 155,95,105,80,{2,0}},
        {"SPARKIT", Electric, 125,100,80,120,{3,0}}, {"THORNET", Grass, 150,95,100,75,{4,0}},
        {"CRAGGOL", Ground, 160,105,110,60,{5,0}}, {"MIMKIN", Normal, 170,90,90,95,{6,0}}};
    for (int i = 0; i < 6; ++i) {
      const auto &s = species(i), &expected = roster[i];
      req(s.name == expected.name && s.type == expected.type && s.hp == expected.hp);
      req(s.attack == expected.attack && s.defence == expected.defence && s.speed == expected.speed);
      req(s.moves[0] == expected.moves[0] && s.moves[1] == expected.moves[1]);
    }
    const MoveData moves[] = {
        {"QUICK TAP", Normal,40,1,false}, {"EMBER LASH", Fire,80,0,false},
        {"TIDE RAM", Water,80,0,false}, {"ARC BOLT", Electric,80,0,false},
        {"VENOM THORN", Grass,70,0,true}, {"QUAKE SLAM", Ground,80,0,false},
        {"HOLLOW BITE", Normal,70,0,true}};
    for (int i = 0; i < 7; ++i) {
      const auto &m = move(i), &expected = moves[i];
      req(m.name == expected.name && m.type == expected.type && m.power == expected.power);
      req(m.priority == expected.priority && m.poisons == expected.poisons);
    }
    const std::string_view names[] = {"FIRE","WATER","ELECTRIC","GRASS","GROUND","NORMAL"};
    for (int i = 0; i < 6; ++i)
      req(elementName(Element(i)) == names[i]);
  });
}
