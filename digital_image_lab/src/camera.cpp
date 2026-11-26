#include <algorithm>
#include <cmath>
#include <fstream>
#include <stdexcept>
#include "lab/image.hpp"

namespace lab {
namespace {
LabRgb blend(LabRgb a, LabRgb b, double t) {
  t = std::clamp(t, 0.0, 1.0);
  return {static_cast<std::uint8_t>(a.r + (b.r - a.r) * t),
          static_cast<std::uint8_t>(a.g + (b.g - a.g) * t),
          static_cast<std::uint8_t>(a.b + (b.b - a.b) * t)};
}

// Normalized coordinates keep these illustrated landscapes independent of size.
// Distances use the aspect ratio so the sun stays round in wide images.
LabRgb nature_scene(int x, int y, const Config& c) {
  const double u = double(x) / (c.width - 1);
  const double v = double(y) / (c.height - 1);
  const double aspect = double(c.width) / c.height;
  const bool alpine = c.pattern == "alpine";
  const double horizon = alpine ? 0.59 : 0.55;
  LabRgb p = alpine ? blend({38, 100, 151}, {208, 232, 221}, v / horizon)
                    : blend({58, 44, 102}, {255, 175, 112}, v / horizon);
  const double sun_x = alpine ? 0.76 : 0.66;
  const double sun_y = alpine ? 0.20 : 0.43;
  const double distance = std::hypot((u - sun_x) * aspect, v - sun_y);
  p = blend(p, {255, 216, 157}, 0.32 * std::exp(-distance * distance / 0.025));
  if (distance < (alpine ? 0.045 : 0.075)) p = {255, 237, 184};

  if (alpine) {
    // Fold the mountain silhouette into the lake, then disturb its reflection.
    const bool water = v >= horizon;
    const double depth = std::max(0.0, (v - horizon) / (1.0 - horizon));
    const double sx = u + (water ? 0.006 * std::sin(v * 420) * depth : 0.0);
    const double sy = water ? 2 * horizon - v : v;
    const double far_ridge = 0.34 + 0.07 * std::sin(sx * 15 + 1.0)
                            + 0.035 * std::sin(sx * 34);
    const double peak = std::max(0.0, 1 - std::abs(sx - 0.39) / 0.26);
    const double near_ridge = 0.55 - 0.35 * peak
                             + 0.018 * std::sin(sx * 64);
    if (sy > far_ridge) p = {106, 147, 169};
    if (sy > near_ridge) {
      const double facets = 0.5 + 0.5 * std::sin(sx * 39 + sy * 13);
      p = blend({52, 91, 110}, {114, 153, 167}, facets);
      if (sy < near_ridge + 0.045 * peak * (1.3 + std::sin(sx * 85)))
        p = blend({194, 217, 223}, {246, 246, 227}, facets);
    }
    if (water) {
      p = blend(p, {12, 94, 108}, 0.38 + depth * 0.4);
      const double ripple = std::sin(v * 610 + 7 * std::sin(u * 23));
      p = blend(p, {157, 214, 206}, std::max(0.0, ripple - 0.87) * 0.65);
    }
    // Evergreen silhouettes frame the lake; each tree has a tapered canopy.
    for (int i = 0; i < 21; ++i) {
      const double tx = i < 11 ? i * 0.021 - 0.015 : 0.84 + (i - 11) * 0.019;
      const double base = 0.80 + 0.17 * (0.5 + 0.5 * std::sin(i * 2.7));
      const double height = 0.18 + 0.16 * (0.5 + 0.5 * std::cos(i * 1.9));
      const double t = (v - (base - height)) / height;
      if (t >= 0 && t <= 1 &&
          std::abs(u - tx) * aspect < height * 0.26 * t *
              (0.78 + 0.22 * std::cos(t * 36)))
        p = blend({10, 43, 44}, {23, 70, 62}, double(i % 3) / 2);
    }
  } else {
    if (v >= horizon) {
      const double depth = (v - horizon) / (1 - horizon);
      p = blend({139, 104, 142}, {22, 64, 94}, depth);
      const double wave = std::sin(v * 370 + 5 * std::sin(u * 18));
      p = blend(p, {219, 167, 164}, std::max(0.0, wave - 0.65) * 0.55);
      const double width = 0.025 + depth * 0.14;
      const double glow = std::exp(-std::pow((u - sun_x) / width, 2));
      p = blend(p, {255, 202, 131}, glow * (0.18 + 0.57 * std::max(0.0, wave)));
      const double shore = 0.89 + 0.05 * std::sin(u * 6 + 0.5);
      if (v > shore) p = blend({199, 153, 124}, {239, 200, 151}, (v - shore) * 7);
      if (std::abs(v - shore) < 0.006 + 0.002 * std::sin(u * 100))
        p = {245, 222, 189};
    }
    const double island = 0.566 - 0.085 * std::exp(-std::pow((u - 0.19) / 0.12, 2))
                          - 0.025 * std::exp(-std::pow((u - 0.31) / 0.06, 2));
    if (u < 0.42 && v > island && v < 0.58) p = {48, 57, 77};
    // A few distant birds above the warm horizon.
    for (int i = 0; i < 4; ++i) {
      const double dx = (u - (0.21 + i * 0.055)) * aspect;
      const double by = 0.28 + 0.028 * std::sin(i * 2.0);
      if (std::abs(dx) < 0.017 && std::abs(v - by + 0.32 * std::abs(dx)) < 0.0018)
        p = {56, 49, 75};
    }
  }
  return p;
}

LabRgb scene(int x, int y, const Config& c, int frame_index) {
  if (c.pattern == "alpine" || c.pattern == "sunset")
    return nature_scene(x, y, c);
  static const LabRgb bars[] = {{255, 255, 255}, {255, 255, 0}, {0, 255, 255},
                                {0, 255, 0},     {255, 0, 255}, {255, 0, 0},
                                {0, 0, 255},     {0, 0, 0}};
  if (c.pattern == "bars")
    return bars[std::min(7, x * 8 / c.width)];
  if (c.pattern == "checker")
    return ((x + y) % 2) ? LabRgb{0, 0, 255} : LabRgb{255, 0, 0};
  LabRgb p = {
      static_cast<std::uint8_t>(x * 255 / (c.width - 1)),
      static_cast<std::uint8_t>(y * 255 / (c.height - 1)),
      static_cast<std::uint8_t>((x + y) * 255 / (c.width + c.height - 2))};
  if (c.pattern == "moving") {
    const int side = std::max(2, std::min(c.width, c.height) / 5);
    const int left = (frame_index * 7) % (c.width - side + 1);
    const int top = (frame_index * 3) % (c.height - side + 1);
    if (x >= left && x < left + side && y >= top && y < top + side)
      p = {255, 255, 255};
  }
  return p;
}
}  // namespace

SensorFrame capture(const Config& c, int frame_index) {
  validate_dimensions(c.width, c.height);
  if (!c.input_alignment || c.input_alignment > 4096)
    throw std::invalid_argument("input alignment must be 1..4096 bytes");
  if (c.pattern != "bars" && c.pattern != "gradient" &&
      c.pattern != "checker" && c.pattern != "moving" &&
      c.pattern != "alpine" && c.pattern != "sunset")
    throw std::invalid_argument(
        "pattern must be bars, gradient, checker, moving, alpine, or sunset");
  if (frame_index < 0 || frame_index > 9999)
    throw std::invalid_argument("frame index out of range");
  SensorFrame f;
  f.width = c.width;
  f.height = c.height;
  f.format = c.input;
  const int bytes_per_pixel = c.input == Sensor::RGB24   ? 3
                              : c.input == Sensor::RGGB8 ? 1
                                                         : 2;
  f.row_bytes = static_cast<std::size_t>(c.width) * bytes_per_pixel;
  f.stride = lab_align_up(f.row_bytes, c.input_alignment);
  if (!f.stride || f.stride < f.row_bytes || f.stride % c.input_alignment)
    throw std::runtime_error("invalid input stride: check lab_align_up");
  f.bytes.assign(f.stride * c.height, 0xcd);
  if (!c.rgb_file.empty()) {
    if (c.input != Sensor::RGB24)
      throw std::invalid_argument("RGB file requires RGB24 input");
    std::ifstream in(c.rgb_file, std::ios::binary);
    if (!in || std::filesystem::file_size(c.rgb_file) != f.row_bytes * c.height)
      throw std::invalid_argument("RGB file size must equal width * height * 3");
    for (int y = 0; y < c.height; ++y)
      if (!in.read(reinterpret_cast<char*>(f.bytes.data() + y * f.stride),
                   static_cast<std::streamsize>(f.row_bytes)))
        throw std::runtime_error("cannot read RGB file");
    return f;
  }
  for (int y = 0; y < c.height; ++y)
    for (int x = 0; x < c.width; ++x) {
      const auto p = scene(x, y, c, frame_index);
      const auto offset = static_cast<std::size_t>(y) * f.stride +
                          static_cast<std::size_t>(x) * bytes_per_pixel;
      if (c.input == Sensor::RGB24) {
        f.bytes[offset] = p.r;
        f.bytes[offset + 1] = p.g;
        f.bytes[offset + 2] = p.b;
      } else {
        const auto channel = (y % 2 == 0 && x % 2 == 0) ? p.r
                             : (y % 2 && x % 2)         ? p.b
                                                        : p.g;
        if (c.input == Sensor::RGGB8)
          f.bytes[offset] = channel;
        else {
          const unsigned sample =
              (static_cast<unsigned>(channel) * 1023u + 127u) / 255u;
          const auto low = static_cast<std::uint8_t>(sample & 255u);
          const auto high = static_cast<std::uint8_t>(sample >> 8);
          f.bytes[offset] = c.input == Sensor::RGGB10BE ? high : low;
          f.bytes[offset + 1] = c.input == Sensor::RGGB10BE ? low : high;
        }
      }
    }
  return f;
}

RgbImage decode_sensor(const SensorFrame& f) {
  if (f.format != Sensor::RGB24)
    return demosaic(f);
  auto out = make_rgb(f.width, f.height);
  if (f.stride < static_cast<std::size_t>(f.width) * 3 ||
      f.bytes.size() != f.stride * f.height)
    throw std::invalid_argument("invalid RGB sensor buffer");
  for (int y = 0; y < f.height; ++y)
    for (int x = 0; x < f.width; ++x) {
      const auto offset = static_cast<std::size_t>(y) * f.stride +
                          static_cast<std::size_t>(x) * 3;
      out.at(x, y) = {f.bytes[offset], f.bytes[offset + 1],
                      f.bytes[offset + 2]};
    }
  return out;
}

void process(RgbImage& image, const Config& c) {
  for (auto& p : image.pixels) {
    p.r = lab_adjust_channel(p.r, c.gain, c.brightness);
    p.g = lab_adjust_channel(p.g, c.gain, c.brightness);
    p.b = lab_adjust_channel(p.b, c.gain, c.brightness);
    if (c.grayscale) {
      const auto gray = lab_rgb_to_yuv(p, c.matrix, LAB_FULL).y;
      p = {gray, gray, gray};
    }
  }
  if (c.flip_x)
    for (int y = 0; y < image.height; ++y)
      for (int x = 0; x < image.width / 2; ++x)
        std::swap(image.at(x, y), image.at(image.width - 1 - x, y));
}
}  // namespace lab
