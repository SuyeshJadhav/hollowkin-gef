#include <hollowkin/options.hpp>
#include "test_support.hpp"

#include <initializer_list>

#define req(x) test::require((x), __FILE__ ": " #x)

using namespace hollowkin;

static Options parse(std::initializer_list<const char *> args) {
  return parseOptions(static_cast<int>(args.size()), args.begin());
}

static bool rejected(std::initializer_list<const char *> args) {
  try {
    parse(args);
    return false;
  } catch (const std::invalid_argument &) {
    return true;
  }
}

int main() {
  return test::run([] {
    const auto defaults = parse({"hk"});
    req(defaults.mode == AllocationMode::Pool);
    req(defaults.seed == 481);
    req(!defaults.help);
    const auto custom = parse({"hk", "--seed", "42", "--heap", "--help"});
    req(custom.mode == AllocationMode::Heap);
    req(custom.seed == 42);
    req(custom.help);
    req(rejected({"hk", "--seed"}));
    req(rejected({"hk", "--seed", "x"}));
    req(rejected({"hk", "--seed", "42x"}));
    req(rejected({"hk", "--seed", "-1"}));
    req(rejected({"hk", "--seed", "4294967296"}));
    req(rejected({"hk", "--bogus"}));
  });
}
