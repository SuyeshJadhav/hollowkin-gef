#include <hollowkin/app/hollowkin_app.hpp>
#include <hollowkin/hud.hpp>

namespace hollowkin {

void drawFrame(engine::Renderer &renderer, const engine::Scene &scene) {
  renderer.clear({12, 10, 20, 255});
  // Shape iteration is unordered. Draw the backdrop before all shapes and text.
  // The app's proportional mode maps 1920x1080 logical units to 1280x720 pixels.
  for (const auto &[id, background] : scene.all<HudBackground>())
    renderer.drawTexture(background.texture, scene.transform(id).position, {1920.f, 1080.f});
  for (bool detail : {false, true})
    for (const auto &[id, panel] : scene.all<HudUnderlay>())
      if (panel.detail == detail)
        renderer.drawTexture(panel.texture, scene.transform(id).position, panel.size);
  renderer.drawEntities(scene);
}

} // namespace hollowkin
