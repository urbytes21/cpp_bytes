#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <thread>
#include <utility>

#include "lab/image.hpp"

namespace {
std::string trim(const std::string& s) {
  const auto a = s.find_first_not_of(" \t\r\n"),
             b = s.find_last_not_of(" \t\r\n");
  return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}
int integer(const std::string& s) {
  std::size_t used = 0;
  const int n = std::stoi(s, &used);
  if (used != s.size())
    throw std::invalid_argument("not an integer: " + s);
  return n;
}
double number(const std::string& s) {
  std::size_t used = 0;
  const double n = std::stod(s, &used);
  if (used != s.size() || !std::isfinite(n))
    throw std::invalid_argument("not a finite number: " + s);
  return n;
}
bool boolean(const std::string& s) {
  if (s == "true" || s == "1")
    return true;
  if (s == "false" || s == "0")
    return false;
  throw std::invalid_argument("boolean must be true/false or 1/0");
}
void set(lab::Config& c, const std::string& key, const std::string& v) {
  if (key == "width")
    c.width = integer(v);
  else if (key == "height")
    c.height = integer(v);
  else if (key == "frames")
    c.frames = integer(v);
  else if (key == "fps")
    c.fps = number(v);
  else if (key == "gain")
    c.gain = number(v);
  else if (key == "brightness")
    c.brightness = number(v);
  else if (key == "align" || key == "input-align") {
    const int n = integer(v);
    if (n < 1 || n > 4096)
      throw std::invalid_argument(key + " must be 1..4096");
    if (key == "align")
      c.alignment = static_cast<std::size_t>(n);
    else
      c.input_alignment = static_cast<std::size_t>(n);
  } else if (key == "input")
    c.input = lab::parse_sensor(v);
  else if (key == "format")
    c.output = lab::parse_format(v);
  else if (key == "matrix") {
    if (v != "bt601" && v != "bt709")
      throw std::invalid_argument("matrix must be bt601 or bt709");
    c.matrix = v == "bt601" ? LAB_BT601 : LAB_BT709;
  } else if (key == "range") {
    if (v != "full" && v != "limited")
      throw std::invalid_argument("range must be full or limited");
    c.range = v == "full" ? LAB_FULL : LAB_LIMITED;
  } else if (key == "pattern")
    c.pattern = v;
  else if (key == "rgb-file")
    c.rgb_file = v;
  else if (key == "gray")
    c.grayscale = boolean(v);
  else if (key == "flip-x")
    c.flip_x = boolean(v);
  else if (key == "realtime")
    c.realtime = boolean(v);
  else if (key == "dump-input")
    c.dump_input = boolean(v);
  else if (key == "out-dir") {
    if (v.empty())
      throw std::invalid_argument("empty out-dir");
    c.out_dir = v;
  } else
    throw std::invalid_argument("unknown option: " + key);
}
void load_config(lab::Config& c, const std::string& path) {
  std::ifstream in(path);
  if (!in)
    throw std::runtime_error("cannot open config: " + path);
  std::string line;
  int line_number = 0;
  while (std::getline(in, line)) {
    ++line_number;
    line = trim(line);
    if (line.empty() || line[0] == '#')
      continue;
    const auto equal = line.find('=');
    if (equal == std::string::npos)
      throw std::runtime_error("config line " + std::to_string(line_number) +
                               " needs key=value");
    try {
      set(c, trim(line.substr(0, equal)), trim(line.substr(equal + 1)));
    } catch (const std::exception& e) {
      throw std::runtime_error(path + ":" + std::to_string(line_number) + ": " +
                               e.what());
    }
  }
}
void help() {
  std::cout << R"HELP(Digital Image Lab | C99 + C++17
Usage: image_lab [--config FILE] [--OPTION VALUE ...]
Defaults are in parentheses. CLI options always override the config file.

--input       rgb24 | rggb8 | rggb10le | rggb10be       (rggb8)
--format      rgb24 | bgr24 | rgbp | gray8 | i444 | i422 |
              nv16 | uyvy | i420 | nv12 | nv21          (nv12)
--width N --height N                                   (640,480)
--pattern     bars | gradient | checker | moving        (bars)
              alpine | sunset
--rgb-file PATH   Read packed RGB24 pixels instead of a generated scene;
                  requires --input rgb24 and matching --width/--height.
--frames N --fps N                                     (1,30)
--align N --input-align N                              (64,64)
--matrix      bt601 | bt709                            (bt709)
--range       limited | full                           (limited)
--gain N --brightness N                                (1,0)
--gray true/false --flip-x true/false                   (false,false)
--realtime true/false --dump-input true/false           (false,true)
--out-dir PATH                                        (output/demo)
--help

Each frame creates .raw, .json, _processed.bmp, _preview.bmp,
and (by default) _input.raw. The preview decodes the OUTPUT bytes.
Choose a new/empty output directory for each run. Existing results are protected.
)HELP";
}
}  // namespace

int main(int argc, char** argv) {
  try {
    lab::Config c;
    std::vector<std::pair<std::string, std::string>> overrides;
    std::string config;
    for (int i = 1; i < argc; ++i) {
      const std::string arg = argv[i];
      if (arg == "--help") {
        help();
        return 0;
      }
      if (arg.rfind("--", 0) != 0 || i + 1 >= argc)
        throw std::invalid_argument("expected --option value; use --help");
      const std::string value = argv[++i];
      if (arg == "--config") {
        if (!config.empty())
          throw std::invalid_argument("use only one --config");
        config = value;
      } else
        overrides.emplace_back(arg.substr(2), value);
    }
    if (!config.empty())
      load_config(c, config);
    for (const auto& kv : overrides)
      set(c, kv.first, kv.second);
    lab::validate_dimensions(c.width, c.height);
    if (!c.rgb_file.empty()) {
      if (c.input != lab::Sensor::RGB24)
        throw std::invalid_argument("--rgb-file requires --input rgb24");
      const auto expected = static_cast<std::uintmax_t>(c.width) * c.height * 3;
      if (std::filesystem::file_size(c.rgb_file) != expected)
        throw std::invalid_argument(
            "RGB file size must equal width * height * 3");
    }
    if (c.frames < 1 || c.frames > 10000)
      throw std::invalid_argument("frames must be 1..10000");
    if (c.fps < 0.1 || c.fps > 1000)
      throw std::invalid_argument("fps must be 0.1..1000");
    if (c.gain < 0 || c.gain > 8 || c.brightness < -255 || c.brightness > 255)
      throw std::invalid_argument(
          "gain must be 0..8; brightness must be -255..255");
    if (c.pattern != "bars" && c.pattern != "gradient" &&
        c.pattern != "checker" && c.pattern != "moving" &&
        c.pattern != "alpine" && c.pattern != "sunset")
      throw std::invalid_argument("unknown pattern");
    // Validate layout before creating files, including even-dimension rules.
    const auto layout = lab::make_frame(c.width, c.height, c.output,
                                        c.alignment, c.matrix, c.range);
    if (std::filesystem::exists(c.out_dir) &&
        !std::filesystem::is_empty(c.out_dir))
      throw std::runtime_error(
          "output directory is not empty; choose a new --out-dir");
    std::filesystem::create_directories(c.out_dir);
    std::cout << lab::to_string(c.input) << " -> RGB processing -> "
              << lab::to_string(c.output) << " | " << c.width << "x" << c.height
              << " | " << layout.bytes.size() << " bytes/frame\n";
    for (const auto& p : layout.planes)
      std::cout << "  " << p.name << ": offset=" << p.offset
                << ", active/row=" << p.row_bytes << ", stride=" << p.stride
                << ", rows=" << p.rows << "\n";
    const auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < c.frames; ++i) {
      if (c.realtime)
        std::this_thread::sleep_until(
            start +
            std::chrono::duration_cast<std::chrono::steady_clock::duration>(
                std::chrono::duration<double>(i / c.fps)));
      const auto begin = std::chrono::steady_clock::now();
      const auto sensor = lab::capture(c, i);
      auto rgb = lab::decode_sensor(sensor);
      lab::process(rgb, c);
      const auto output =
          lab::encode(rgb, c.output, c.alignment, c.matrix, c.range);
      const auto preview = lab::decode(output);
      const double elapsed = std::chrono::duration<double, std::milli>(
                                 std::chrono::steady_clock::now() - begin)
                                 .count();
      std::uint64_t sum = 0;
      int maximum = 0;
      for (std::size_t k = 0; k < rgb.pixels.size(); ++k) {
        const auto a = rgb.pixels[k], b = preview.pixels[k];
        for (int error : {std::abs(int(a.r) - b.r), std::abs(int(a.g) - b.g),
                          std::abs(int(a.b) - b.b)}) {
          sum += static_cast<unsigned>(error);
          maximum = std::max(maximum, error);
        }
      }
      const double mae = static_cast<double>(sum) / (rgb.pixels.size() * 3.0);
      std::ostringstream name;
      name << "frame_" << std::setw(4) << std::setfill('0') << i;
      const auto base = c.out_dir / name.str();
      lab::write_bytes(base.string() + ".raw", output.bytes);
      if (c.dump_input)
        lab::write_bytes(base.string() + "_input.raw", sensor.bytes);
      lab::write_bmp(base.string() + "_processed.bmp", rgb);
      lab::write_bmp(base.string() + "_preview.bmp", preview);
      lab::write_metadata(base.string() + ".json", output, sensor, c, i,
                          elapsed, mae, maximum);
      std::cout << name.str() << ": " << std::fixed << std::setprecision(2)
                << elapsed << " ms CPU, RGB MAE=" << mae << ", max=" << maximum
                << "\n";
    }
    std::cout << "Saved to " << c.out_dir.string() << "\n";
    return 0;
  } catch (const std::exception& e) {
    std::cerr << "Error: " << e.what() << "\n";
    return 1;
  }
}
