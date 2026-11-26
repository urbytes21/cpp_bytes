#include "lab/image.hpp"
#include <stdexcept>

namespace lab {
RgbImage demosaic(const SensorFrame &input) {
    /* TODO 7: RGGB; preserve measured channels, average matching 3x3
     * neighbors for missing channels. Use input.stride, skip out-of-bounds
     * neighbors, decode RAW10 via lab_load_raw10 and scale to 8-bit.
     * Do not clamp a neighbor coordinate: that can change Bayer parity.
     */
    (void)input;
    throw std::runtime_error("TODO 7: implement demosaic in exercises/demosaic.cpp");
}
}
