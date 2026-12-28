#pragma once

#include "retronomicon/graphics/color.h"
#include "retronomicon/graphics/texture/texture.h"
#include "retronomicon/math/rect.h"

#include <optional>

namespace retronomicon::graphics::renderer {

struct DrawCommand {
    TexturePtr texture;
    math::Rect source;
    math::Rect destination;
    Color tint = Color::White();
    float rotation = 0.0f;
    int layer = 0;
    int zIndex = 0;
    // An unrotated area that limits drawing, in the same units as destination.
    std::optional<math::Rect> clip;
    // Set by RenderingServer. Later views draw over earlier ones.
    int view = 0;
    // Mirrors the image left to right inside destination. Rotation is applied afterwards.
    bool flipX = false;
};

} // namespace retronomicon::graphics::renderer
