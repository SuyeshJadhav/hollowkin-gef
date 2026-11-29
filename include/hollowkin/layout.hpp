#pragma once

#include <array>
#include <string_view>

namespace hollowkin::layout {
struct Rect {
  int x, y, w, h;

  constexpr bool contains(Rect other) const {
    return other.w > 0 && other.h > 0 && other.x >= x && other.y >= y &&
           other.x + other.w <= x + w && other.y + other.h <= y + h;
  }
  constexpr bool overlaps(Rect other) const {
    return x < other.x + other.w && other.x < x + w && y < other.y + other.h && other.y < y + h;
  }
};

inline constexpr Rect window{0, 0, 1280, 720};
inline constexpr Rect draftTitle{32, 16, 556, 64};
inline constexpr Rect preview{656, 94, 470, 322};
inline constexpr Rect previewSprite{763, 106, 256, 256};
inline constexpr Rect draftHint{32, 642, 1216, 52};
inline constexpr std::array draftKeys{Rect{50, 653, 54, 30}, Rect{110, 653, 54, 30},
                                      Rect{390, 653, 54, 30}, Rect{742, 653, 54, 30}};
inline constexpr auto cards = [] {
  std::array<Rect, 6> rects{};
  for (int i = 0; i < 6; ++i)
    rects[i] = {32, 94 + i * 88, 556, 76};
  return rects;
}();
inline constexpr auto cardSprites = [] {
  auto rects = cards;
  for (auto &r : rects)
    r = {r.x + 8, r.y + 6, 64, 64};
  return rects;
}();
inline constexpr auto cardChips = [] {
  auto rects = cards;
  for (auto &r : rects)
    r = {r.x + 80, r.y + 29, 18, 18};
  return rects;
}();
inline constexpr auto cardBadges = [] {
  auto rects = cards;
  for (auto &r : rects)
    r = {r.x + r.w - 42, r.y + 24, 28, 28};
  return rects;
}();
inline constexpr std::array slots{Rect{656, 444, 184, 74}, Rect{854, 444, 184, 74},
                                  Rect{1052, 444, 184, 74}};
inline constexpr auto slotSprites = [] {
  auto rects = slots;
  for (auto &r : rects)
    r = {r.x + 8, r.y + 13, 48, 48};
  return rects;
}();

inline constexpr std::array plates{Rect{40, 388, 302, 124}, Rect{664, 106, 302, 124}};
inline constexpr std::array battleSprites{Rect{362, 348, 192, 192}, Rect{1004, 94, 192, 192}};
inline constexpr std::array shadows{Rect{374, 508, 168, 38}, Rect{1016, 254, 168, 38}};
inline constexpr auto plateChips = [] {
  auto rects = plates;
  for (auto &r : rects)
    r = {r.x + 16, r.y + 19, 18, 18};
  return rects;
}();
inline constexpr auto barFrames = [] {
  auto rects = plates;
  for (auto &r : rects)
    r = {r.x + 16, r.y + 82, 270, 26};
  return rects;
}();
inline constexpr auto bars = [] {
  auto rects = barFrames;
  for (auto &r : rects)
    r = {r.x + 4, r.y + 4, r.w - 8, r.h - 8};
  return rects;
}();
inline constexpr Rect battleLog{628, 352, 612, 174};
inline constexpr Rect command{32, 554, 1216, 140};
inline constexpr std::array buttons{Rect{52, 579, 376, 52}, Rect{452, 579, 376, 52},
                                    Rect{852, 579, 376, 52}};
inline constexpr Rect resultBanner{364, 242, 552, 96};
inline constexpr Rect resultKey{548, 296, 54, 30};

enum class Art {
  DraftTitle,
  Card,
  CardFocus,
  CardPicked,
  CardPickedFocus,
  Preview,
  Slot,
  SlotFilled,
  DraftHint,
  KeyUp,
  KeyDown,
  KeyEnter,
  KeyEsc,
  Badge1,
  Badge2,
  Badge3,
  Fire,
  Water,
  Electric,
  Grass,
  Ground,
  Normal,
  Plate,
  BarFrame,
  Shadow,
  Command,
  Button,
  ButtonFocus,
  Log,
  Result,
  KeyR
};
struct Image {
  std::string_view name;
  Rect size;
};

// Order matches Art and the generated manifest.
inline constexpr std::array images{Image{"draft_title", draftTitle},
                                   Image{"card", cards[0]},
                                   Image{"card_focus", cards[0]},
                                   Image{"card_picked", cards[0]},
                                   Image{"card_picked_focus", cards[0]},
                                   Image{"preview", preview},
                                   Image{"slot", slots[0]},
                                   Image{"slot_filled", slots[0]},
                                   Image{"draft_hint", draftHint},
                                   Image{"key_up", draftKeys[0]},
                                   Image{"key_down", draftKeys[1]},
                                   Image{"key_enter", draftKeys[2]},
                                   Image{"key_esc", draftKeys[3]},
                                   Image{"badge_1", cardBadges[0]},
                                   Image{"badge_2", cardBadges[0]},
                                   Image{"badge_3", cardBadges[0]},
                                   Image{"fire", cardChips[0]},
                                   Image{"water", cardChips[0]},
                                   Image{"electric", cardChips[0]},
                                   Image{"grass", cardChips[0]},
                                   Image{"ground", cardChips[0]},
                                   Image{"normal", cardChips[0]},
                                   Image{"plate", plates[0]},
                                   Image{"bar_frame", barFrames[0]},
                                   Image{"shadow", shadows[0]},
                                   Image{"command", command},
                                   Image{"button", buttons[0]},
                                   Image{"button_focus", buttons[0]},
                                   Image{"log", battleLog},
                                   Image{"result", resultBanner},
                                   Image{"key_r", resultKey}};
} // namespace hollowkin::layout
