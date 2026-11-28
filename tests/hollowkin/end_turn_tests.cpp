#include <hollowkin/rules.hpp>
#include "test_support.hpp"

#define req(...) test::require((__VA_ARGS__), __FILE__ ": " #__VA_ARGS__)

using namespace hollowkin;

int main() {
  return test::run([] {
    auto end = resolveEndOfTurn({10, 140, true, 0}, {15, 150, true, 0});
    req(end.playerTick == 17 && end.wardenTick == 18 && end.outcome == Outcome::Draw);
    req(!end.playerMustReplace && !end.wardenMustReplace);

    end = resolveEndOfTurn({10, 140, true, 0}, {50, 150, true, 0});
    req(end.outcome == Outcome::WardenWins && !end.playerMustReplace && !end.wardenMustReplace);
    end = resolveEndOfTurn({50, 140, true, 0}, {15, 150, true, 0});
    req(end.outcome == Outcome::PlayerWins && !end.playerMustReplace && !end.wardenMustReplace);
    end = resolveEndOfTurn({10, 140, true, 1}, {15, 150, true, 1});
    req(end.outcome == Outcome::None && end.playerMustReplace && end.wardenMustReplace);

    end = resolveEndOfTurn({0, 140, false, 1}, {150, 150, false, 2});
    req(end.outcome == Outcome::None && end.playerMustReplace && !end.wardenMustReplace);
    req(end.playerTick == 0 && end.wardenTick == 0);
    end = resolveEndOfTurn({100, 140, false, 2}, {100, 150, false, 2});
    req(end.outcome == Outcome::None && !end.playerMustReplace && !end.wardenMustReplace);
    req(end.playerTick == 0 && end.wardenTick == 0);

    end = resolveEndOfTurn({0, 140, true, 1}, {18, 150, true, 0});
    req(end.playerTick == 0 && end.wardenTick == 18 && end.outcome == Outcome::PlayerWins);
    req(!end.playerMustReplace && !end.wardenMustReplace);
  });
}
