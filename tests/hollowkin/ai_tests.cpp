#include <hollowkin/rules.hpp>
#include "test_support.hpp"

#define req(...) test::require((__VA_ARGS__), __FILE__ ": " #__VA_ARGS__)

using namespace hollowkin;

int main() {
  return test::run([] {
    for (int attacker = 0; attacker < kSpeciesCount; ++attacker) {
      for (int defender = 0; defender < kSpeciesCount; ++defender) {
        if (attacker == defender)
          continue;
        const int expected = attacker == 2 && defender == 4 ? 1 : 0;
        req(chooseWardenMove(attacker, defender) == expected);
      }
    }
  });
}
