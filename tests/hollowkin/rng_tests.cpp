#include <hollowkin/rng.hpp>
#include "scripted_draws.hpp"
#include <stdexcept>
#include "test_support.hpp"

#define req(...) test::require((__VA_ARGS__), __FILE__ ": " #__VA_ARGS__)

using namespace hollowkin;

int main() {
  return test::run([] {
    using hollowkin_test::ScriptedDraws;
    Rng standard(5489);
    for (int i = 0; i < 9999; ++i)
      standard.nextRaw();
    req(standard.nextRaw() == 4123659995u);
    req(acceptDraw(0, 39) == 0u && acceptDraw(77, 39) == 38u);
    req(acceptDraw(4294967273u, 39) == 38u);
    req(!acceptDraw(4294967274u, 39) && !acceptDraw(4294967295u, 39));
    req(acceptDraw(UINT32_MAX, 256) == 255u && acceptDraw(UINT32_MAX, 2) == 1u);
    req(acceptDraw(123, 1) == 0u && acceptDraw(UINT32_MAX, 65536) == 65535u);

    Rng a(481), b(481);
    int first[5];
    for (int &value : first) {
      value = a.draw(39);
      req(value == b.draw(39) && value >= 0 && value < 39);
    }
    a.restart();
    for (int value : first)
      req(a.draw(39) == value);
    for (int i = 0; i < 1000; ++i) {
      const int byte = a.draw(256), coin = a.draw(2);
      req(byte >= 0 && byte < 256 && (coin == 0 || coin == 1));
    }
    for (int invalid : {-1, 0, 65537}) {
      bool threw = false;
      try { a.draw(invalid); } catch (const std::invalid_argument &) { threw = true; }
      req(threw);
    }
    ScriptedDraws script{3, 0};
    req(script.draw(256) == 3);
    script.restart();
    req(script.draw(39) == 0);
    req(script.requested == std::vector<int>{256, 39});
    bool exhausted = false;
    try { script.draw(2); } catch (const std::runtime_error &) { exhausted = true; }
    req(exhausted);
    for (int invalid : {-1, 2}) {
      ScriptedDraws bad{invalid};
      bool threw = false;
      try { bad.draw(2); } catch (const std::runtime_error &) { threw = true; }
      req(threw);
    }
  });
}
