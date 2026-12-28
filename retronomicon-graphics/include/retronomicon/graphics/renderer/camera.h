#pragma once

#include "retronomicon/math/rect.h"
#include "retronomicon/math/vec2.h"

namespace retronomicon::graphics::renderer {

// Pan and uniform zoom from world units to a view. The default camera changes nothing.
struct Camera {
    math::Vec2 position;     // world point shown at the origin
    float zoom = 1.0f;       // must be positive
    math::Vec2 origin{0, 0}; // fraction of the view, so (0.5, 0.5) is its center

    math::Vec2 toView(const math::Vec2& world, const math::Vec2& viewSize) const {
        return {(world.x - position.x) * zoom + origin.x * viewSize.x,
                (world.y - position.y) * zoom + origin.y * viewSize.y};
    }

    math::Vec2 toWorld(const math::Vec2& view, const math::Vec2& viewSize) const {
        return {(view.x - origin.x * viewSize.x) / zoom + position.x,
                (view.y - origin.y * viewSize.y) / zoom + position.y};
    }

    // Rotation turns around the anchor, so moving the anchor moves the whole quad.
    math::Rect toView(const math::Rect& world, const math::Vec2& viewSize) const {
        const auto point = toView(math::Vec2(world.getX(), world.getY()), viewSize);
        return {math::Point(point.x, point.y), world.getAnchor(),
                world.getWidth() * zoom, world.getHeight() * zoom};
    }
};

} // namespace retronomicon::graphics::renderer
