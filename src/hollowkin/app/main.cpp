#include <hollowkin/app/hollowkin_app.hpp>
#include <hollowkin/options.hpp>

#include <engine/log.hpp>

#include <exception>

int main(int argc, char **argv) {
  try {
    engine::log::init();
    const hollowkin::Options options = hollowkin::parseOptions(argc, argv);
    if (options.help) {
      engine::log::info("Usage: hollowkin [--heap] [--seed N] [--help]");
      return 0;
    }
    hollowkin::HollowkinApp app(options);
    app.run();
  } catch (const std::exception &error) {
    engine::log::error("Hollowkin: {}", error.what());
    return 1;
  }
  return 0;
}
