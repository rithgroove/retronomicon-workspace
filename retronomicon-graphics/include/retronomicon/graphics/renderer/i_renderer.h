#pragma once

#include "retronomicon/graphics/texture/texture.h"
#include "retronomicon/math/vec2.h"
#include "retronomicon/math/rect.h"
#include "retronomicon/graphics/color.h"
#include "retronomicon/graphics/renderer/draw_command.h"
#include "retronomicon/graphics/renderer/viewport.h"

#include <cstddef>
#include <memory>
#include <optional>

namespace retronomicon::graphics::renderer {

using retronomicon::graphics::Texture;
using retronomicon::graphics::Color;
using retronomicon::math::Vec2;
using retronomicon::math::Rect;

/**
 * @brief Abstract interface for all rendering backends.
 *
 * Defines lifecycle and rendering responsibilities for any graphics API
 * (e.g., SDL, OpenGL, Vulkan). Implementations manage initialization,
 * drawing, and teardown of the rendering backend.
 */
class IRenderer {
public:
    virtual ~IRenderer() = default;

    // ------------------------------------------------------------
    // Lifecycle
    // ------------------------------------------------------------

    /**
     * @brief Initialize the renderer.
     */
    virtual void init() = 0;

    /**
     * @brief Clear the screen (usually called before drawing each frame).
     *
     * Drivers also pick up a changed output size here, so getWidth() and
     * getHeight() stay constant until the next clear. Clearing covers the
     * whole output and resets the viewport to it, one unit per pixel,
     * without a clip.
     */
    virtual void clear() = 0;

    /**
     * @brief Present the rendered frame to the screen.
     */
    virtual void show() = 0;

    /**
     * @brief Shutdown and release resources.
     */
    virtual void shutdown() = 0;

    /**
     * @brief Map later draws into part of the output, until the next clear.
     *
     * Draws outside the viewport are cut off.
     * Drivers that cannot draw yet may keep this default, which does nothing.
     *
     * @param viewport Destination in output pixels from the top left.
     * @param units    Size of the drawing area that fills the viewport.
     */
    virtual void setViewport(const Viewport& viewport, const Vec2& units) {
        (void)viewport;
        (void)units;
    }

    /**
     * @brief Limit later draws to a non-empty area, or remove the limit.
     *
     * Drivers that cannot draw yet may keep this default, which does nothing.
     *
     * @param area Output pixels from the top left, already inside the viewport.
     */
    virtual void setClip(const std::optional<Viewport>& area) { (void)area; }

    // ------------------------------------------------------------
    // Rendering
    // ------------------------------------------------------------

    /**
     * @brief Render a texture with position/scale (simple mode).
     *
     * @param texture Texture to render.
     * @param position Top-left position in world or screen space.
     * @param scale Scaling factors.
     * @param rotation Rotation in degrees (clockwise).
     * @param alpha Opacity (0.0f–1.0f).
     */
    virtual void render(std::shared_ptr<Texture> texture,
                        const Vec2& position,
                        const Vec2& scale,
                        float rotation = 0.0f,
                        float alpha = 1.0f) = 0;

    /**
     * @brief Render a textured quad with full control.
     *
     * This version allows specifying both source and destination rectangles,
     * rotation, alpha blending, and color tinting.
     *
     * @param texture Texture to render.
     * @param target  Position of the normalized anchor in drawing units, plus size.
     * @param source  Top-left pixel rectangle, truncated to whole texels. Empty or out-of-bounds crops are skipped.
     * @param rotation Clockwise degrees about the target anchor.
     * @param alpha    Opacity multiplier (0.0f = invisible, 1.0f = opaque).
     * @param color    Straight RGBA tint. Its alpha multiplies the separate opacity once.
     */
    virtual void renderQuad(std::shared_ptr<Texture> texture,
                            const Rect& target,
                            const Rect& source,
                            float rotation = 0.0f,
                            float alpha = 1.0f,
                            const Color& color = Color::White()) = 0;

    /**
     * @brief Render commands in order that share a texture and sampling mode.
     *
     * The caller has already applied the clip. Drivers can override this to
     * draw everything at once. The default draws one quad at a time and ignores
     * flipX, because renderQuad cannot express it.
     */
    virtual void renderBatch(const DrawCommand* commands, std::size_t count) {
        for (std::size_t i = 0; i < count; ++i) {
            const auto& command = commands[i];
            // renderQuad has a separate opacity argument. Apply alpha once.
            const Color rgb(command.tint.r(), command.tint.g(), command.tint.b(), 1.0f);
            renderQuad(command.texture, command.destination, command.source,
                       command.rotation, command.tint.a(), rgb);
        }
    }

    // ------------------------------------------------------------
    // Utilities
    // ------------------------------------------------------------

    /**
     * @return The output width in pixels, whatever the viewport.
     * It can exceed the window size on high-DPI displays.
     */
    virtual int getWidth() const = 0;

    /**
     * @return The output height in pixels. See getWidth().
     */
    virtual int getHeight() const = 0;
};

} // namespace retronomicon::graphics::renderer
