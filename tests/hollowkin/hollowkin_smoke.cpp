// Link the production entry point as game_main and wrap SDL keyboard reads.
#ifdef main
#undef main
#endif
#include <SDL3/SDL.h>

#include <array>
#include <atomic>
#include <chrono>
#include <thread>

using namespace std::chrono_literals;

namespace {
std::atomic<SDL_Scancode> pressed{SDL_SCANCODE_UNKNOWN};
std::atomic<int> keyboardReads{0};
std::atomic<bool> finished{false};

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
  std::thread input(script);
  const int result = game_main(argc, argv);
  finished = true;
  input.join();
  return result;
}
