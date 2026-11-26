/* Student workspace. Build using LAB_STUDENT=ON or build.sh/build.ps1 student.
 * These safe placeholders compile, but deliberately fail the exercise tests.
 * Function contracts: include/lab/pixel_ops.h. Hints: docs/LAB_GUIDE.md.
 */
#include "lab/pixel_ops.h"

size_t lab_align_up(size_t row_bytes, size_t alignment) {
    /* TODO 1: support any alignment, reject zero, detect SIZE_MAX overflow. */
    (void)row_bytes; (void)alignment;
    return 0;
}
uint16_t lab_load_raw10(const uint8_t bytes[2], int big_endian) {
    /* TODO 2: assemble two bytes explicitly, then keep the low 10 bits. */
    (void)bytes; (void)big_endian;
    return 0;
}
LabYuv lab_rgb_to_yuv(LabRgb rgb, LabMatrix matrix, LabRange range) {
    /* TODO 3: use normalized R'G'B', Kr/Kb, offsets, scales and clipping. */
    LabYuv out = {0,0,0};
    (void)rgb; (void)matrix; (void)range;
    return out;
}
LabRgb lab_yuv_to_rgb(LabYuv yuv, LabMatrix matrix, LabRange range) {
    /* TODO 4: undo offsets/scales, apply inverse matrix, clip and round. */
    LabRgb out = {0,0,0};
    (void)yuv; (void)matrix; (void)range;
    return out;
}
uint8_t lab_average(const uint8_t *values, size_t count) {
    /* TODO 5: use a wider accumulator and round half upward; count is 1..4. */
    (void)values; (void)count;
    return 0;
}
uint8_t lab_adjust_channel(uint8_t value, double gain, double offset) {
    /* TODO 6: gain, then offset, then clamp and round. */
    (void)value; (void)gain; (void)offset;
    return 0;
}
