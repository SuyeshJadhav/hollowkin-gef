#pragma once

#include <hollowkin/objects.hpp>
#include <hollowkin/sprites.hpp>
#include <hollowkin/types.hpp>

#include <engine/renderTypes.hpp>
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

struct HudFonts {
  engine::FontId body;
  engine::FontId small = body;
  engine::FontId large = body;
};

struct HudIds {
  HudFonts fonts;
  engine::EntityId title, pool, hint, refusal, banner;
  std::array<PanelIds, 2> panels;
  SpriteSet sprites;
  std::array<engine::EntityId, kRosterSize> rows;
  std::array<engine::EntityId, 4> log;
  std::optional<engine::EntityId> background;
};

HudIds createHud(engine::Scene &scene, HudFonts fonts, const SpriteSet &sprites = {});
void updateHud(engine::Scene &scene, const HudIds &ids, const BattleWorld &world);
} // namespace hollowkin
