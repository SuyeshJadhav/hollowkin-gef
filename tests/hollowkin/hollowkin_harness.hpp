#pragma once

#include <hollowkin/world.hpp>
#include <engine/entity.hpp>
#include <engine/keyboardState.hpp>

#include <cstdlib>
#include <initializer_list>
#include <utility>

namespace hollowkin_test {
namespace SC = engine::SC;

template <class... Keys> engine::KeyboardState K(Keys... keys) {
  engine::KeyboardState state;
  (state.setKey(keys, true), ...);
  return state;
}

struct Harness {
  engine::Scene scene;
  hollowkin::BattleWorld world;
  std::int64_t tick;
  engine::KeyboardState prev;

  explicit Harness(hollowkin::AllocationMode mode = hollowkin::AllocationMode::Pool,
                   std::uint32_t seed = 481, std::int64_t startTick = 0)
      : world({}, mode, seed), tick(startTick) {
    world.start(scene, tick);
  }

  Harness(hollowkin::AllocationMode mode, std::unique_ptr<hollowkin::DrawSource> draws,
          std::int64_t startTick = 0)
      : world({}, mode, std::move(draws)), tick(startTick) {
    world.start(scene, tick);
  }

  void step(const engine::KeyboardState &now) {
    world.step(scene, now, prev, tick, 1.f / 60.f);
    prev = now;
    ++tick;
  }
  void idle(int n) {
    for (int i = 0; i < n; ++i)
      step(K());
  }
  void hold(std::initializer_list<SC::SDL_Scancode> keys, int n) {
    engine::KeyboardState state;
    for (auto key : keys)
      state.setKey(key, true);
    for (int i = 0; i < n; ++i)
      step(state);
  }
  void tap(SC::SDL_Scancode key) {
    step(K(key));
    step(K());
  }
};

inline void draftKeys(Harness &h, hollowkin::Party picks) {
  for (int id : picks) {
    const int steps = id - h.world.cursor();
    for (int i = 0; i < std::abs(steps); ++i)
      h.tap(steps > 0 ? SC::SDL_SCANCODE_DOWN : SC::SDL_SCANCODE_UP);
    h.tap(SC::SDL_SCANCODE_RETURN);
  }
}

inline bool waitPhase(Harness &h, hollowkin::Phase phase) {
  for (int i = 0; i < 2000 && h.world.phase() != phase; ++i)
    h.idle(1);
  return h.world.phase() == phase;
}

inline bool picksApi(Harness &h, hollowkin::Party picks) {
  for (int id : picks)
    if (!h.world.draft().pick(id))
      return false;
  return h.world.lockDraft(h.scene, h.tick);
}
} // namespace hollowkin_test
