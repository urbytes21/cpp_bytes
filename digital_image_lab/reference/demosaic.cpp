#include <stdexcept>
#include "lab/image.hpp"

namespace lab {
namespace {
int color_at(int x, int y) {
  if (!(y % 2) && !(x % 2))
    return 0;  // R
  if (y % 2 && x % 2)
    return 2;  // B
  return 1;    // G
}
}  // namespace

RgbImage demosaic(const SensorFrame& f) {
  if (f.format == Sensor::RGB24)
    throw std::invalid_argument("demosaic expects Bayer input");
  auto out = make_rgb(f.width, f.height);
  const std::size_t step = f.format == Sensor::RGGB8 ? 1 : 2;
  if (f.stride < static_cast<std::size_t>(f.width) * step ||
      f.bytes.size() != f.stride * f.height)
    throw std::invalid_argument("invalid Bayer sensor buffer");
  const auto sample = [&](int x, int y) -> unsigned {
    const auto offset = static_cast<std::size_t>(y) * f.stride +
                        static_cast<std::size_t>(x) * step;
    return step == 1
               ? f.bytes[offset]
               : lab_load_raw10(&f.bytes[offset], f.format == Sensor::RGGB10BE);
  };
  for (int y = 0; y < f.height; ++y)
    for (int x = 0; x < f.width; ++x) {
      std::uint8_t result[3];
      for (int c = 0; c < 3; ++c) {
        unsigned sum = 0, count = 0;
        if (color_at(x, y) == c) {
          sum = sample(x, y);
          count = 1;
        } else
          for (int dy = -1; dy <= 1; ++dy)
            for (int dx = -1; dx <= 1; ++dx) {
              const int nx = x + dx, ny = y + dy;
              if (nx >= 0 && ny >= 0 && nx < f.width && ny < f.height &&
                  color_at(nx, ny) == c) {
                sum += sample(nx, ny);
                ++count;
              }
            }
        if (!count)
          throw std::runtime_error("no same-color Bayer neighbor");
        const unsigned value = (sum + count / 2) / count;
        result[c] = static_cast<std::uint8_t>(
            step == 1 ? value : (value * 255u + 511u) / 1023u);
      }
      out.at(x, y) = {result[0], result[1], result[2]};
    }
  return out;
}
}  // namespace lab
