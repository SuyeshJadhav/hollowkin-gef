#include <hollowkin/app/hollowkin_app.hpp>

#include <engine/keyboardState.hpp>
#include <engine/log.hpp>

#include <chrono>
#include <exception>
#include <thread>

#ifndef GAME_FONT_PATH
#error "GAME_FONT_PATH must be defined for the Hollowkin app"
#endif

namespace hollowkin {

HollowkinApp::HollowkinApp(Options options)
    : options_(options),
      window_("Hollowkin | Arrows move | Enter confirm | Esc back | Tab party | R restart", 1280,
              720),
      renderer_(window_), world_({}, options.mode, options.seed) {
  renderer_.setScalingMode(engine::ScalingMode::Proportional);
}

void HollowkinApp::run() {
  font_ = renderer_.loadFont(GAME_FONT_PATH, 24.f);
  engine::log::info("hollowkin: start mode={} seed={}",
                    options_.mode == AllocationMode::Pool ? "pool" : "heap", options_.seed);
  simulation_ = std::make_unique<engine::SimulationThread>(
      scene_, gameTime_, [this](const engine::TickContext &ctx) {
        world_.step(ctx.scene, ctx.keyboard, ctx.previousKeyboard, ctx.tick, ctx.dt);
      });
  // The world and its HUD are created on the sim thread, where the Scene lives.
  simulation_->post([this](engine::Scene &scene, engine::Timeline &time) {
    world_.attachHud(scene, font_);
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
      renderFrame(renderer_, scene_);
      std::this_thread::sleep_until(frameStart + frameInterval);
    }
  } catch (...) {
    simulation_->stop();
    throw;
  }
  simulation_->stop();
}

} // namespace hollowkin
