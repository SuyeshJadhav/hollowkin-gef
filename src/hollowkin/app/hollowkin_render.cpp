#include <hollowkin/app/hollowkin_app.hpp>

namespace hollowkin {

void renderFrame(engine::Renderer &renderer, const engine::Scene &scene) {
  renderer.clear({12, 10, 20, 255});
  renderer.drawEntities(scene);
  renderer.present();
}

} // namespace hollowkin
