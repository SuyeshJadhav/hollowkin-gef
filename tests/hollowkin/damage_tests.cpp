#include <hollowkin/rules.hpp>
#include "test_support.hpp"

#define req(...) test::require((__VA_ARGS__), __FILE__ ": " #__VA_ARGS__)

using namespace hollowkin;

int main() {
  return test::run([] {
    DamageInput oracle{50, 40, 100, 100, true, 4, false, 217};
    req(computeDamage(oracle) == 47);
    oracle.roll = 255;
    req(computeDamage(oracle) == 56);
    oracle.crit = true;
    req(computeDamage(oracle) == 104);
    oracle.roll = 217;
    req(computeDamage(oracle) == 88);
    req(computeDamage({50, 80, 100, 100, true, 0, true, 255}) == 0);
    req(computeDamage({50, 10, 10, 255, false, 1, false, 217}) == 1);
    // The initial product exceeds 32 bits, but the final damage fits.
    req(computeDamage({50, 10000, 10000, 10000, false, 2, false, 255}) == 4402);

    struct Matchup { int attacker, move, defender, low, high; bool crit = false; };
    const Matchup cases[] = {
        {4,5,2,122,144}, {4,5,2,229,270,true}, {2,3,1,88,104}, {0,1,1,23,28},
        {0,0,5,19,23}, {0,1,3,102,120}, {2,3,4,0,0,true}, {3,4,0,22,27},
        {3,4,1,73,86}, {4,5,1,46,55}, {2,3,0,54,64}, {2,0,4,15,18}};
    for (const auto &c : cases) {
      req(computeDamage(makeDamageInput(c.attacker, c.move, c.defender, c.crit, 217)) == c.low);
      req(computeDamage(makeDamageInput(c.attacker, c.move, c.defender, c.crit, 255)) == c.high);
      if (!c.crit)
        req(estimateDamage(c.attacker, c.move, c.defender) == c.high);
    }
    req(estimateDamage(1, 0, 0) == 21 && estimateDamage(0, 1, 2) == 75);
    req(critThreshold(100) == 50 && critThreshold(101) == 50 && critThreshold(75) == 37);
    req(isCrit(49, 100) && !isCrit(50, 100) && isCrit(49, 101) && !isCrit(50, 101));
    req(isCrit(36, 75) && !isCrit(37, 75) && !isCrit(0, 1));
    req(poisonTick(7) == 1 && poisonTick(8) == 1 && poisonTick(16) == 2);
    req(poisonTick(140) == 17 && poisonTick(170) == 21);
  });
}
