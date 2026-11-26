#ifndef DIGITAL_IMAGE_LAB_PIXEL_OPS_H
#define DIGITAL_IMAGE_LAB_PIXEL_OPS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum { LAB_BT601 = 0, LAB_BT709 = 1 } LabMatrix;
typedef enum { LAB_FULL = 0, LAB_LIMITED = 1 } LabRange;
typedef struct { uint8_t r, g, b; } LabRgb;
typedef struct { uint8_t y, u, v; } LabYuv;

/* Return 0 if alignment is zero or the result would overflow SIZE_MAX. */
size_t lab_align_up(size_t row_bytes, size_t alignment);
/* Right-aligned 10-bit sample in a 16-bit word; ignore the upper six bits. */
uint16_t lab_load_raw10(const uint8_t bytes[2], int big_endian);
/* Inputs are already gamma-coded R'G'B' code values, not linear light. */
LabYuv lab_rgb_to_yuv(LabRgb rgb, LabMatrix matrix, LabRange range);
LabRgb lab_yuv_to_rgb(LabYuv yuv, LabMatrix matrix, LabRange range);
/* Rounded arithmetic mean; caller supplies 1..4 samples. */
uint8_t lab_average(const uint8_t *values, size_t count);
/* round(clamp(value * gain + offset, 0, 255)); finite inputs required. */
uint8_t lab_adjust_channel(uint8_t value, double gain, double offset);

#ifdef __cplusplus
}
#endif
#endif
