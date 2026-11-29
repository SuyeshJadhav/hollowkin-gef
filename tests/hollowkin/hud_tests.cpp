#include "hollowkin_harness.hpp"
#include "scripted_draws.hpp"
#include "test_support.hpp"
#include <hollowkin/hud.hpp>
#include <hollowkin/sprites.hpp>

#include <set>

#define req(...) test::require((__VA_ARGS__), __FILE__ ": " #__VA_ARGS__)
using namespace hollowkin;
using namespace hollowkin_test;

namespace {
void labels() {
  req(draftRow(0, true, 1) == "> CINDREL FIRE HP 140 ATK 110 DEF 85 SPD 105 PICK 1");
  req(draftRow(5, false, 0) == "  MIMKIN NORMAL HP 170 ATK 90 DEF 90 SPD 95");
  req(moveRow(1, true) == "> EMBER LASH FIRE 80" &&
      moveRow(0, false) == "  QUICK TAP NORMAL 40 FIRST");
  req(nameLabel(4) == "CRAGGOL GROUND");
  for (int id = 0; id < kSpeciesCount; ++id)
    req(nameLabel(id).size() <= std::string_view("SPARKIT ELECTRIC").size());
  req(hpLabel(84, 140, true) == "HP 84/140 PSN" && hpLabel(160, 160, false) == "HP 160/160");
  req(poolLabel({true, 6, 6}) == "POOL KIN 6/6" && poolLabel({false, 6, SIZE_MAX}) == "HEAP KIN 6");
  req(poolLabel({true, 0, 6}) == "POOL KIN 0/6");
  req(barWidths(84, 140, 600) == std::pair{360, 240});
  req(barWidths(101, 140, 600) == std::pair{432, 168} &&
      barWidths(0, 140, 600) == std::pair{0, 600});
  req(outcomeBanner(Outcome::Draw) == "DRAW!" && outcomeBanner(Outcome::PlayerWins) == "YOU WIN!");
}

using Ids = std::set<engine::EntityId>;
Ids liveIds(const engine::Scene &s) {
  Ids ids;
  for (const auto &[id, transform] : s.transforms())
    ids.insert(id);
  return ids;
}
void checkScene(const engine::Scene &s, const Ids &ids) {
  req(liveIds(s) == ids);
  for (const auto &[id, text] : s.texts())
    req(ids.contains(id) && !text.val.empty());
  for (const auto &[id, a] : s.shapes()) {
    req(ids.contains(id) && a.size.x > 0 && a.size.y > 0);
    const auto pa = s.transform(id).position;
    for (const auto &[other, b] : s.shapes()) {
      if (other <= id)
        continue;
      const auto pb = s.transform(other).position;
      req(pa.x + a.size.x <= pb.x || pb.x + b.size.x <= pa.x || pa.y + a.size.y <= pb.y ||
          pb.y + b.size.y <= pa.y);
    }
  }
}
std::string textAt(const engine::Scene &s, int x, int y) {
  for (const auto &[id, text] : s.texts()) {
    const auto pos = s.transform(id).position;
    if (pos.x == x && pos.y == y)
      return text.val;
  }
  return {};
}
bool rect(const engine::Scene &s, int x, int y, int width, int height, engine::Color color) {
  for (const auto &[id, a] : s.shapes()) {
    const auto pos = s.transform(id).position;
    if (pos.x == x && pos.y == y && a.size.x == width && a.size.y == height &&
        a.color.r == color.r && a.color.g == color.g && a.color.b == color.b)
      return true;
  }
  return false;
}
void checkWorld(AllocationMode mode) {
  Harness h(mode,
            std::make_unique<ScriptedDraws>(std::initializer_list<int>{200, 38, 100, 0, 200, 0}));
  auto &w = h.world;
  auto &s = h.scene;
  const engine::Color fill{80, 200, 90}, missing{50, 50, 60};
  w.attachHud(s, 0);
  const auto ids = liveIds(s);
  req(ids.size() == 25 && std::as_const(s).all<HudBackground>().empty());
  const auto draft = [&] {
    checkScene(s, ids);
    req(s.texts().size() == 9 && s.shapes().size() == 0);
    req(textAt(s, 64, 24) == "HOLLOWKIN");
    req(textAt(s, 160, 640) == "> CINDREL FIRE HP 140 ATK 110 DEF 85 SPD 105");
    req(textAt(s, 760, 330).empty() && textAt(s, 1000, 640).empty());
  };
  draft();
  req(picksApi(h, {0, 1, 2}));
  checkScene(s, ids);
  req(s.texts().size() == 9 && s.shapes().size() == 4);
  req(textAt(s, 1500, 24) == (mode == AllocationMode::Pool ? "POOL KIN 6/6" : "HEAP KIN 6"));
  req(textAt(s, 160, 440) == "CINDREL FIRE" && textAt(s, 1160, 188) == "HP 150/150");
  req(textAt(s, 160, 640) == "> EMBER LASH FIRE 80");
  req(rect(s, 1100, 140, 40, 40, {70, 180, 70}) && rect(s, 100, 440, 40, 40, {230, 90, 40}));
  req(rect(s, 1160, 240, 600, 24, fill) && rect(s, 160, 540, 600, 24, fill));
  req(w.submitMove(0, h.tick));
  h.idle(90);
  checkScene(s, ids);
  req(rect(s, 1160, 240, 600, 24, fill));
  h.idle(1);
  checkScene(s, ids);
  req(rect(s, 1160, 240, 120, 24, fill) && rect(s, 1280, 240, 480, 24, missing));
  req(textAt(s, 1000, 736) == "THORNET LOST 120 HP");
  req(waitPhase(h, Phase::Choose));
  checkScene(s, ids);
  req(rect(s, 160, 540, 432, 24, fill) && rect(s, 592, 540, 168, 24, missing));
  req(textAt(s, 160, 488) == "HP 101/140 PSN");
  for (int slot : {1, 4, 5})
    w.events().raise(DamageDealt{{}, w.battleId(), w.turnId(), slot, 999, 2, false, false}, h.tick);
  h.tap(SC::SDL_SCANCODE_TAB);
  checkScene(s, ids);
  req(textAt(s, 160, 640).find("FAINTED") != std::string::npos);
  h.tap(SC::SDL_SCANCODE_RETURN);
  req(textAt(s, 64, 1000) == "CANNOT SWITCH");
  h.tap(SC::SDL_SCANCODE_ESCAPE);
  req(w.submitMove(0, h.tick));
  req(waitPhase(h, Phase::Result));
  checkScene(s, ids);
  req(textAt(s, 760, 330) == "YOU WIN!" && rect(s, 1160, 240, 600, 24, missing));
  req(textAt(s, 160, 640) == "PLAYER  CINDREL  HP 101/140");
  req(textAt(s, 160, 688) == "PLAYER  BROOKEL  HP 0/155 FAINTED");
  req(textAt(s, 160, 736) == "PLAYER  SPARKIT  HP 125/125");
  req(textAt(s, 160, 784) == "WARDEN  THORNET  HP 0/150 FAINTED");
  req(textAt(s, 160, 832) == "WARDEN  CRAGGOL  HP 0/160 FAINTED");
  req(textAt(s, 160, 880) == "WARDEN  MIMKIN  HP 0/170 FAINTED");
  h.tap(SC::SDL_SCANCODE_R);
  draft();
}
std::optional<engine::EntityId> spriteEntityAt(const engine::Scene &scene, glm::vec2 position) {
  for (const auto &[id, transform] : scene.transforms())
    if (transform.position == position)
      return id;
  return std::nullopt;
}

void checkBattleSprites() {
  Harness h(AllocationMode::Pool,
            std::make_unique<ScriptedDraws>(std::initializer_list<int>{255, 38, 255, 38}));
  auto &w = h.world;
  auto &s = h.scene;
  SpriteSet sprites{};
  for (int id = 0; id < kSpeciesCount; ++id) {
    sprites.front[id] = 10 + id;
    sprites.back[id] = 20 + id;
  }
  sprites.draftBackground = 0;
  sprites.battleBackground = 30;
  w.attachHud(s, 0, sprites);
  const auto ids = liveIds(s);
  const auto &backgrounds = std::as_const(s).all<HudBackground>();
  req(backgrounds.size() == 1);
  const auto background = backgrounds.begin()->first;
  const auto backgroundIs = [&](engine::TextureId texture) {
    const auto *component = s.get<HudBackground>(background);
    req(backgrounds.size() == 1 && component && component->texture == texture);
    req(s.transform(background).position == glm::vec2(0, 0));
    req(!s.getShape(background));
  };
  const auto player = spriteEntityAt(s, {576, 600});
  const auto warden = spriteEntityAt(s, {1452, 300});
  req(ids.size() == 28 && player && warden);
  const auto draft = [&] {
    req(w.phase() == Phase::Draft && s.shapes().empty());
    backgroundIs(0);
    checkScene(s, ids);
  };
  const auto hasTexture = [&](engine::EntityId id, engine::TextureId texture) {
    const auto *shape = s.getShape(id);
    return shape && shape->texture == texture && shape->size == glm::vec2(288, 288);
  };
  const auto damage = [&](int slot, int amount) {
    w.events().raise(DamageDealt{{}, w.battleId(), w.turnId(), slot, amount, 2, false, false},
                     h.tick);
    h.idle(1);
  };

  draft();
  req(picksApi(h, {0, 1, 4}));
  req(w.phase() == Phase::Choose && w.menu() == Menu::Moves);
  backgroundIs(30);
  req(hasTexture(*player, 20) && hasTexture(*warden, 12));
  checkScene(s, ids);
  damage(0, 100);
  req(w.submitMove(0, h.tick));
  h.idle(1);
  req(w.phase() == Phase::Resolve);
  backgroundIs(30);
  req(waitPhase(h, Phase::ForcedReplace));
  backgroundIs(30);
  req(!s.getShape(*player) && hasTexture(*warden, 12));
  req(rect(s, 100, 440, 40, 40, {230, 90, 40}));
  req(w.submitSwitch(2, h.tick));
  h.idle(1);
  req(w.phase() == Phase::Choose && hasTexture(*player, 24));

  h.tap(SC::SDL_SCANCODE_TAB);
  req(w.phase() == Phase::Choose && w.menu() == Menu::Party);
  backgroundIs(30);
  req(w.submitSwitch(1, h.tick));
  req(waitPhase(h, Phase::Choose));
  req(hasTexture(*player, 21));

  damage(1, w.combatant(1)->hp - 1);
  damage(3, 999);
  w.events().raise(TurnEnded{{}, w.battleId(), w.turnId()}, h.tick);
  h.idle(1);
  req(waitPhase(h, Phase::Choose) && hasTexture(*warden, 13));
  req(w.shown(Side::Player).hp == 1);
  req(hasTexture(*player, 21));
  damage(5, 999);
  damage(4, 999);
  req(waitPhase(h, Phase::Result) && w.outcome() == Outcome::PlayerWins);
  backgroundIs(30);
  req(hasTexture(*player, 21) && !s.getShape(*warden));
  checkScene(s, ids);

  for (int round = 0; round < 3; ++round) {
    h.tap(SC::SDL_SCANCODE_R);
    draft();
    req(picksApi(h, {5, 0, 2}));
    backgroundIs(30);
    req(hasTexture(*player, 25) && hasTexture(*warden, 11));
    checkScene(s, ids);
  }
}

void checkSpriteFallback() {
  Harness h;
  SpriteSet sprites{};
  sprites.front[3] = 0;
  sprites.draftBackground = 30;
  h.world.attachHud(h.scene, 0, sprites);
  const auto ids = liveIds(h.scene);
  const auto &backgrounds = std::as_const(h.scene).all<HudBackground>();
  req(backgrounds.size() == 1);
  const auto background = backgrounds.begin()->first;
  req(picksApi(h, {0, 1, 2}));
  req(backgrounds.empty());
  req(liveIds(h.scene) == ids);
  const auto player = spriteEntityAt(h.scene, {576, 600});
  const auto warden = spriteEntityAt(h.scene, {1452, 300});
  req(player && warden && !h.scene.getShape(*player));
  const auto *shape = h.scene.getShape(*warden);
  req(shape && shape->texture == 0 && h.scene.shapes().size() == 5);
  req(rect(h.scene, 100, 440, 40, 40, {230, 90, 40}));
  req(rect(h.scene, 1100, 140, 40, 40, {70, 180, 70}));
  h.tap(SC::SDL_SCANCODE_R);
  const auto *restored = h.scene.get<HudBackground>(background);
  req(backgrounds.size() == 1 && restored && restored->texture == 30);
  req(liveIds(h.scene) == ids);
}
} // namespace

int main() {
  return test::run([] {
    labels();
    checkWorld(AllocationMode::Pool);
    checkWorld(AllocationMode::Heap);
    checkBattleSprites();
    checkSpriteFallback();
  });
}
