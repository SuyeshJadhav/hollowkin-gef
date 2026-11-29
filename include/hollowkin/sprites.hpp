#pragma once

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

SpriteSet loadSprites(engine::Renderer &renderer, const std::string &dir);
} // namespace hollowkin
