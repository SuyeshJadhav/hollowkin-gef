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
  constexpr int width = 1280;
  constexpr int height = 720;
  engine::Window window("Hollowkin background layer", width, height);
  engine::Renderer renderer(window);
  renderer.setScalingMode(engine::ScalingMode::Proportional);
  const std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> background(
      SDL_CreateSurface(width, height, SDL_PIXELFORMAT_RGB24), SDL_DestroySurface);
  req(background != nullptr);
  const std::array<Uint8, 3> backdrop{147, 19, 161};
  const std::array<Uint8, 3> rightEdge{32, 220, 180};
  const std::array<Uint8, 3> bottomEdge{240, 190, 30};
  const auto fill = [&](const SDL_Rect *rect, const std::array<Uint8, 3> &rgb) {
    req(SDL_FillSurfaceRect(background.get(), rect,
                           SDL_MapSurfaceRGB(background.get(), rgb[0], rgb[1], rgb[2])));
  };
  // Distinct edge pixels reveal a texture stretched beyond the window.
  const SDL_Rect right{width - 1, 0, 1, height};
  const SDL_Rect bottom{0, height - 1, width, 1};
  fill(nullptr, backdrop);
  fill(&right, rightEdge);
  fill(&bottom, bottomEdge);
  req(SDL_SaveBMP(background.get(), fixture));

  hollowkin_test::Harness h;
  SpriteSet sprites{};
  sprites.battleBackground = renderer.loadTexture(fixture);
  h.world.attachHud(h.scene, loadHudFont(renderer), sprites);
  req(hollowkin_test::picksApi(h, {0, 1, 2}));
  const auto drawSnapshot = [&](const engine::Scene &scene) {
    // The simulation hands the renderer a scene copy, which can reorder Shape components.
    drawFrame(renderer, engine::Scene(scene));
    std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(
        SDL_RenderReadPixels(windowRenderer(), nullptr), SDL_DestroySurface);
    req(pixels && pixels->w == width && pixels->h == height);
    return pixels;
  };
  auto pixels = drawSnapshot(h.scene);
  const auto pixelAt = [&](int x, int y) {
    std::array<Uint8, 3> rgb{};
    req(SDL_ReadSurfacePixel(pixels.get(), x, y, &rgb[0], &rgb[1], &rgb[2], nullptr));
    return rgb;
  };
  req(pixelAt(0, 0) == backdrop);
  req(pixelAt(width - 1, 0) == rightEdge);
  req(pixelAt(0, height - 1) == bottomEdge);
  req(pixelAt(width - 1, height - 1) == bottomEdge);
  req(pixelAt(75, 300) == std::array<Uint8, 3>{230, 90, 40}); // Player's type swatch.
  req(pixelAt(140, 365) == std::array<Uint8, 3>{80, 200, 90}); // Player's HP bar.

  // Solid textures make unintended overdraw observable at an interior pixel.
  UiSet ui;
  fill(nullptr, backdrop);
  req(SDL_SaveBMP(background.get(), fixture));
  ui.textures.fill(renderer.loadTexture(fixture));
  ui.textures[static_cast<std::size_t>(layout::Art::Preview)].reset();
  fill(nullptr, rightEdge);
  req(SDL_SaveBMP(background.get(), fixture));
  SpriteSet draftSprites{};
  draftSprites.front[0] = renderer.loadTexture(fixture);
  hollowkin_test::Harness draft;
  draft.world.attachHud(draft.scene, HudFonts{loadHudFont(renderer)}, draftSprites, ui);
  pixels = drawSnapshot(draft.scene);
  const auto cardSprite = layout::cardSprites[0];
  req(pixelAt(cardSprite.x + 32, cardSprite.y + 32) == rightEdge);
  const auto previewSprite = layout::previewSprite;
  req(pixelAt(previewSprite.x + 128, previewSprite.y + 128) == rightEdge);

  ui.textures[static_cast<std::size_t>(layout::Art::Button)] = draftSprites.front[0];
  ui.textures[static_cast<std::size_t>(layout::Art::ButtonFocus)] = draftSprites.front[0];
  hollowkin_test::Harness battle;
  battle.world.attachHud(battle.scene, HudFonts{loadHudFont(renderer)}, {}, ui);
  req(hollowkin_test::picksApi(battle, {0, 1, 2}));
  pixels = drawSnapshot(battle.scene);
  req(pixelAt(layout::command.x + 10, layout::command.y + 10) == backdrop);
  for (const auto button : layout::buttons)
    req(pixelAt(button.x + 10, button.y + 10) == rightEdge);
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
