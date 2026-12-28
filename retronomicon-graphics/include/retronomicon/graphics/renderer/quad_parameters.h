#pragma once

#include "retronomicon/graphics/color.h"
#include "retronomicon/graphics/texture/texture.h"
#include "retronomicon/math/rect.h"
#include <algorithm>
#include <cmath>

namespace retronomicon::graphics::renderer {

inline const Color defaultClearColor = Color::fromBytes(25, 25, 50);

// Resolve the shared draw contract once, before translating to driver types.
struct QuadParameters {
    math::Rect source;
    math::Vec2 pivot;
    Color tint;

    QuadParameters(const math::Rect& target, const math::Rect& crop, float opacity, const Color& color)
        : source(std::trunc(crop.getX()), std::trunc(crop.getY()),
                 std::trunc(crop.getWidth()), std::trunc(crop.getHeight())),
          pivot(target.getWidth() * target.getAnchor().getX(),
                target.getHeight() * target.getAnchor().getY()),
          tint(color.withAlpha(color.a() * std::clamp(opacity, 0.0f, 1.0f))) {}

    bool fits(const Texture& texture) const {
        return source.getX() >= 0 && source.getY() >= 0 &&
               source.getWidth() > 0 && source.getHeight() > 0 &&
               source.getX() + source.getWidth() <= texture.getWidth() &&
               source.getY() + source.getHeight() <= texture.getHeight();
    }

    bool isCrop(const Texture& texture) const {
        return source.getWidth() != texture.getWidth() || source.getHeight() != texture.getHeight();
    }
};

} // namespace retronomicon::graphics::renderer
