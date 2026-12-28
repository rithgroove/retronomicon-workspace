#pragma once

#include "retronomicon/graphics/color.h"
#include "retronomicon/graphics/texture/texture.h"
#include "retronomicon/math/rect.h"

namespace retronomicon::graphics::renderer {

struct DrawCommand {
    TexturePtr texture;
    math::Rect source;
    math::Rect destination;
    Color tint = Color::White();
    float rotation = 0.0f;
    int layer = 0;
    int zIndex = 0;
};

} // namespace retronomicon::graphics::renderer
