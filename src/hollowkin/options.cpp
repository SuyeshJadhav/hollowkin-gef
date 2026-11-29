#include <hollowkin/options.hpp>

#include <charconv>
#include <stdexcept>
#include <string>
#include <system_error>

namespace hollowkin {

Options parseOptions(int argc, const char *const *argv) {
  Options options;
  for (int i = 1; i < argc; ++i) {
    const std::string argument = argv[i];
    if (argument == "--heap") {
      options.mode = AllocationMode::Heap;
    } else if (argument == "--help") {
      options.help = true;
    } else if (argument == "--seed") {
      if (i + 1 >= argc)
        throw std::invalid_argument("missing value for --seed");
      const std::string value = argv[++i];
      std::uint32_t seed = 0;
      const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), seed);
      if (value.empty() || error != std::errc{} || end != value.data() + value.size())
        throw std::invalid_argument("--seed needs an unsigned number, got: " + value);
      options.seed = seed;
    } else {
      throw std::invalid_argument("unknown option: " + argument);
    }
  }
  return options;
}

} // namespace hollowkin
