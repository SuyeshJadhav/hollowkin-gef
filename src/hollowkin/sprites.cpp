#include <hollowkin/sprites.hpp>

#include <engine/log.hpp>
#include <engine/renderer.hpp>
#include <hollowkin/data.hpp>

#include <algorithm>
#include <cctype>
#include <exception>
#include <filesystem>

namespace hollowkin {
namespace {
std::optional<engine::TextureId> loadImage(engine::Renderer &renderer, const std::string &dir,
                                           const std::string &file, const char *kind) {
  try {
    return renderer.loadTexture((std::filesystem::path(dir) / file).string());
  } catch (const std::exception &error) {
    engine::log::warn("hollowkin: could not load {} {} in {} ({})", kind, file, dir, error.what());
    return std::nullopt;
  }
}
} // namespace

SpriteSet loadSprites(engine::Renderer &renderer, const std::string &dir) {

  SpriteSet sprites{};
  for (int id = 0; id < kSpeciesCount; ++id) {
    std::string name(species(id).name);
    std::ranges::transform(name, name.begin(), [](unsigned char c) { return std::tolower(c); });
    sprites.front[id] = loadImage(renderer, dir, name + "_front.png", "sprite");
    sprites.back[id] = loadImage(renderer, dir, name + "_back.png", "sprite");
  }
  sprites.draftBackground = loadImage(renderer, dir, "backgrounds/draft.png", "background");
  sprites.battleBackground = loadImage(renderer, dir, "backgrounds/battle.png", "background");
  return sprites;
}

std::size_t UiSet::loaded() const {
  return std::ranges::count_if(textures, [](auto texture) { return texture.has_value(); });
}

UiSet loadUi(engine::Renderer &renderer, const std::string &dir) {
  UiSet ui;
  for (std::size_t i = 0; i < layout::images.size(); ++i)
    ui.textures[i] = loadImage(renderer, dir, std::string(layout::images[i].name) + ".png", "UI");
  return ui;
}
} // namespace hollowkin
