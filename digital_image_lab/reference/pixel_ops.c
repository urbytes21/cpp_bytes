#include "lab/pixel_ops.h"
#include <math.h>
#include <stdint.h>

static uint8_t quantize(double value, double lo, double hi) {
  if (value < lo)
    value = lo;
  if (value > hi)
    value = hi;
  return (uint8_t)floor(value + 0.5);
}

static void coefficients(LabMatrix matrix, double* kr, double* kb) {
  *kr = matrix == LAB_BT709 ? 0.2126 : 0.299;
  *kb = matrix == LAB_BT709 ? 0.0722 : 0.114;
}

size_t lab_align_up(size_t row_bytes, size_t alignment) {
  size_t remainder, extra;
  if (alignment == 0)
    return 0;
  remainder = row_bytes % alignment;
  extra = remainder == 0 ? 0 : alignment - remainder;
  if (row_bytes > SIZE_MAX - extra)
    return 0;
  return row_bytes + extra;
}

uint16_t lab_load_raw10(const uint8_t bytes[2], int big_endian) {
  unsigned word = big_endian ? ((unsigned)bytes[0] << 8) | bytes[1]
                             : ((unsigned)bytes[1] << 8) | bytes[0];
  return (uint16_t)(word & 0x03ffu);
}

LabYuv lab_rgb_to_yuv(LabRgb rgb, LabMatrix matrix, LabRange range) {
  double kr, kb, kg, y, cb, cr;
  LabYuv out;
  coefficients(matrix, &kr, &kb);
  kg = 1.0 - kr - kb;
  y = (kr * rgb.r + kg * rgb.g + kb * rgb.b) / 255.0;
  cb = (rgb.b / 255.0 - y) / (2.0 * (1.0 - kb));
  cr = (rgb.r / 255.0 - y) / (2.0 * (1.0 - kr));
  if (range == LAB_LIMITED) {
    out.y = quantize(16.0 + 219.0 * y, 16, 235);
    out.u = quantize(128.0 + 224.0 * cb, 16, 240);
    out.v = quantize(128.0 + 224.0 * cr, 16, 240);
  } else {
    out.y = quantize(255.0 * y, 0, 255);
    out.u = quantize(128.0 + 255.0 * cb, 0, 255);
    out.v = quantize(128.0 + 255.0 * cr, 0, 255);
  }
  return out;
}

LabRgb lab_yuv_to_rgb(LabYuv in, LabMatrix matrix, LabRange range) {
  double kr, kb, kg, y, cb, cr, r, b, g;
  LabRgb out;
  coefficients(matrix, &kr, &kb);
  kg = 1.0 - kr - kb;
  y = range == LAB_LIMITED ? (in.y - 16.0) / 219.0 : in.y / 255.0;
  cb = (in.u - 128.0) / (range == LAB_LIMITED ? 224.0 : 255.0);
  cr = (in.v - 128.0) / (range == LAB_LIMITED ? 224.0 : 255.0);
  r = y + 2.0 * (1.0 - kr) * cr;
  b = y + 2.0 * (1.0 - kb) * cb;
  g = (y - kr * r - kb * b) / kg;
  out.r = quantize(255.0 * r, 0, 255);
  out.g = quantize(255.0 * g, 0, 255);
  out.b = quantize(255.0 * b, 0, 255);
  return out;
}

uint8_t lab_average(const uint8_t* values, size_t count) {
  unsigned sum = 0;
  size_t i;
  if (count == 0 || count > 4)
    return 0;
  for (i = 0; i < count; ++i)
    sum += values[i];
  return (uint8_t)((sum + count / 2) / count);
}

uint8_t lab_adjust_channel(uint8_t value, double gain, double offset) {
  return quantize(value * gain + offset, 0, 255);
}
