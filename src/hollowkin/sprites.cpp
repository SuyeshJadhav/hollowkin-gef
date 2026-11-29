#include <hollowkin/sprites.hpp>

#include <engine/log.hpp>
#include <engine/renderer.hpp>
#include <hollowkin/data.hpp>

#include <algorithm>
#include <cctype>
#include <exception>
#include <filesystem>

namespace hollowkin {
SpriteSet loadSprites(engine::Renderer &renderer, const std::string &dir) {
  const std::filesystem::path directory(dir);
  const auto load = [&](const std::string &file) -> std::optional<engine::TextureId> {
    try {
      return renderer.loadTexture((directory / file).string());
    } catch (const std::exception &error) {
      engine::log::warn("hollowkin: could not load sprite {} in {} ({})", file, dir, error.what());
      return std::nullopt;
    }
  };

  SpriteSet sprites{};
  for (int id = 0; id < kSpeciesCount; ++id) {
    std::string name(species(id).name);
    std::ranges::transform(name, name.begin(), [](unsigned char c) { return std::tolower(c); });
    sprites.front[id] = load(name + "_front.png");
    sprites.back[id] = load(name + "_back.png");
  }
  return sprites;
}
} // namespace hollowkin
