#include "test_support.hpp"

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>

#define req(...) test::require((__VA_ARGS__), __FILE__ ": " #__VA_ARGS__)

namespace {
void checkBackground(const std::filesystem::path &path) {
  req(std::filesystem::is_regular_file(path));
  std::ifstream png(path, std::ios::binary);
  // PNG signature, followed by a 13-byte IHDR chunk and its big-endian dimensions.
  constexpr std::array<unsigned char, 16> prefix{
      137, 'P', 'N', 'G', 13, 10, 26, 10, 0, 0, 0, 13, 'I', 'H', 'D', 'R'};
  std::array<unsigned char, 24> header{};
  png.read(reinterpret_cast<char *>(header.data()), header.size());
  req(png.good());
  req(std::equal(prefix.begin(), prefix.end(), header.begin()));
  const auto readDimension = [&](std::size_t offset) {
    unsigned int value = 0;
    for (auto byte = offset; byte < offset + 4; ++byte)
      value = (value << 8) | header[byte];
    return value;
  };
  req(readDimension(16) == 1280);
  req(readDimension(20) == 720);
}
} // namespace

int main() {
  return test::run([] {
    const std::filesystem::path assets = HOLLOWKIN_ASSET_DIR;
    if (!std::filesystem::exists(assets))
      return;
    checkBackground(assets / "backgrounds/draft.png");
    checkBackground(assets / "backgrounds/battle.png");
  });
}
