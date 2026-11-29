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

void checkDraft() {
  Harness h;
  const auto ui = fakeUi();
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
    h.tap(SC::SDL_SCANCODE_R);
    verify(0, {-1, -1, -1});
    draftKeys(h, {0, 5, 2});
  }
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
    checkDraft();
    checkFallback();
  });
}
