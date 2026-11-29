#pragma once

#include <hollowkin/options.hpp>
#include <hollowkin/world.hpp>

#include <engine/entity.hpp>
#include <engine/inputHandler.hpp>
#include <engine/renderer.hpp>
#include <engine/simulationThread.hpp>
#include <engine/timeline.hpp>
#include <engine/window.hpp>

#include <memory>

namespace hollowkin {

engine::FontId loadHudFont(engine::Renderer &);
void renderFrame(engine::Renderer &, const engine::Scene &);

class HollowkinApp {
public:
  explicit HollowkinApp(Options options);
  void run();

private:
  Options options_;
  // Window must outlive its renderer; members are destroyed in reverse order.
  engine::Window window_;
  engine::Renderer renderer_;
  engine::InputHandler input_;
  engine::Timeline realTime_;
  engine::Timeline gameTime_{realTime_, 60};
  engine::Scene scene_;
  engine::FontId font_{};
  BattleWorld world_;
  // Stop the worker before destroying anything its callbacks reference: keep this last.
  std::unique_ptr<engine::SimulationThread> simulation_;
};

} // namespace hollowkin
