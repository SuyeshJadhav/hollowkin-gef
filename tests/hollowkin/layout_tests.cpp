#include "test_support.hpp"
#include <hollowkin/layout.hpp>

#include <array>
#include <filesystem>
#include <fstream>
#include <string>

#define req(...) test::require((__VA_ARGS__), __FILE__ ": " #__VA_ARGS__)
using namespace hollowkin::layout;

namespace {
template <std::size_t N> void separate(const std::array<Rect, N> &rects) {
  for (std::size_t i = 0; i < N; ++i) {
    req(window.contains(rects[i]));
    for (std::size_t j = i + 1; j < N; ++j)
      req(!rects[i].overlaps(rects[j]));
  }
}

void dimensions() {
  const auto root = std::filesystem::path(HOLLOWKIN_ASSET_DIR);
  if (!std::filesystem::exists(root.parent_path()))
    return;
  const auto dir = root / "ui";
  std::ifstream manifest(dir / "layout_sizes.txt");
  req(manifest.is_open());
  for (const auto &image : images) {
    std::string name;
    int w = 0, h = 0;
    req(static_cast<bool>(manifest >> name >> w >> h));
    req(name == image.name && w == image.size.w && h == image.size.h);
    if (name == "button" || name == "button_focus") {
      for (const auto button : buttons)
        req(button.w == w && button.h == h);
    }
    std::ifstream png(dir / (name + ".png"), std::ios::binary);
    std::array<unsigned char, 26> header{};
    req(static_cast<bool>(png.read(reinterpret_cast<char *>(header.data()), header.size())));
    req(header[0] == 137 && header[1] == 'P' && header[2] == 'N' && header[3] == 'G');
    const auto dimension = [&](int i) {
      return (unsigned(header[i]) << 24) | (unsigned(header[i + 1]) << 16) |
             (unsigned(header[i + 2]) << 8) | header[i + 3];
    };
    req(dimension(16) == unsigned(w) && dimension(20) == unsigned(h));
    req(header[25] == 6); // RGBA
  }
  std::string extra;
  req(!(manifest >> extra) && manifest.eof());
}

void geometry() {
  separate(std::array{draftTitle, preview, draftHint, cards[0], cards[1], cards[2], cards[3],
                      cards[4], cards[5], slots[0], slots[1], slots[2]});
  separate(std::array{previewSprite, cardSprites[0], cardSprites[1], cardSprites[2], cardSprites[3],
                      cardSprites[4], cardSprites[5], slotSprites[0], slotSprites[1],
                      slotSprites[2]});
  req(preview.contains(previewSprite));
  for (std::size_t i = 0; i < cards.size(); ++i) {
    req(cards[i].contains(cardSprites[i]) && cards[i].contains(cardChips[i]) &&
        cards[i].contains(cardBadges[i]));
    separate(std::array{cardSprites[i], cardChips[i], cardBadges[i]});
  }
  for (std::size_t i = 0; i < slots.size(); ++i)
    req(slots[i].contains(slotSprites[i]));
  separate(std::array{draftKeys[0], draftKeys[1], draftKeys[2], draftKeys[3]});
  for (const auto key : draftKeys)
    req(draftHint.contains(key));

  separate(std::array{plates[0], plates[1], battleSprites[0], battleSprites[1], command, battleLog,
                      resultBanner});
  separate(buttons);
  for (const auto button : buttons)
    req(command.contains(button));
  for (std::size_t i = 0; i < plates.size(); ++i) {
    req(plates[i].contains(barFrames[i]) && plates[i].contains(plateChips[i]));
    req(barFrames[i].contains(bars[i]) && !barFrames[i].overlaps(plateChips[i]));
    req(window.contains(shadows[i]) && shadows[i].overlaps(battleSprites[i]));
    separate(std::array{shadows[i], battleSprites[1 - i], plates[0], plates[1], command, battleLog,
                        resultBanner});
  }
  req(resultBanner.contains(resultKey));
}
} // namespace

int main() {
  return test::run([] {
    geometry();
    dimensions();
  });
}
