#include "hollowkin_harness.hpp"
#include "test_support.hpp"
#include <hollowkin/data.hpp>
#include <hollowkin/hud.hpp>

#include <algorithm>

#define req(...) test::require((__VA_ARGS__), __FILE__ ": " #__VA_ARGS__)

using namespace hollowkin;
using namespace hollowkin_test;
using layout::Art;
using layout::Rect;

namespace {
glm::vec2 position(Rect rect) { return {rect.x * 1.5f, rect.y * 1.5f}; }
glm::vec2 size(Rect rect) { return {rect.w * 1.5f, rect.h * 1.5f}; }

UiSet fakeUi() {
  UiSet ui;
  for (std::size_t i = 0; i < ui.textures.size(); ++i)
    ui.textures[i] = 100 + i;
  return ui;
}

SpriteSet fakeSprites() {
  SpriteSet sprites{};
  for (int i = 0; i < kSpeciesCount; ++i) {
    sprites.front[i] = 10 + i;
    sprites.back[i] = 20 + i;
  }
  return sprites;
}

std::optional<engine::TextureId> panelAt(const engine::Scene &s, Rect rect) {
  for (const auto &[id, panel] : s.all<HudUnderlay>())
    if (s.transform(id).position == position(rect) && panel.size == size(rect))
      return panel.texture;
  return std::nullopt;
}

const engine::Shape *shapeAt(const engine::Scene &s, Rect rect) {
  for (const auto &[id, shape] : s.shapes())
    if (s.transform(id).position == position(rect) && shape.size == size(rect))
      return &shape;
  return nullptr;
}

const engine::Text *textAt(const engine::Scene &s, int x, int y) {
  for (const auto &[id, text] : s.texts())
    if (s.transform(id).position == position({x, y, 0, 0}))
      return &text;
  return nullptr;
}

void checkDraft(const UiSet &ui) {
  Harness h;
  const auto sprites = fakeSprites();
  const HudFonts fonts{3, 4, 5};
  h.world.attachHud(h.scene, fonts, sprites, ui);
  const auto count = h.scene.transforms().size();

  const auto verify = [&](int focused, Party picks) {
    req(h.world.phase() == Phase::Draft && h.world.cursor() == focused);
    req(h.scene.transforms().size() == count);
    req(panelAt(h.scene, layout::draftTitle) == ui[Art::DraftTitle]);
    req(panelAt(h.scene, layout::draftHint) == ui[Art::DraftHint]);
    req(panelAt(h.scene, layout::preview) == ui[Art::Preview]);
    const auto *preview = shapeAt(h.scene, layout::previewSprite);
    req(preview && preview->texture == sprites.front[focused]);
    const auto *previewName = textAt(h.scene, layout::previewSprite.x, layout::preview.y + 278);
    req(previewName && previewName->font == fonts.body && previewName->val == nameLabel(focused));
    for (int row = 0; row < kSpeciesCount; ++row) {
      const auto it = std::ranges::find(picks, row);
      const int pick = it == picks.end() ? 0 : int(it - picks.begin()) + 1;
      const auto style = row == focused ? (pick ? Art::CardPickedFocus : Art::CardFocus)
                                        : (pick ? Art::CardPicked : Art::Card);
      req(panelAt(h.scene, layout::cards[row]) == ui[style]);
      const auto *sprite = shapeAt(h.scene, layout::cardSprites[row]);
      req(sprite && sprite->texture == sprites.front[row]);
      const auto *badge = shapeAt(h.scene, layout::cardBadges[row]);
      if (pick) {
        constexpr Art badges[]{Art::Badge1, Art::Badge2, Art::Badge3};
        req(badge && badge->texture == ui[badges[pick - 1]]);
      } else
        req(!badge);
      const auto card = layout::cards[row];
      const auto *text = textAt(h.scene, card.x + 110, card.y + 28);
      req(text && text->font == fonts.small && text->val == draftRow(row, row == focused, pick));
    }
    for (int slot = 0; slot < kPartySize; ++slot) {
      const int species = picks[slot];
      const auto style = species < 0 ? Art::Slot : Art::SlotFilled;
      const auto rect = layout::slots[slot];
      req(panelAt(h.scene, rect) == ui[style]);
      const auto *sprite = shapeAt(h.scene, layout::slotSprites[slot]);
      const auto *name = textAt(h.scene, rect.x + 62, rect.y + 28);
      if (species < 0)
        req(!sprite && !name);
      else
        req(sprite && sprite->texture == sprites.front[species] && name &&
            name->val == hollowkin::species(species).name);
    }
  };

  verify(0, {-1, -1, -1});
  h.tap(SC::SDL_SCANCODE_DOWN);
  verify(1, {-1, -1, -1});
  draftKeys(h, {4, 1, 3});
  verify(3, {4, 1, 3});
  h.tap(SC::SDL_SCANCODE_ESCAPE);
  verify(3, {4, 1, -1});
  h.tap(SC::SDL_SCANCODE_RETURN);
  verify(3, {4, 1, 3});

  for (int round = 0; round < 3; ++round) {
    h.tap(SC::SDL_SCANCODE_RETURN);
    req(h.world.phase() == Phase::Choose);
    req(!panelAt(h.scene, layout::draftTitle) && !panelAt(h.scene, layout::preview));
    req(!shapeAt(h.scene, layout::previewSprite) && !shapeAt(h.scene, layout::cardBadges[4]));
    req(!textAt(h.scene, layout::previewSprite.x, layout::preview.y + 278));
    h.tap(SC::SDL_SCANCODE_R);
    verify(0, {-1, -1, -1});
    draftKeys(h, {0, 5, 2});
  }
}

void checkBattle() {
  Harness h;
  const auto ui = fakeUi();
  const auto sprites = fakeSprites();
  h.world.attachHud(h.scene, HudFonts{3, 4, 5}, sprites, ui);
  const auto entities = h.scene.transforms().size();

  const auto skin = [&](int side, int speciesId, Art type, bool alive) {
    const auto plate = layout::plates[side];
    req(panelAt(h.scene, plate) == ui[Art::Plate]);
    req(panelAt(h.scene, layout::barFrames[side]) == ui[Art::BarFrame]);
    req(panelAt(h.scene, layout::shadows[side]) == (alive ? ui[Art::Shadow] : std::nullopt));
    const auto *chip = shapeAt(h.scene, layout::plateChips[side]);
    req(chip && chip->texture == ui[type]);
    const auto *sprite = shapeAt(h.scene, layout::battleSprites[side]);
    if (alive)
      req(sprite && sprite->texture == (side == 0 ? sprites.back : sprites.front)[speciesId]);
    else
      req(!sprite);
    const auto *name = textAt(h.scene, plate.x + 46, plate.y + 16);
    req(name && name->val == nameLabel(speciesId));
  };
  const auto buttons = [&](int focus) {
    const auto &panels = std::as_const(h.scene).all<HudUnderlay>();
    int normal = 0, focused = 0;
    for (const auto &[id, panel] : panels) {
      normal += panel.texture == ui[Art::Button];
      focused += panel.texture == ui[Art::ButtonFocus];
    }
    req(normal == 1 && focused == 1);
    for (int i = 0; i < 2; ++i)
      req(panelAt(h.scene, layout::buttons[i]) == ui[i == focus ? Art::ButtonFocus : Art::Button]);
  };
  const auto damage = [&](int target, int amount) {
    h.world.events().raise(
        DamageDealt{{}, h.world.battleId(), h.world.turnId(), target, amount, 2, false, false},
        h.tick);
    h.idle(1);
    h.world.events().raise(TurnEnded{{}, h.world.battleId(), h.world.turnId()}, h.tick);
    h.idle(1);
  };
  const auto bar = [&](int hp, engine::Color expected) {
    req(h.world.shown(Side::Player).hp == hp);
    const auto rect = layout::bars[0];
    const auto [fill, missing] = barWidths(hp, 140, int(rect.w * 1.5f));
    const auto at = position(rect);
    const auto &shapes = h.scene.shapes();
    const auto isRect = [&](glm::vec2 pos, int width, engine::Color color) {
      return std::ranges::any_of(shapes, [&](const auto &entry) {
        const auto &[id, shape] = entry;
        return h.scene.transform(id).position == pos &&
               shape.size == glm::vec2(width, rect.h * 1.5f) && shape.color.r == color.r &&
               shape.color.g == color.g && shape.color.b == color.b;
      });
    };
    req(isRect(at, fill, expected));
    if (missing)
      req(isRect(at + glm::vec2(fill, 0), missing, {50, 50, 60}));
  };

  req(picksApi(h, {0, 1, 2}));
  req(h.world.phase() == Phase::Choose && h.world.menu() == Menu::Moves);
  req(panelAt(h.scene, layout::command) == ui[Art::Command]);
  req(panelAt(h.scene, layout::battleLog) == ui[Art::Log]);
  skin(0, 0, Art::Fire, true);
  skin(1, 3, Art::Grass, true);
  bar(140, {80, 200, 90});
  buttons(0);
  h.tap(SC::SDL_SCANCODE_DOWN);
  buttons(1);
  h.tap(SC::SDL_SCANCODE_TAB);
  req(h.world.menu() == Menu::Party);
  buttons(0);
  h.tap(SC::SDL_SCANCODE_DOWN);
  buttons(1);
  h.tap(SC::SDL_SCANCODE_ESCAPE);
  req(h.world.menu() == Menu::Moves);
  buttons(0);

  damage(0, 69);
  req(waitPhase(h, Phase::Choose));
  bar(71, {80, 200, 90});
  damage(0, 1);
  req(waitPhase(h, Phase::Choose));
  bar(70, {242, 193, 78});
  damage(0, 42);
  req(waitPhase(h, Phase::Choose));
  bar(28, {242, 193, 78});
  damage(0, 1);
  req(waitPhase(h, Phase::Choose));
  bar(27, {226, 83, 79});

  damage(0, 27);
  req(waitPhase(h, Phase::ForcedReplace));
  skin(0, 0, Art::Fire, false);
  buttons(0);
  h.tap(SC::SDL_SCANCODE_DOWN);
  buttons(1);
  h.tap(SC::SDL_SCANCODE_RETURN);
  req(waitPhase(h, Phase::Choose));
  skin(0, 2, Art::Electric, true);
  buttons(0);
  damage(3, 999);
  req(waitPhase(h, Phase::Choose));
  skin(1, 4, Art::Ground, true);
  buttons(0);
  req(h.scene.transforms().size() == entities);
  const auto *logLine =
      textAt(h.scene, layout::battleLog.x + 16, layout::battleLog.y + 14 + 3 * 37);
  req(logLine && logLine->val == "THE WARDEN SENDS OUT CRAGGOL!");

  h.tap(SC::SDL_SCANCODE_R);
  req(h.world.phase() == Phase::Draft && h.scene.transforms().size() == entities);
  for (std::size_t side = 0; side < layout::plates.size(); ++side) {
    req(!panelAt(h.scene, layout::plates[side]) && !panelAt(h.scene, layout::barFrames[side]));
    req(!panelAt(h.scene, layout::shadows[side]) && !shapeAt(h.scene, layout::battleSprites[side]));
    req(!shapeAt(h.scene, layout::plateChips[side]));
  }
  req(!panelAt(h.scene, layout::command) && !panelAt(h.scene, layout::battleLog));
  for (auto rect : layout::buttons)
    req(!panelAt(h.scene, rect));
  req(!textAt(h.scene, layout::battleLog.x + 16, layout::battleLog.y + 14 + 3 * 37));
}

void checkResult() {
  Harness h;
  const auto ui = fakeUi();
  const HudFonts fonts{3, 4, 5};
  h.world.attachHud(h.scene, fonts, fakeSprites(), ui);
  const auto entities = h.scene.transforms().size();
  const auto absent = [&] {
    req(!panelAt(h.scene, layout::resultBanner));
    req(!shapeAt(h.scene, layout::resultKey));
    req(std::ranges::none_of(h.scene.texts(), [](const auto &entry) {
      const auto &text = entry.second.val;
      return text == "YOU WIN!" || text == "PRESS" || text == "TO REDRAFT";
    }));
  };
  absent();
  req(picksApi(h, {0, 1, 2}));
  absent();
  for (int slot : {3, 4, 5})
    h.world.events().raise(
        DamageDealt{{}, h.world.battleId(), h.world.turnId(), slot, 999, 2, false, false}, h.tick);
  h.idle(1);
  req(h.world.phase() == Phase::Resolve);
  absent();
  req(waitPhase(h, Phase::Result));
  req(panelAt(h.scene, layout::resultBanner) == ui[Art::Result]);
  const auto *key = shapeAt(h.scene, layout::resultKey);
  req(key && key->texture == ui[Art::KeyR]);
  const auto bannerRect = layout::resultBanner;
  const auto *title = textAt(h.scene, bannerRect.x + (bannerRect.w - 124) / 2, bannerRect.y + 10);
  req(title && title->font == fonts.large && title->val == "YOU WIN!");
  const auto keyRect = layout::resultKey;
  const auto *press = textAt(h.scene, keyRect.x - 52, keyRect.y + 5);
  const auto *redraft = textAt(h.scene, keyRect.x + keyRect.w + 10, keyRect.y + 5);
  req(press && press->val == "PRESS" && redraft && redraft->val == "TO REDRAFT");

  h.tap(SC::SDL_SCANCODE_R);
  req(h.world.phase() == Phase::Draft && h.scene.transforms().size() == entities);
  req(!textAt(h.scene, keyRect.x - 52, keyRect.y + 5));
  absent();
}

void checkFallback() {
  Harness legacy, fallback;
  const auto sprites = fakeSprites();
  legacy.world.attachHud(legacy.scene, 3, sprites);
  fallback.world.attachHud(fallback.scene, HudFonts{3, 4, 5}, sprites, {});
  req(legacy.scene.transforms().size() == 27);
  req(fallback.scene.transforms().size() == legacy.scene.transforms().size());
  req(std::as_const(fallback.scene).all<HudUnderlay>().empty());
  req(fallback.scene.shapes().empty());
  req(fallback.scene.texts().size() == legacy.scene.texts().size());
  req(std::ranges::any_of(fallback.scene.texts(), [](const auto &entry) {
    return entry.second.font == 3 && entry.second.val == draftRow(0, true, 0);
  }));
}
} // namespace

int main() {
  return test::run([] {
    auto ui = fakeUi();
    checkDraft(ui);
    checkBattle();
    checkResult();
    checkFallback();
    ui.textures[static_cast<std::size_t>(Art::Preview)].reset();
    checkDraft(ui);
  });
}
