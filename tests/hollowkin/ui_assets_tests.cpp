#include "test_support.hpp"
#include <engine/renderer.hpp>
#include <engine/window.hpp>
#include <hollowkin/sprites.hpp>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <set>

#define req(...) test::require((__VA_ARGS__), __FILE__ ": " #__VA_ARGS__)
using namespace hollowkin;
namespace fs = std::filesystem;

int main() {
  return test::run([] {
    engine::Window window("Hollowkin UI assets", 64, 64);
    engine::Renderer renderer(window);
    const auto root = fs::path(HOLLOWKIN_ASSET_DIR);
    const auto missing = loadUi(renderer, (root / "missing-ui-dir").string());
    for (std::size_t i = 0; i < layout::images.size(); ++i)
      req(!missing.textures[i]);
    if (!fs::exists(root.parent_path()))
      return;

    const auto all = loadUi(renderer, (root / "ui").string());
    std::set<engine::TextureId> ids;
    for (const auto texture : all.textures) {
      req(texture.has_value());
      req(ids.insert(*texture).second);
    }
    req(all.loaded() == layout::images.size());

    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    struct Fixture {
      fs::path path;
      ~Fixture() {
        std::error_code error;
        fs::remove_all(path, error);
      }
    } fixture{fs::temp_directory_path() / ("hollowkin-ui-" + std::to_string(stamp))};
    req(fs::create_directory(fixture.path));
    for (const auto image : layout::images) {
      const auto file = std::string(image.name) + ".png";
      if (image.name != "card_focus")
        req(fs::copy_file(root / "ui" / file, fixture.path / file));
    }
    const auto checkPartial = [&] {
      const auto partial = loadUi(renderer, fixture.path.string());
      req(partial.loaded() == layout::images.size() - 1);
      for (std::size_t i = 0; i < layout::images.size(); ++i)
        req(partial.textures[i].has_value() == (layout::images[i].name != "card_focus"));
      req(!partial[layout::Art::CardFocus] && partial[layout::Art::Card]);
    };
    checkPartial();
    std::ofstream(fixture.path / "card_focus.png") << "invalid PNG";
    checkPartial();
  });
}
