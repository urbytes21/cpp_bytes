#include <stdexcept>
#include "lab/image.hpp"

namespace lab {
void pack420(const std::vector<LabYuv>& full, Frame& out) {
  if (out.format != Format::I420 && out.format != Format::NV12 &&
      out.format != Format::NV21)
    throw std::invalid_argument("pack420 requires I420/NV12/NV21");
  if (full.size() != static_cast<std::size_t>(out.width) * out.height)
    throw std::invalid_argument("incorrect full-resolution YUV buffer size");
  auto put = [&](std::size_t plane, int y, int x, std::uint8_t v) {
    const auto& p = out.planes.at(plane);
    out.bytes.at(p.offset + static_cast<std::size_t>(y) * p.stride + x) = v;
  };
  for (int y = 0; y < out.height; ++y)
    for (int x = 0; x < out.width; ++x)
      put(0, y, x, full[static_cast<std::size_t>(y) * out.width + x].y);
  for (int y = 0; y < out.height; y += 2)
    for (int x = 0; x < out.width; x += 2) {
      std::uint8_t us[4], vs[4];
      int k = 0;
      for (int dy = 0; dy < 2; ++dy)
        for (int dx = 0; dx < 2; ++dx) {
          const auto p =
              full[static_cast<std::size_t>(y + dy) * out.width + x + dx];
          us[k] = p.u;
          vs[k] = p.v;
          ++k;
        }
      const auto u = lab_average(us, 4), v = lab_average(vs, 4);
      if (out.format == Format::I420) {
        put(1, y / 2, x / 2, u);
        put(2, y / 2, x / 2, v);
      } else {
        put(1, y / 2, x, out.format == Format::NV12 ? u : v);
        put(1, y / 2, x + 1, out.format == Format::NV12 ? v : u);
      }
    }
}
}  // namespace lab
