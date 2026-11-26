#include <fstream>
#include <iomanip>
#include <stdexcept>
#include "lab/image.hpp"

namespace lab {
namespace {
std::ofstream open_output(const std::filesystem::path& path) {
  std::ofstream stream;
  stream.exceptions(std::ios::badbit | std::ios::failbit);
  stream.open(path, std::ios::binary);
  return stream;
}
void put16(std::vector<std::uint8_t>& v, std::size_t at, unsigned n) {
  v.at(at) = static_cast<std::uint8_t>(n & 255u);
  v.at(at + 1) = static_cast<std::uint8_t>((n >> 8) & 255u);
}
void put32(std::vector<std::uint8_t>& v, std::size_t at, std::uint32_t n) {
  for (unsigned i = 0; i < 4; ++i)
    v.at(at + i) = static_cast<std::uint8_t>((n >> (8 * i)) & 255u);
}
}  // namespace

void write_bytes(const std::filesystem::path& path,
                 const std::vector<std::uint8_t>& bytes) {
  auto out = open_output(path);
  out.write(reinterpret_cast<const char*>(bytes.data()),
            static_cast<std::streamsize>(bytes.size()));
  out.close();
}
void write_bmp(const std::filesystem::path& path, const RgbImage& im) {
  // File layout is explicitly little endian; never serialize a padded C struct.
  const auto row = lab_align_up(static_cast<std::size_t>(im.width) * 3, 4);
  if (row < static_cast<std::size_t>(im.width) * 3 || row % 4)
    throw std::runtime_error("invalid BMP stride");
  const auto total = 54 + row * im.height;
  std::vector<std::uint8_t> data(total, 0);
  data[0] = 'B';
  data[1] = 'M';
  put32(data, 2, static_cast<std::uint32_t>(total));
  put32(data, 10, 54);
  put32(data, 14, 40);
  put32(data, 18, static_cast<std::uint32_t>(im.width));
  put32(data, 22, static_cast<std::uint32_t>(im.height));
  put16(data, 26, 1);
  put16(data, 28, 24);
  put32(data, 34, static_cast<std::uint32_t>(row * im.height));
  for (int y = 0; y < im.height; ++y)
    for (int x = 0; x < im.width; ++x) {
      const auto p = im.at(x, y);
      const auto i = 54 + static_cast<std::size_t>(im.height - 1 - y) * row +
                     static_cast<std::size_t>(x) * 3;
      data[i] = p.b;
      data[i + 1] = p.g;
      data[i + 2] = p.r;
    }
  write_bytes(path, data);
}

void write_metadata(const std::filesystem::path& path, const Frame& f,
                    const SensorFrame& sensor, const Config& c, int index,
                    double elapsed_ms, double mae, int max_error) {
  auto out = open_output(path);
  std::size_t active = 0;
  for (const auto& p : f.planes)
    active += p.row_bytes * p.rows;
  const bool subsampled = is_yuv(f.format) && f.format != Format::I444;
  const int depth =
      sensor.format == Sensor::RGGB10LE || sensor.format == Sensor::RGGB10BE
          ? 10
          : 8;
  out << std::fixed << std::setprecision(6)
      << "{\n  \"schema\": \"digital-image-lab-v1\",\n  \"frame_index\": "
      << index << ",\n  \"simulated_timestamp_us\": "
      << static_cast<std::uint64_t>(index * 1000000.0 / c.fps)
      << ",\n  \"width\": " << f.width << ",\n  \"height\": " << f.height
      << ",\n  \"pixel_format\": \"" << to_string(f.format)
      << "\",\n  \"raw_row_order\": \"top-to-bottom\"," << "\n  \"matrix\": "
      << (is_yuv(f.format) ? (f.matrix == LAB_BT709 ? "\"bt709\"" : "\"bt601\"")
                           : "null")
      << ",\n  \"range\": "
      << (is_yuv(f.format)
              ? (f.range == LAB_LIMITED ? "\"limited\"" : "\"full\"")
              : "\"full\"")
      << ",\n  \"chroma_filter\": "
      << (subsampled ? "\"box-average-quantized-samples\"" : "\"none\"") << ","
      << "\n  \"chroma_reconstruction\": "
      << (subsampled ? "\"nearest-within-block\"" : "\"none\"") << ","
      << "\n  \"plane_alignment_policy\": \"each-row-independently\","
      << "\n  \"padding_byte\": 205,\n  \"active_bytes\": " << active
      << ",\n  \"stored_bytes\": " << f.bytes.size() << ",\n  \"planes\": [\n";
  for (std::size_t i = 0; i < f.planes.size(); ++i) {
    const auto& p = f.planes[i];
    out << "    {\"name\": \"" << p.name << "\", \"offset\": " << p.offset
        << ", \"row_bytes\": " << p.row_bytes << ", \"stride\": " << p.stride
        << ", \"rows\": " << p.rows << "}"
        << (i + 1 < f.planes.size() ? "," : "") << "\n";
  }
  out << "  ],\n  \"input\": {\"pixel_format\": \"" << to_string(sensor.format)
      << "\", \"row_bytes\": " << sensor.row_bytes
      << ", \"stride\": " << sensor.stride
      << ", \"stored_bytes\": " << sensor.bytes.size()
      << ", \"sample_bit_depth\": " << depth
      << ", \"dumped\": " << (c.dump_input ? "true" : "false") << "},"
      << "\n  \"processing\": {\"gain\": " << c.gain
      << ", \"brightness\": " << c.brightness
      << ", \"grayscale\": " << (c.grayscale ? "true" : "false")
      << ", \"flip_x\": " << (c.flip_x ? "true" : "false") << "},"
      << "\n  \"cpu_pipeline_ms\": " << elapsed_ms
      << ",\n  \"roundtrip_rgb_mae\": " << mae
      << ",\n  \"roundtrip_max_channel_error\": " << max_error << "\n}\n";
  out.close();
}
}  // namespace lab
