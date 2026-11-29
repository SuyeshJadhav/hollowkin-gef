#include <engine/entity.hpp>
#include <fmt/format.h>
#include <hollowkin/data.hpp>
#include <hollowkin/hud.hpp>
#include <hollowkin/world.hpp>

#include <algorithm>

namespace hollowkin {
namespace {
using layout::Art;
using layout::Rect;

constexpr std::array kDraftKeys{Art::KeyUp, Art::KeyDown, Art::KeyEnter, Art::KeyEsc};
constexpr std::array kPickBadges{Art::Badge1, Art::Badge2, Art::Badge3};
constexpr std::array kTypeChips{Art::Fire,  Art::Water,  Art::Electric,
                                Art::Grass, Art::Ground, Art::Normal};

const char *marker(bool selected) { return selected ? "> " : "  "; }

constexpr engine::Color kText{235, 235, 235}, kFill{80, 200, 90}, kMissing{50, 50, 60};
constexpr engine::Color kLowHp{226, 83, 79}, kMidHp{242, 193, 78};
constexpr engine::Color kElementColors[] = {{230, 90, 40}, {60, 120, 230}, {240, 210, 40},
                                            {70, 180, 70}, {170, 120, 60}, {180, 180, 180}};
constexpr std::array kLegacySprites{Rect{384, 400, 192, 192}, Rect{968, 200, 192, 192}};

void setText(engine::Scene &scene, engine::EntityId id, engine::FontId font, std::string value) {
  if (value.empty())
    scene.removeText(id);
  else if (auto *text = scene.getText(id)) {
    text->val = std::move(value);
    text->font = font;
  } else
    scene.addText(id, {std::move(value), font, kText});
}

void setRect(engine::Scene &scene, engine::EntityId id, int width, int height,
             engine::Color color) {
  if (width == 0)
    scene.removeShape(id);
  else
    scene.addShape(id,
                   {{static_cast<float>(width), static_cast<float>(height)}, color, std::nullopt});
}

// Layout coordinates are window pixels. The app uses a 1920x1080 logical frame.
void moveTo(engine::Scene &scene, engine::EntityId id, int x, int y) {
  scene.transform(id).position = {x * 1.5f, y * 1.5f};
}

void setUnderlay(engine::Scene &scene, engine::EntityId id, Rect rect,
                 std::optional<engine::TextureId> texture, bool detail = false) {
  if (texture) {
    moveTo(scene, id, rect.x, rect.y);
    scene.add(id, HudUnderlay{*texture, {rect.w * 1.5f, rect.h * 1.5f}, detail});
  } else
    scene.remove<HudUnderlay>(id);
}

void setTexture(engine::Scene &scene, engine::EntityId id, Rect rect,
                std::optional<engine::TextureId> texture) {
  if (texture) {
    moveTo(scene, id, rect.x, rect.y);
    scene.addShape(id, {{rect.w * 1.5f, rect.h * 1.5f}, {}, texture});
  } else
    scene.removeShape(id);
}

bool hasArt(const UiSet &ui, Art first, Art last) {
  return std::any_of(ui.textures.begin() + static_cast<std::size_t>(first),
                     ui.textures.begin() + static_cast<std::size_t>(last) + 1,
                     [](auto texture) { return texture.has_value(); });
}

void updateDraftUi(engine::Scene &scene, const HudIds &ids, const BattleWorld &world, bool active,
                   bool cardsVisible, bool keycapsVisible) {
  const auto &draft = *ids.draftUi;
  const auto &ui = ids.ui;
  const auto art = [&](Art image) { return active ? ui[image] : std::nullopt; };
  setUnderlay(scene, draft.title, layout::draftTitle, art(Art::DraftTitle));
  setUnderlay(scene, draft.hint, layout::draftHint, art(Art::DraftHint));

  for (int row = 0; row < kSpeciesCount; ++row) {
    const auto &card = draft.cards[row];
    const int pick = world.draft().pickNumber(row);
    const bool focus = row == world.cursor();
    const auto style = focus ? (pick ? Art::CardPickedFocus : Art::CardFocus)
                             : (pick ? Art::CardPicked : Art::Card);
    setUnderlay(scene, card.panel, layout::cards[row], art(style));
    setTexture(scene, card.sprite, layout::cardSprites[row],
               cardsVisible ? ids.sprites.front[row] : std::nullopt);
    const auto type = kTypeChips[static_cast<std::size_t>(species(row).type)];
    setTexture(scene, card.chip, layout::cardChips[row], art(type));
    setTexture(scene, card.badge, layout::cardBadges[row],
               pick > 0 ? art(kPickBadges[pick - 1]) : std::nullopt);
  }

  const int focused = world.cursor();
  const auto preview = art(Art::Preview);
  setUnderlay(scene, draft.preview, layout::preview, preview);
  setTexture(scene, draft.previewSprite, layout::previewSprite,
             preview ? ids.sprites.front[focused] : std::nullopt);
  setText(scene, draft.previewName, ids.fonts.body, preview ? nameLabel(focused) : "");

  const auto picks = world.draft().playerParty();
  const bool slotsVisible = active && (ui[Art::Slot] || ui[Art::SlotFilled]);
  for (int i = 0; i < kPartySize; ++i) {
    const auto &slot = draft.slots[i];
    const int pick = picks[i];
    setUnderlay(scene, slot.panel, layout::slots[i], art(pick < 0 ? Art::Slot : Art::SlotFilled));
    setTexture(scene, slot.sprite, layout::slotSprites[i],
               slotsVisible && pick >= 0 ? ids.sprites.front[pick] : std::nullopt);
    setText(scene, slot.name, ids.fonts.body,
            slotsVisible && pick >= 0 ? std::string(species(pick).name) : "");
  }

  for (std::size_t i = 0; i < draft.keys.size(); ++i)
    setTexture(scene, draft.keys[i], layout::draftKeys[i], art(kDraftKeys[i]));
  const auto caption = [&](int i, std::string value) {
    setText(scene, draft.hintCaptions[i], ids.fonts.body, keycapsVisible ? std::move(value) : "");
  };
  caption(0,
          std::string(ui[Art::KeyUp] ? "" : "UP ") + (ui[Art::KeyDown] ? "" : "DOWN ") + "SELECT");
  caption(1, std::string(ui[Art::KeyEnter] ? "" : "ENTER ") +
                 (world.draft().complete() ? "LOCK DRAFT" : "PICK"));
  caption(2, ui[Art::KeyEsc] ? "UNDO" : "ESC UNDO");
}

void updatePanel(engine::Scene &scene, const HudIds &hud, const BattleWorld &world, Side side) {
  const auto index = static_cast<std::size_t>(side);
  const auto &ids = hud.panels[index];
  const auto panel = world.shown(side);
  const auto *c = world.combatant(panel.slot);
  const auto &textures = side == Side::Player ? hud.sprites.back : hud.sprites.front;
  const auto sprite = c && panel.hp > 0 ? textures[c->species] : std::nullopt;
  if (ids.sprite)
    setTexture(scene, *ids.sprite, (hud.battleUi ? layout::battleSprites : kLegacySprites)[index],
               sprite);
  if (hud.battleUi) {
    const auto &art = hud.battleUi->sides[index];
    setUnderlay(scene, art.plate, layout::plates[index], c ? hud.ui[Art::Plate] : std::nullopt);
    setUnderlay(scene, art.frame, layout::barFrames[index],
                c ? hud.ui[Art::BarFrame] : std::nullopt, true);
    setUnderlay(scene, art.shadow, layout::shadows[index],
                sprite ? hud.ui[Art::Shadow] : std::nullopt);
  }
  if (!c) {
    scene.removeText(ids.name);
    scene.removeText(ids.hp);
    scene.removeShape(ids.swatch);
    scene.removeShape(ids.fill);
    scene.removeShape(ids.missing);
    return;
  }
  setText(scene, ids.name, hud.fonts.body, nameLabel(c->species));
  setText(scene, ids.hp, hud.fonts.body, hpLabel(panel.hp, panel.maxHp, panel.poisoned));
  const auto type = static_cast<std::size_t>(species(c->species).type);
  const auto chip = hud.ui[kTypeChips[type]];
  if (chip)
    setTexture(scene, ids.swatch, layout::plateChips[index], chip);
  else {
    const int size = hud.battleUi ? layout::plateChips[index].w * 3 / 2 : 40;
    setRect(scene, ids.swatch, size, size, kElementColors[type]);
  }
  auto color = kFill;
  if (hud.battleUi) {
    const std::int64_t percent = std::int64_t(panel.hp) * 100;
    if (percent < std::int64_t(panel.maxHp) * 20)
      color = kLowHp;
    else if (percent <= std::int64_t(panel.maxHp) * 50)
      color = kMidHp;
  }
  const int width = hud.battleUi ? layout::bars[index].w * 3 / 2 : 600;
  const int height = hud.battleUi ? layout::bars[index].h * 3 / 2 : 24;
  const auto [fill, missing] = barWidths(panel.hp, panel.maxHp, width);
  scene.transform(ids.missing).position.x = scene.transform(ids.fill).position.x + fill;
  setRect(scene, ids.fill, fill, height, color);
  setRect(scene, ids.missing, missing, height, kMissing);
}

bool updateResult(engine::Scene &scene, const HudIds &ids, const BattleWorld &world) {
  const bool result = world.phase() == Phase::Result;
  const auto panel = result ? ids.ui[Art::Result] : std::nullopt;
  const auto key = result ? ids.ui[Art::KeyR] : std::nullopt;
  if (ids.resultUi) {
    const auto &ui = *ids.resultUi;
    const auto rect = layout::resultKey;
    setUnderlay(scene, ui.panel, layout::resultBanner, panel);
    setTexture(scene, ui.key, rect, key);
    setText(scene, ui.press, ids.fonts.body, key ? "PRESS" : "");
    if (key)
      moveTo(scene, ui.redraft, rect.x + rect.w + 10, rect.y + 5);
    else
      moveTo(scene, ui.redraft, layout::resultBanner.x + 210, rect.y + 5);
    setText(scene, ui.redraft, ids.fonts.body,
            key ? "TO REDRAFT" : (panel ? "PRESS R TO REDRAFT" : ""));
  }
  if (panel) {
    // Pixel widths measured in Super Bouncer at the displayed 32-pixel size.
    constexpr std::array widths{0, 124, 254, 85};
    const auto rect = layout::resultBanner;
    const auto width = widths[static_cast<std::size_t>(world.outcome())];
    moveTo(scene, ids.banner, rect.x + (rect.w - width) / 2, rect.y + 10);
  }
  setText(scene, ids.banner, panel ? ids.fonts.large : ids.fonts.body,
          result ? outcomeBanner(world.outcome()) : "");
  return panel.has_value() || key.has_value();
}

std::string listRow(const BattleWorld &world, int row) {
  const bool selected = world.cursor() == row;
  switch (world.phase()) {
  case Phase::Draft:
    return draftRow(row, selected, world.draft().pickNumber(row));
  case Phase::Choose:
    if (world.menu() == Menu::Moves) {
      if (row >= 2)
        return {};
      const auto *lead = world.combatant(world.active(Side::Player));
      return moveRow(species(lead->species).moves[row], selected);
    }
    [[fallthrough]];
  case Phase::ForcedReplace: {
    const auto *c = world.combatant(world.benchSlot(row));
    return c ? partyRow(species(c->species).name, c->hp, c->maxHp, c->poisoned, selected) : "";
  }
  case Phase::Result: {
    const auto &c = *world.combatant(row);
    return resultRow(c.species, c.hp, c.maxHp, row < kPartySize ? Side::Player : Side::Warden);
  }
  case Phase::Resolve:
    return {};
  }
  return {};
}
} // namespace

std::string draftRow(int id, bool cursor, int pick) {
  const auto &s = species(id);
  auto row = fmt::format("{}{} HP {} ATK {} DEF {} SPD {}", marker(cursor), nameLabel(id), s.hp,
                         s.attack, s.defence, s.speed);
  if (pick > 0)
    row += fmt::format(" PICK {}", pick);
  return row;
}

std::string moveRow(int moveId, bool cursor) {
  const auto &m = move(moveId);
  return fmt::format("{}{} {} {}{}", marker(cursor), m.name, elementName(m.type), m.power,
                     m.priority > 0 ? " FIRST" : "");
}

std::string partyRow(std::string_view name, int hp, int maxHp, bool poisoned, bool cursor) {
  return fmt::format("{}{} {}", marker(cursor), name,
                     hp == 0 ? "FAINTED" : hpLabel(hp, maxHp, poisoned));
}
std::string nameLabel(int id) {
  const auto &s = species(id);
  return fmt::format("{} {}", s.name, elementName(s.type));
}
std::string hpLabel(int hp, int maxHp, bool poisoned) {
  return fmt::format("HP {}/{}{}", hp, maxHp, poisoned ? " PSN" : "");
}
std::string poolLabel(PoolUsage usage) {
  if (usage.pooled)
    return fmt::format("POOL KIN {}/{}", usage.live, usage.capacity);
  return fmt::format("HEAP KIN {}", usage.live);
}
std::string outcomeBanner(Outcome outcome) {
  switch (outcome) {
  case Outcome::Draw:
    return "DRAW!";
  case Outcome::PlayerWins:
    return "YOU WIN!";
  case Outcome::WardenWins:
    return "THE WARDEN WINS!";
  case Outcome::None:
    return {};
  }
  return {};
}
std::string hintLabel(Phase phase, Menu menu, bool draftComplete) {
  switch (phase) {
  case Phase::Draft:
    return draftComplete ? "ENTER LOCK DRAFT   ESC UNDO" : "UP/DOWN SELECT   ENTER PICK   ESC UNDO";
  case Phase::Choose:
    return menu == Menu::Moves ? "UP/DOWN SELECT   ENTER USE MOVE   TAB PARTY"
                               : "UP/DOWN SELECT   ENTER SWITCH   ESC/TAB BACK";
  case Phase::ForcedReplace:
    return "CHOOSE A LIVING SPIRIT   ENTER SEND OUT";
  case Phase::Resolve:
    return "R RESTART";
  case Phase::Result:
    return "R RETURN TO DRAFT";
  }
  return {};
}
std::string resultRow(int id, int hp, int maxHp, Side side) {
  return fmt::format("{}  {}  HP {}/{}{}", side == Side::Player ? "PLAYER" : "WARDEN",
                     species(id).name, hp, maxHp, hp == 0 ? " FAINTED" : "");
}
std::pair<int, int> barWidths(int hp, int maxHp, int width) {
  const int fill =
      maxHp > 0 ? static_cast<int>(std::int64_t(width) * std::clamp(hp, 0, maxHp) / maxHp) : 0;
  return {fill, width - fill};
}

HudIds createHud(engine::Scene &scene, HudFonts fonts, const SpriteSet &sprites, const UiSet &ui) {
  const auto create = [&] { return scene.createEntity(); };
  const auto at = [&](float x, float y) {
    const auto id = create();
    scene.transform(id).position = {x, y};
    return id;
  };
  const auto atPixel = [&](int x, int y) { return at(x * 1.5f, y * 1.5f); };
  const bool styledBattle = hasArt(ui, Art::Fire, Art::Log);
  const auto panel = [&](int index, float x, float y) {
    if (styledBattle) {
      const auto plate = layout::plates[index];
      const auto chip = layout::plateChips[index];
      const auto bar = layout::bars[index];
      return PanelIds{atPixel(chip.x, chip.y),
                      atPixel(plate.x + 46, plate.y + 16),
                      atPixel(plate.x + 16, plate.y + 49),
                      atPixel(bar.x, bar.y),
                      atPixel(bar.x, bar.y),
                      std::nullopt};
    }
    return PanelIds{
        at(x, y),    at(x + 60, y), at(x + 60, y + 48), at(x + 60, y + 100), at(x + 60, y + 100),
        std::nullopt};
  };
  HudIds ids{};
  ids.fonts = fonts;
  ids.title = at(64, 24);
  ids.pool = at(1500, 24);
  ids.hint = at(64, 1000);
  ids.refusal = at(64, 1000);
  ids.banner = at(760, 330);
  ids.panels = {panel(0, 100, 440), panel(1, 1100, 140)};
  ids.sprites = sprites;
  const auto loaded = [](const auto &texture) { return texture.has_value(); };
  if (std::ranges::any_of(sprites.back, loaded) || std::ranges::any_of(sprites.front, loaded)) {
    const auto &rects = styledBattle ? layout::battleSprites : kLegacySprites;
    for (std::size_t i = 0; i < rects.size(); ++i)
      ids.panels[i].sprite = atPixel(rects[i].x, rects[i].y);
  }
  for (std::size_t i = 0; i < ids.rows.size(); ++i)
    ids.rows[i] = at(160, 640 + 48 * i);
  for (std::size_t i = 0; i < ids.log.size(); ++i) {
    ids.log[i] = styledBattle ? atPixel(layout::battleLog.x + 16, layout::battleLog.y + 14 + 37 * i)
                              : at(1000, 640 + 48 * i);
  }
  if (sprites.draftBackground || sprites.battleBackground)
    ids.background = at(0, 0);
  ids.ui = ui;
  if (hasArt(ui, Art::DraftTitle, Art::Normal)) {
    auto &draft = ids.draftUi.emplace();
    draft.title = create();
    draft.preview = create();
    draft.previewSprite = create();
    draft.previewName = atPixel(layout::previewSprite.x, layout::preview.y + 278);
    draft.hint = create();
    for (auto &card : draft.cards)
      card = {create(), create(), create(), create()};
    for (std::size_t i = 0; i < draft.slots.size(); ++i) {
      const auto rect = layout::slots[i];
      draft.slots[i] = {create(), create(), atPixel(rect.x + 62, rect.y + 28)};
    }
    for (auto &key : draft.keys)
      key = create();
    for (std::size_t i = 0; i < draft.hintCaptions.size(); ++i) {
      const auto key = layout::draftKeys[i + 1];
      draft.hintCaptions[i] = atPixel(key.x + key.w + 12, key.y + 5);
    }
  }
  if (styledBattle) {
    auto &battle = ids.battleUi.emplace();
    battle.command = create();
    battle.log = create();
    for (auto &side : battle.sides)
      side = {create(), create(), create()};
    for (auto &button : battle.buttons)
      button = create();
  }
  if (ui[Art::Result] || ui[Art::KeyR])
    ids.resultUi = ResultUiIds{
        create(), create(), atPixel(layout::resultKey.x - 52, layout::resultKey.y + 5), create()};
  return ids;
}

void updateHud(engine::Scene &scene, const HudIds &ids, const BattleWorld &world) {
  if (ids.background) {
    const auto texture =
        world.phase() == Phase::Draft ? ids.sprites.draftBackground : ids.sprites.battleBackground;
    if (texture)
      scene.add(*ids.background, HudBackground{*texture});
    else
      scene.remove<HudBackground>(*ids.background);
  }
  const auto text = [&](engine::EntityId id, std::string value) {
    setText(scene, id, ids.fonts.body, std::move(value));
  };
  const bool draft = world.phase() == Phase::Draft;
  const bool draftTitle = draft && ids.ui[Art::DraftTitle].has_value();
  const bool draftCards = draft && (hasArt(ids.ui, Art::Card, Art::CardPickedFocus) ||
                                    hasArt(ids.ui, Art::Badge1, Art::Normal));
  const bool draftKeys = draft && hasArt(ids.ui, Art::KeyUp, Art::KeyEsc);
  if (ids.draftUi) {
    updateDraftUi(scene, ids, world, draft, draftCards, draftKeys);
    if (draftTitle) {
      moveTo(scene, ids.title, layout::draftTitle.x + 17, layout::draftTitle.y + 8);
      moveTo(scene, ids.pool, layout::draftTitle.x + 374, layout::draftTitle.y + 21);
    } else {
      scene.transform(ids.title).position = {64, 24};
      scene.transform(ids.pool).position = {1500, 24};
    }
  }
  if (ids.battleUi) {
    const auto &battle = *ids.battleUi;
    setUnderlay(scene, battle.command, layout::command,
                draft ? std::nullopt : ids.ui[Art::Command]);
    setUnderlay(scene, battle.log, layout::battleLog, draft ? std::nullopt : ids.ui[Art::Log]);
    for (auto id : {ids.hint, ids.refusal}) {
      if (draft)
        scene.transform(id).position = {64, 1000};
      else
        moveTo(scene, id, layout::command.x + 20,
               layout::command.y + (world.phase() == Phase::Result ? 121 : 96));
    }
  }
  setText(scene, ids.title, draftTitle ? ids.fonts.large : ids.fonts.body, "HOLLOWKIN");
  text(ids.pool, poolLabel(world.poolUsage()));
  const bool resultHint = updateResult(scene, ids, world);
  text(ids.hint, world.switchRefused() || draftKeys || resultHint
                     ? ""
                     : hintLabel(world.phase(), world.menu(), world.draft().complete()));
  text(ids.refusal, world.switchRefused() ? "CANNOT SWITCH" : "");
  for (Side side : {Side::Player, Side::Warden})
    updatePanel(scene, ids, world, side);
  const bool menu = world.phase() == Phase::Choose || world.phase() == Phase::ForcedReplace;
  for (int i = 0; i < kRosterSize; ++i) {
    auto row = listRow(world, i);
    if (ids.battleUi && i < static_cast<int>(layout::buttons.size())) {
      const auto rect = layout::buttons[i];
      const auto style = world.cursor() == i ? Art::ButtonFocus : Art::Button;
      setUnderlay(scene, ids.battleUi->buttons[i], rect,
                  menu && !row.empty() ? ids.ui[style] : std::nullopt, true);
    }
    if (draftCards) {
      const auto card = layout::cards[i];
      moveTo(scene, ids.rows[i], card.x + 110, card.y + 28);
    } else if (ids.battleUi && menu && i < static_cast<int>(layout::buttons.size())) {
      const auto rect = layout::buttons[i];
      moveTo(scene, ids.rows[i], rect.x + 16, rect.y + 13);
    } else if (ids.battleUi && world.phase() == Phase::Result) {
      moveTo(scene, ids.rows[i], layout::command.x + 20 + (i / kPartySize) * 580,
             layout::command.y + 12 + (i % kPartySize) * 38);
    } else if (ids.draftUi || ids.battleUi)
      scene.transform(ids.rows[i]).position = {160.f, 640.f + 48 * i};
    setText(scene, ids.rows[i], draftCards ? ids.fonts.small : ids.fonts.body, std::move(row));
  }
  const auto &log = world.revealedLog();
  for (std::size_t i = 0; i < ids.log.size(); ++i)
    text(ids.log[i], i < log.size() ? log[i] : "");
}
} // namespace hollowkin
