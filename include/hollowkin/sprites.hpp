#pragma once

#include <hollowkin/layout.hpp>
#include <hollowkin/types.hpp>

#include <engine/renderTypes.hpp>

#include <array>
#include <optional>
#include <string>

namespace engine {
class Renderer;
}

namespace hollowkin {
struct SpriteSet {
  std::array<std::optional<engine::TextureId>, kSpeciesCount> front, back;
  std::optional<engine::TextureId> draftBackground, battleBackground;
};

struct UiSet {
  std::array<std::optional<engine::TextureId>, layout::images.size()> textures{};

  std::optional<engine::TextureId> operator[](layout::Art art) const {
    return textures[static_cast<std::size_t>(art)];
  }
  std::size_t loaded() const;
};

SpriteSet loadSprites(engine::Renderer &renderer, const std::string &dir);
UiSet loadUi(engine::Renderer &renderer, const std::string &dir);
} // namespace hollowkin
