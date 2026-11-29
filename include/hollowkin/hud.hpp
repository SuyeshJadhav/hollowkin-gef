#pragma once

#include <hollowkin/objects.hpp>
#include <hollowkin/sprites.hpp>
#include <hollowkin/types.hpp>

#include <engine/renderTypes.hpp>
#include <glm/vec2.hpp>
#include <string_view>
#include <utility>

namespace engine {
class Scene;
}

namespace hollowkin {
class BattleWorld;

std::string draftRow(int id, bool cursor, int pick);
std::string moveRow(int moveId, bool cursor);
std::string partyRow(std::string_view name, int hp, int maxHp, bool poisoned, bool cursor);
std::string nameLabel(int id);
std::string hpLabel(int hp, int maxHp, bool poisoned);
std::string poolLabel(PoolUsage usage);
std::string outcomeBanner(Outcome outcome);
std::string hintLabel(Phase phase, Menu menu, bool draftComplete);
std::string resultRow(int id, int hp, int maxHp, Side side);
std::pair<int, int> barWidths(int hp, int maxHp, int width);

struct PanelIds {
  engine::EntityId swatch, name, hp, fill, missing;
  std::optional<engine::EntityId> sprite;
};

struct HudBackground {
  engine::TextureId texture;
};

struct HudUnderlay {
  engine::TextureId texture;
  glm::vec2 size;
  bool detail = false;
};

struct HudFonts {
  engine::FontId body;
  engine::FontId small = body;
  engine::FontId large = body;
};

struct DraftCardIds {
  engine::EntityId panel, sprite, chip, badge;
};

struct DraftSlotIds {
  engine::EntityId panel, sprite, name;
};

struct DraftUiIds {
  engine::EntityId title, preview, previewSprite, previewName, hint;
  std::array<DraftCardIds, kSpeciesCount> cards;
  std::array<DraftSlotIds, kPartySize> slots;
  std::array<engine::EntityId, 4> keys;
  std::array<engine::EntityId, 3> hintCaptions;
};

struct BattlePlateIds {
  engine::EntityId plate, frame, shadow;
};

struct BattleUiIds {
  engine::EntityId command, log;
  std::array<BattlePlateIds, 2> sides;
  std::array<engine::EntityId, layout::buttons.size()> buttons;
};

struct ResultUiIds {
  engine::EntityId panel, key, press, redraft;
};

struct HudIds {
  HudFonts fonts;
  engine::EntityId title, pool, hint, refusal, banner;
  std::array<PanelIds, 2> panels;
  SpriteSet sprites;
  std::array<engine::EntityId, kRosterSize> rows;
  std::array<engine::EntityId, 4> log;
  std::optional<engine::EntityId> background;
  UiSet ui;
  std::optional<DraftUiIds> draftUi;
  std::optional<BattleUiIds> battleUi;
  std::optional<ResultUiIds> resultUi;
};

HudIds createHud(engine::Scene &scene, HudFonts fonts, const SpriteSet &sprites = {},
                 const UiSet &ui = {});
void updateHud(engine::Scene &scene, const HudIds &ids, const BattleWorld &world);
} // namespace hollowkin
