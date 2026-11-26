#include <algorithm>
#include <limits>
#include <stdexcept>
#include <utility>
#include "lab/image.hpp"

namespace lab {
namespace {
constexpr std::uint8_t padding = 0xcd;

std::size_t checked_mul(std::size_t a, std::size_t b) {
  if (b && a > std::numeric_limits<std::size_t>::max() / b)
    throw std::overflow_error("buffer size overflow");
  return a * b;
}

void add_plane(Frame& f, const char* name, std::size_t row_bytes,
               std::size_t rows, std::size_t align) {
  const auto stride = lab_align_up(row_bytes, align);
  if (!stride || stride < row_bytes || stride % align != 0)
    throw std::runtime_error("invalid stride: check lab_align_up");
  const auto size = checked_mul(stride, rows);
  if (size > 256u * 1024u * 1024u - f.bytes.size())
    throw std::runtime_error("frame exceeds the lab's 256 MiB limit");
  f.planes.push_back({name, f.bytes.size(), row_bytes, stride, rows});
  f.bytes.resize(f.bytes.size() + size, padding);
}

std::uint8_t& byte(Frame& f, std::size_t plane, int row, std::size_t col) {
  const auto& p = f.planes.at(plane);
  return f.bytes.at(p.offset + static_cast<std::size_t>(row) * p.stride + col);
}
std::uint8_t byte(const Frame& f, std::size_t plane, int row, std::size_t col) {
  const auto& p = f.planes.at(plane);
  return f.bytes.at(p.offset + static_cast<std::size_t>(row) * p.stride + col);
}
}  // namespace

std::string to_string(Format f) {
  switch (f) {
    case Format::RGB24:
      return "rgb24";
    case Format::BGR24:
      return "bgr24";
    case Format::RGBP:
      return "rgbp";
    case Format::GRAY8:
      return "gray8";
    case Format::I444:
      return "i444";
    case Format::I422:
      return "i422";
    case Format::NV16:
      return "nv16";
    case Format::UYVY:
      return "uyvy";
    case Format::I420:
      return "i420";
    case Format::NV12:
      return "nv12";
    case Format::NV21:
      return "nv21";
  }
  throw std::invalid_argument("invalid output format");
}
std::string to_string(Sensor f) {
  switch (f) {
    case Sensor::RGB24:
      return "rgb24";
    case Sensor::RGGB8:
      return "rggb8";
    case Sensor::RGGB10LE:
      return "rggb10le";
    case Sensor::RGGB10BE:
      return "rggb10be";
  }
  throw std::invalid_argument("invalid sensor format");
}
Format parse_format(const std::string& s) {
  for (auto f : {Format::RGB24, Format::BGR24, Format::RGBP, Format::GRAY8,
                 Format::I444, Format::I422, Format::NV16, Format::UYVY,
                 Format::I420, Format::NV12, Format::NV21})
    if (to_string(f) == s)
      return f;
  throw std::invalid_argument("unknown output format: " + s);
}
Sensor parse_sensor(const std::string& s) {
  for (auto f :
       {Sensor::RGB24, Sensor::RGGB8, Sensor::RGGB10LE, Sensor::RGGB10BE})
    if (to_string(f) == s)
      return f;
  throw std::invalid_argument("unknown input format: " + s);
}
bool is_yuv(Format f) {
  return f != Format::RGB24 && f != Format::BGR24 && f != Format::RGBP &&
         f != Format::GRAY8;
}
void validate_dimensions(int w, int h) {
  if (w < 2 || h < 2 || w > 4096 || h > 2160)
    throw std::invalid_argument("dimensions must be 2..4096 by 2..2160");
}
RgbImage make_rgb(int w, int h) {
  validate_dimensions(w, h);
  return {w, h,
          std::vector<LabRgb>(checked_mul(static_cast<std::size_t>(w),
                                          static_cast<std::size_t>(h)))};
}

Frame make_frame(int w, int h, Format fmt, std::size_t align, LabMatrix matrix,
                 LabRange range) {
  validate_dimensions(w, h);
  if (!align || align > 4096)
    throw std::invalid_argument("alignment must be 1..4096 bytes");
  const bool sub420 =
      fmt == Format::I420 || fmt == Format::NV12 || fmt == Format::NV21;
  const bool sub422 =
      fmt == Format::I422 || fmt == Format::NV16 || fmt == Format::UYVY;
  if ((sub420 || sub422) && w % 2)
    throw std::invalid_argument("4:2:2/4:2:0 require even width");
  if (sub420 && h % 2)
    throw std::invalid_argument("4:2:0 requires even height");
  Frame f;
  f.width = w;
  f.height = h;
  f.format = fmt;
  f.matrix = matrix;
  f.range = range;
  switch (fmt) {
    case Format::RGB24:
    case Format::BGR24:
      add_plane(f, fmt == Format::RGB24 ? "RGB" : "BGR",
                static_cast<std::size_t>(w) * 3, h, align);
      break;
    case Format::RGBP:
      for (const auto* name : {"R", "G", "B"})
        add_plane(f, name, w, h, align);
      break;
    case Format::GRAY8:
      add_plane(f, "Gray", w, h, align);
      break;
    case Format::I444:
      for (const auto* name : {"Y", "U", "V"})
        add_plane(f, name, w, h, align);
      break;
    case Format::I422:
    case Format::I420:
      add_plane(f, "Y", w, h, align);
      for (const auto* name : {"U", "V"})
        add_plane(f, name, w / 2, sub420 ? h / 2 : h, align);
      break;
    case Format::NV16:
    case Format::NV12:
    case Format::NV21:
      add_plane(f, "Y", w, h, align);
      add_plane(f, fmt == Format::NV21 ? "VU" : "UV", w, sub420 ? h / 2 : h,
                align);
      break;
    case Format::UYVY:
      add_plane(f, "UYVY", static_cast<std::size_t>(w) * 2, h, align);
      break;
  }
  return f;
}

Frame encode(const RgbImage& im, Format fmt, std::size_t align,
             LabMatrix matrix, LabRange range) {
  Frame out = make_frame(im.width, im.height, fmt, align, matrix, range);
  if (!is_yuv(fmt)) {
    for (int y = 0; y < im.height; ++y)
      for (int x = 0; x < im.width; ++x) {
        const auto p = im.at(x, y);
        if (fmt == Format::RGBP) {
          byte(out, 0, y, x) = p.r;
          byte(out, 1, y, x) = p.g;
          byte(out, 2, y, x) = p.b;
        } else if (fmt == Format::GRAY8) {
          byte(out, 0, y, x) = lab_rgb_to_yuv(p, matrix, LAB_FULL).y;
        } else {
          byte(out, 0, y, 3u * x) = fmt == Format::RGB24 ? p.r : p.b;
          byte(out, 0, y, 3u * x + 1) = p.g;
          byte(out, 0, y, 3u * x + 2) = fmt == Format::RGB24 ? p.b : p.r;
        }
      }
    return out;
  }
  std::vector<LabYuv> full(im.pixels.size());
  std::transform(im.pixels.begin(), im.pixels.end(), full.begin(),
                 [=](LabRgb p) { return lab_rgb_to_yuv(p, matrix, range); });
  if (fmt == Format::I420 || fmt == Format::NV12 || fmt == Format::NV21) {
    pack420(full, out);
    return out;
  }
  for (int y = 0; y < im.height; ++y)
    for (int x = 0; x < im.width; ++x) {
      const auto p = full[static_cast<std::size_t>(y) * im.width + x];
      if (fmt == Format::I444) {
        byte(out, 0, y, x) = p.y;
        byte(out, 1, y, x) = p.u;
        byte(out, 2, y, x) = p.v;
      } else {
        if (fmt != Format::UYVY)
          byte(out, 0, y, x) = p.y;
        if (x % 2)
          continue;
        const auto q = full[static_cast<std::size_t>(y) * im.width + x + 1];
        const std::uint8_t us[] = {p.u, q.u}, vs[] = {p.v, q.v};
        const auto u = lab_average(us, 2), v = lab_average(vs, 2);
        if (fmt == Format::I422) {
          byte(out, 1, y, x / 2) = u;
          byte(out, 2, y, x / 2) = v;
        } else if (fmt == Format::NV16) {
          byte(out, 1, y, x) = u;
          byte(out, 1, y, x + 1) = v;
        } else {
          byte(out, 0, y, 2u * x) = u;
          byte(out, 0, y, 2u * x + 1) = p.y;
          byte(out, 0, y, 2u * x + 2) = v;
          byte(out, 0, y, 2u * x + 3) = q.y;
        }
      }
    }
  return out;
}

RgbImage decode(const Frame& f) {
  auto im = make_rgb(f.width, f.height);
  for (int y = 0; y < f.height; ++y)
    for (int x = 0; x < f.width; ++x) {
      LabRgb rgb{};
      LabYuv yuv{};
      const auto fmt = f.format;
      switch (fmt) {
        case Format::RGB24:
        case Format::BGR24: {
          const auto a = byte(f, 0, y, 3u * x), b = byte(f, 0, y, 3u * x + 1),
                     c = byte(f, 0, y, 3u * x + 2);
          rgb = fmt == Format::RGB24 ? LabRgb{a, b, c} : LabRgb{c, b, a};
          break;
        }
        case Format::RGBP:
          rgb = {byte(f, 0, y, x), byte(f, 1, y, x), byte(f, 2, y, x)};
          break;
        case Format::GRAY8: {
          const auto v = byte(f, 0, y, x);
          rgb = {v, v, v};
          break;
        }
        case Format::I444:
        case Format::I422:
        case Format::I420: {
          const int cx = fmt == Format::I444 ? x : x / 2,
                    cy = fmt == Format::I420 ? y / 2 : y;
          yuv = {byte(f, 0, y, x), byte(f, 1, cy, cx), byte(f, 2, cy, cx)};
          break;
        }
        case Format::NV12:
        case Format::NV21:
        case Format::NV16: {
          const int cy = fmt == Format::NV16 ? y : y / 2, cx = (x / 2) * 2;
          const auto a = byte(f, 1, cy, cx), b = byte(f, 1, cy, cx + 1);
          yuv = {byte(f, 0, y, x), fmt == Format::NV21 ? b : a,
                 fmt == Format::NV21 ? a : b};
          break;
        }
        case Format::UYVY: {
          const auto start = static_cast<std::size_t>(x / 2) * 4;
          yuv = {byte(f, 0, y, start + (x % 2 ? 3 : 1)), byte(f, 0, y, start),
                 byte(f, 0, y, start + 2)};
          break;
        }
      }
      if (is_yuv(fmt))
        rgb = lab_yuv_to_rgb(yuv, f.matrix, f.range);
      im.at(x, y) = rgb;
    }
  return im;
}
}  // namespace lab
