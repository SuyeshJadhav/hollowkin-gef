#include "test_support.hpp"
#include <engine/renderer.hpp>
#include <engine/window.hpp>
#include <hollowkin/sprites.hpp>

#include <chrono>
#include <filesystem>
#include <fstream>

#define req(...) test::require((__VA_ARGS__), __FILE__ ": " #__VA_ARGS__)

using namespace hollowkin;
namespace fs = std::filesystem;

namespace {
struct Fixture {
  fs::path dir = fs::temp_directory_path() /
                 ("hollowkin-sprites-" + std::to_string(
                     std::chrono::steady_clock::now().time_since_epoch().count()));

  Fixture() { req(fs::create_directory(dir)); }
  ~Fixture() {
    std::error_code error;
    fs::remove_all(dir, error);
  }
};

void checkMissing(engine::Renderer &renderer, const fs::path &dir) {
  req(!fs::exists(dir));
  const auto sprites = loadSprites(renderer, dir.string());
  for (int id = 0; id < kSpeciesCount; ++id) {
    req(!sprites.front[id].has_value());
    req(!sprites.back[id].has_value());
  }
  req(!sprites.draftBackground.has_value());
  req(!sprites.battleBackground.has_value());
}

void checkBundled(engine::Renderer &renderer, const fs::path &assets, const fs::path &partial) {
  const auto sprites = loadSprites(renderer, assets.string() + '/');
  for (int id = 0; id < kSpeciesCount; ++id) {
    req(sprites.front[id].has_value());
    req(sprites.back[id].has_value());
    req(sprites.front[id] != sprites.back[id]);
  }

  for (const auto &asset : fs::directory_iterator(assets))
    if (asset.path().extension() == ".png")
      fs::copy_file(asset.path(), partial / asset.path().filename());
  const auto removed = partial / "craggol_back.png";
  req(fs::remove(removed));

  const auto checkPartial = [&] {
    const auto sprites = loadSprites(renderer, partial.string());
    for (int id = 0; id < kSpeciesCount; ++id) {
      req(sprites.front[id].has_value());
      req(sprites.back[id].has_value() == (id != 4));
    }
  };
  checkPartial();
  std::ofstream(removed) << "invalid PNG";
  checkPartial();
}

void checkBackgrounds(engine::Renderer &renderer, const fs::path &assets, const fs::path &partial) {
  const auto bundled = loadSprites(renderer, assets.string());
  req(bundled.draftBackground.has_value());
  req(bundled.battleBackground.has_value());
  req(bundled.draftBackground != bundled.battleBackground);

  const fs::path backgrounds = "backgrounds";
  const auto draft = backgrounds / "draft.png";
  const auto battle = backgrounds / "battle.png";
  req(fs::create_directory(partial / backgrounds));
  req(fs::copy_file(assets / draft, partial / draft));
  const auto draftOnly = loadSprites(renderer, partial.string());
  req(draftOnly.draftBackground.has_value());
  req(!draftOnly.battleBackground.has_value());

  req(fs::copy_file(assets / battle, partial / battle));
  std::ofstream(partial / draft, std::ios::trunc) << "invalid PNG";
  const auto battleOnly = loadSprites(renderer, partial.string());
  req(!battleOnly.draftBackground.has_value());
  req(battleOnly.battleBackground.has_value());
}
} // namespace

int main() {
  return test::run([] {
    engine::Window window("Hollowkin sprites", 64, 64);
    engine::Renderer renderer(window);
    const Fixture fixture;
    checkMissing(renderer, fixture.dir / "missing");
    const fs::path assets = HOLLOWKIN_ASSET_DIR;
    if (fs::exists(assets)) {
      checkBundled(renderer, assets, fixture.dir);
      checkBackgrounds(renderer, assets, fixture.dir);
    }
  });
}
