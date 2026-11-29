// Link the production entry point as game_main and wrap SDL keyboard reads.
#ifdef main
#undef main
#endif
#include <SDL3/SDL.h>

#include "../test_support.hpp"
#include "hollowkin_harness.hpp"
#include <hollowkin/app/hollowkin_app.hpp>

#include <array>
#include <atomic>
#include <chrono>
#include <memory>
#include <string_view>
#include <thread>

#define req(...) test::require((__VA_ARGS__), __FILE__ ": " #__VA_ARGS__)

using namespace std::chrono_literals;

namespace {
std::atomic<SDL_Scancode> pressed{SDL_SCANCODE_UNKNOWN};
std::atomic<int> keyboardReads{0};
std::atomic<bool> finished{false};

SDL_Renderer *windowRenderer() {
  int count = 0;
  const std::unique_ptr<SDL_Window *, decltype(&SDL_free)> windows(SDL_GetWindows(&count), SDL_free);
  req(windows && count == 1);
  auto *target = SDL_GetRenderer(windows.get()[0]);
  req(target);
  return target;
}

void checkResultLayout() {
  using namespace hollowkin;
  hollowkin_test::Harness h;
  SpriteSet sprites{};
  sprites.back[0] = 0;

  // The 1280x720 app scales these 1920x1080 coordinates proportionally.
  engine::Window window("Hollowkin result layout", 1920, 1080);
  engine::Renderer renderer(window);
  h.world.attachHud(h.scene, loadHudFont(renderer), sprites);
  req(hollowkin_test::picksApi(h, {0, 1, 2}));
  for (const int slot : {1, 3, 4, 5}) {
    h.world.events().raise(DamageDealt{{}, h.world.battleId(), h.world.turnId(), slot,
                                     h.world.combatant(slot)->hp, 2, false, false},
                           h.tick);
  }
  req(hollowkin_test::waitPhase(h, Phase::Result) && h.world.outcome() == Outcome::PlayerWins);

  SDL_Rect sprite{};
  for (const auto &[id, shape] : h.scene.shapes()) {
    if (shape.texture) {
      const auto position = h.scene.transform(id).position;
      sprite = {int(position.x), int(position.y), int(shape.size.x), int(shape.size.y)};
    }
  }
  req(sprite.w == 288 && sprite.h == 288);
  renderer.clear({0, 0, 0, 255});
  for (const auto &[id, text] : h.scene.texts())
    renderer.drawText(id, text, h.scene.transform(id).position);

  const std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(
      SDL_RenderReadPixels(windowRenderer(), &sprite), SDL_DestroySurface);
  req(pixels && pixels->w == sprite.w && pixels->h == sprite.h);
  for (int y = 0; y < pixels->h; ++y) {
    for (int x = 0; x < pixels->w; ++x) {
      Uint8 red, green, blue;
      req(SDL_ReadSurfacePixel(pixels.get(), x, y, &red, &green, &blue, nullptr));
      req((red == 0 && green == 0 && blue == 0) && "result text overlaps the player sprite");
    }
  }
}

void checkBackgroundLayer(const char *fixture) {
  using namespace hollowkin;
  engine::Window window("Hollowkin background layer", 1280, 720);
  engine::Renderer renderer(window);
  renderer.setScalingMode(engine::ScalingMode::Proportional);
  const std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> solid(
      SDL_CreateSurface(1, 1, SDL_PIXELFORMAT_RGB24), SDL_DestroySurface);
  req(solid != nullptr);
  const std::array<Uint8, 3> backdrop{147, 19, 161};
  req(SDL_FillSurfaceRect(solid.get(), nullptr,
                         SDL_MapSurfaceRGB(solid.get(), backdrop[0], backdrop[1], backdrop[2])));
  req(SDL_SaveBMP(solid.get(), fixture));

  hollowkin_test::Harness h;
  SpriteSet sprites{};
  sprites.battleBackground = renderer.loadTexture(fixture);
  h.world.attachHud(h.scene, loadHudFont(renderer), sprites);
  req(hollowkin_test::picksApi(h, {0, 1, 2}));
  // The simulation hands the renderer a scene copy, which can reorder Shape components.
  drawFrame(renderer, engine::Scene(h.scene));

  const std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(
      SDL_RenderReadPixels(windowRenderer(), nullptr), SDL_DestroySurface);
  req(pixels && pixels->w == 1280 && pixels->h == 720);
  const auto pixelAt = [&](int x, int y) {
    std::array<Uint8, 3> rgb{};
    req(SDL_ReadSurfacePixel(pixels.get(), x, y, &rgb[0], &rgb[1], &rgb[2], nullptr));
    return rgb;
  };
  req(pixelAt(0, 0) == backdrop && pixelAt(1279, 719) == backdrop);
  req(pixelAt(75, 300) == std::array<Uint8, 3>{230, 90, 40}); // Player's type swatch.
  req(pixelAt(140, 365) == std::array<Uint8, 3>{80, 200, 90}); // Player's HP bar.
}

void tap(SDL_Scancode key) {
  pressed = key;
  std::this_thread::sleep_for(100ms);
  pressed = SDL_SCANCODE_UNKNOWN;
  std::this_thread::sleep_for(100ms);
}

void script() {
  // KeyboardState::capture reads every scancode once per frame.
  while (keyboardReads < 10 * SDL_SCANCODE_COUNT) {
    if (finished)
      return;
    std::this_thread::sleep_for(5ms);
  }

  tap(SDL_SCANCODE_RETURN);
  tap(SDL_SCANCODE_DOWN);
  tap(SDL_SCANCODE_RETURN);
  tap(SDL_SCANCODE_DOWN);
  tap(SDL_SCANCODE_RETURN);
  tap(SDL_SCANCODE_RETURN);

  std::this_thread::sleep_for(300ms);
  tap(SDL_SCANCODE_RETURN);
  std::this_thread::sleep_for(5s);
  tap(SDL_SCANCODE_RETURN);
  std::this_thread::sleep_for(5s);
  tap(SDL_SCANCODE_R);
  std::this_thread::sleep_for(500ms);

  SDL_Event quit{};
  quit.type = SDL_EVENT_QUIT;
  SDL_PushEvent(&quit);
}
} // namespace

extern "C" const bool *__wrap_SDL_GetKeyboardState(int *count) {
  thread_local std::array<bool, SDL_SCANCODE_COUNT> keys{};
  keys.fill(false);
  const auto key = pressed.load();
  if (key != SDL_SCANCODE_UNKNOWN)
    keys[key] = true;
  if (count)
    *count = static_cast<int>(keys.size());
  ++keyboardReads;
  return keys.data();
}

int game_main(int, char **);
int main(int argc, char **argv) {
  if (argc == 2 && std::string_view(argv[1]) == "--check-result-layout")
    return test::run(checkResultLayout);
  if (argc == 3 && std::string_view(argv[1]) == "--check-background-layer")
    return test::run([&] { checkBackgroundLayer(argv[2]); });
  std::thread input(script);
  const int result = game_main(argc, argv);
  finished = true;
  input.join();
  return result;
}
