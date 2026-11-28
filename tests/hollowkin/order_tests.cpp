#include <hollowkin/rules.hpp>
#include "scripted_draws.hpp"
#include "test_support.hpp"

#define req(...) test::require((__VA_ARGS__), __FILE__ ": " #__VA_ARGS__)

using namespace hollowkin;

int main() {
  return test::run([] {
    using hollowkin_test::ScriptedDraws;
    ScriptedDraws none{};
    req(firstMover({0,120}, {1,60}, none) == Side::Warden);
    req(firstMover({1,60}, {0,120}, none) == Side::Player);
    req(firstMover({0,105}, {0,75}, none) == Side::Player);
    req(firstMover({0,75}, {0,105}, none) == Side::Warden);
    req(none.requested.empty());
    ScriptedDraws heads{0}, tails{1};
    req(firstMover({0,100}, {0,100}, heads) == Side::Player);
    req(firstMover({1,90}, {1,90}, tails) == Side::Warden);
    req(heads.requested == std::vector<int>{2} && tails.requested == std::vector<int>{2});

    PartyView party{{140, 0, 125}, 0};
    req(!canSwitch(party, 0) && !canSwitch(party, 1) && canSwitch(party, 2));
    req(!canSwitch(party, -1) && !canSwitch(party, 3));
    req(firstLivingBench(party) == 2 && livingBench(party) == 1 && !exhausted(party));
    PartyView empty{{0, 0, 0}, 2};
    req(exhausted(empty) && firstLivingBench(empty) == -1);
    req(firstLivingBench({{0, 155, 125}, 0}) == 1);

    DraftState draft;
    req(!draft.pick(-1) && !draft.pick(6));
    req(draft.pick(0) && draft.pick(1) && !draft.pick(1) && draft.pick(2) && !draft.pick(3));
    req(draft.complete() && draft.count() == 3);
    req(draft.wardenParty() == Party{3,4,5} && draft.pickNumber(1) == 2 && draft.pickNumber(4) == 0);
    req(draft.undo() && draft.count() == 2 && draft.pickNumber(2) == 0 && draft.pick(4));
    draft.reset();
    req(draft.count() == 0 && !draft.undo());
    req(draft.pick(4) && draft.pick(0) && draft.pick(5));
    req(draft.playerParty() == Party{4,0,5} && draft.wardenParty() == Party{1,2,3});
  });
}
