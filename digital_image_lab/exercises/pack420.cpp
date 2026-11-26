#include "lab/image.hpp"
#include <stdexcept>

namespace lab {
void pack420(const std::vector<LabYuv> &full, Frame &output) {
    /* TODO 8: copy every Y, average each 2x2 block's U/V, then write
     * Y+U+V (I420), Y+UV (NV12) or Y+VU (NV21). Address bytes using each
     * plane's offset and stride. Preserve 0xCD padding.
     */
    (void)full; (void)output;
    throw std::runtime_error("TODO 8: implement pack420 in exercises/pack420.cpp");
}
}
