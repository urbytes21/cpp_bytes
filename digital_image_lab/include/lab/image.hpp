#ifndef DIGITAL_IMAGE_LAB_IMAGE_HPP
#define DIGITAL_IMAGE_LAB_IMAGE_HPP

#include "lab/pixel_ops.h"
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace lab {

enum class Format { RGB24, BGR24, RGBP, GRAY8, I444, I422, NV16, UYVY, I420, NV12, NV21 };
enum class Sensor { RGB24, RGGB8, RGGB10LE, RGGB10BE };

struct Plane {
    std::string name;
    std::size_t offset = 0, row_bytes = 0, stride = 0, rows = 0;
};

struct Frame {
    int width = 0, height = 0;
    Format format = Format::RGB24;
    LabMatrix matrix = LAB_BT709;
    LabRange range = LAB_LIMITED;
    std::vector<Plane> planes;
    std::vector<std::uint8_t> bytes;
};

struct RgbImage {
    int width = 0, height = 0;
    std::vector<LabRgb> pixels;
    LabRgb &at(int x, int y) { return pixels.at(static_cast<std::size_t>(y) * width + x); }
    const LabRgb &at(int x, int y) const { return pixels.at(static_cast<std::size_t>(y) * width + x); }
};

struct SensorFrame {
    int width = 0, height = 0;
    Sensor format = Sensor::RGB24;
    std::size_t row_bytes = 0, stride = 0;
    std::vector<std::uint8_t> bytes;
};

struct Config {
    int width = 640, height = 480, frames = 1;
    double fps = 30, gain = 1, brightness = 0;
    std::size_t alignment = 64, input_alignment = 64;
    Sensor input = Sensor::RGGB8;
    Format output = Format::NV12;
    LabMatrix matrix = LAB_BT709;
    LabRange range = LAB_LIMITED;
    std::string pattern = "bars";
    std::filesystem::path rgb_file; // Optional tightly packed top-to-bottom RGB24 input.
    bool grayscale = false, flip_x = false, realtime = false, dump_input = true;
    std::filesystem::path out_dir = "output/demo";
};

std::string to_string(Format format);
std::string to_string(Sensor format);
Format parse_format(const std::string &name);
Sensor parse_sensor(const std::string &name);
bool is_yuv(Format format);
void validate_dimensions(int width, int height);
RgbImage make_rgb(int width, int height);
Frame make_frame(int width, int height, Format format, std::size_t alignment,
                 LabMatrix matrix = LAB_BT709, LabRange range = LAB_LIMITED);

/* CPU demo: vector owns storage; padding initialized to 0xCD, never a pixel. */
SensorFrame capture(const Config &config, int frame_index);
RgbImage decode_sensor(const SensorFrame &input);
RgbImage demosaic(const SensorFrame &input);
void process(RgbImage &image, const Config &config);

Frame encode(const RgbImage &image, Format format, std::size_t alignment,
             LabMatrix matrix, LabRange range);
RgbImage decode(const Frame &frame);
/* Exercise boundary: pack full-resolution YUV into I420/NV12/NV21. */
void pack420(const std::vector<LabYuv> &full, Frame &output);

void write_bytes(const std::filesystem::path &path, const std::vector<std::uint8_t> &bytes);
void write_bmp(const std::filesystem::path &path, const RgbImage &image);
void write_metadata(const std::filesystem::path &path, const Frame &frame,
                    const SensorFrame &input, const Config &config,
                    int index, double elapsed_ms, double mae, int max_error);

} // namespace lab
#endif
