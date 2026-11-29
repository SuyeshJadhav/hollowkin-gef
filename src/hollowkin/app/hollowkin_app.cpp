#include <hollowkin/app/hollowkin_app.hpp>
#include <hollowkin/sprites.hpp>

#include <engine/keyboardState.hpp>
#include <engine/log.hpp>

#include <algorithm>
#include <chrono>
#include <exception>
#include <filesystem>
#include <thread>

#ifndef GAME_FONT_PATH
#error "GAME_FONT_PATH must be defined for the Hollowkin app"
#endif
#ifndef HOLLOWKIN_ASSET_DIR
#error "HOLLOWKIN_ASSET_DIR must be defined for the Hollowkin app"
#endif

namespace hollowkin {

engine::FontId loadHudFont(engine::Renderer &renderer) {
  return renderer.loadFont(GAME_FONT_PATH, 24.f);
}

HollowkinApp::HollowkinApp(Options options)
    : options_(options),
      window_("Hollowkin | Arrows move | Enter confirm | Esc back | Tab party | R restart", 1280,
              720),
      renderer_(window_), world_({}, options.mode, options.seed) {
  renderer_.setScalingMode(engine::ScalingMode::Proportional);
}

void HollowkinApp::run() {
  const HudFonts fonts{loadHudFont(renderer_), renderer_.loadFont(GAME_FONT_PATH, 22.f),
                       renderer_.loadFont(GAME_FONT_PATH, 48.f)};
  const auto sprites = loadSprites(renderer_, HOLLOWKIN_ASSET_DIR);
  const auto uiDir = (std::filesystem::path(HOLLOWKIN_ASSET_DIR) / "ui").string();
  const auto ui = loadUi(renderer_, uiDir);
  const auto loaded = [](const auto &textures) {
    return std::ranges::count_if(textures, [](const auto &texture) { return texture.has_value(); });
  };
  engine::log::info("hollowkin: sprites loaded {}/{}", loaded(sprites.front) + loaded(sprites.back),
                    2 * kSpeciesCount);
  const int backgroundsLoaded = sprites.draftBackground.has_value() +
                                sprites.battleBackground.has_value();
  engine::log::info("hollowkin: backgrounds loaded {}/2", backgroundsLoaded);
  engine::log::info("hollowkin: ui loaded {}/{} from {}", ui.loaded(), layout::images.size(), uiDir);
  engine::log::info("hollowkin: start mode={} seed={}",
                    options_.mode == AllocationMode::Pool ? "pool" : "heap", options_.seed);
  simulation_ = std::make_unique<engine::SimulationThread>(
      scene_, gameTime_, [this](const engine::TickContext &ctx) {
        world_.step(ctx.scene, ctx.keyboard, ctx.previousKeyboard, ctx.tick, ctx.dt);
      });
  // The world and its HUD are created on the sim thread, where the Scene lives.
  simulation_->post([this, fonts, sprites, ui](engine::Scene &scene, engine::Timeline &time) {
    world_.attachHud(scene, fonts, sprites, ui);
    world_.start(scene, time.now());
  });
  simulation_->start();
  using Clock = std::chrono::steady_clock;
  constexpr auto frameInterval = std::chrono::nanoseconds(1'000'000'000 / 60);
  try {
    while (!window_.shouldClose()) {
      const auto frameStart = Clock::now();
      window_.pollEvents();
      simulation_->submitKeyboard(engine::KeyboardState::capture(input_));
      if (auto frame = simulation_->takeRenderFrame())
        scene_ = std::move(frame->scene);
      if (auto failure = simulation_->failure())
        std::rethrow_exception(failure);
      drawFrame(renderer_, scene_);
      renderer_.present();
      std::this_thread::sleep_until(frameStart + frameInterval);
    }
  } catch (...) {
    simulation_->stop();
    throw;
  }
  simulation_->stop();
}

} // namespace hollowkin
