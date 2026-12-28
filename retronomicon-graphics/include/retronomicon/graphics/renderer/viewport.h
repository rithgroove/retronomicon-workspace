#pragma once

#include <algorithm>
#include <cstdint>

namespace retronomicon::graphics::renderer {

// Output pixels, measured from the top left on every driver.
struct Viewport {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
};

// The largest centered area with the logical aspect ratio, to the nearest
// pixel. Returns an empty viewport when any size is not positive.
inline Viewport letterbox(int outputWidth, int outputHeight, int logicalWidth, int logicalHeight) {
    if (outputWidth <= 0 || outputHeight <= 0 || logicalWidth <= 0 || logicalHeight <= 0) return {};
    const auto scaled = [](std::int64_t length, std::int64_t numerator, std::int64_t denominator) {
        return static_cast<int>(std::max<std::int64_t>(1, (length * numerator + denominator / 2) / denominator));
    };
    int width = outputWidth, height = outputHeight;
    if (std::int64_t(outputWidth) * logicalHeight > std::int64_t(outputHeight) * logicalWidth) {
        width = scaled(outputHeight, logicalWidth, logicalHeight);
    } else {
        height = scaled(outputWidth, logicalHeight, logicalWidth);
    }
    return {(outputWidth - width) / 2, (outputHeight - height) / 2, width, height};
}

} // namespace retronomicon::graphics::renderer
