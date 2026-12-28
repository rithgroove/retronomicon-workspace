#pragma once

#include "retronomicon/graphics/renderer/camera.h"
#include "retronomicon/graphics/renderer/i_renderer.h"
#include "retronomicon/graphics/renderer/render_queue.h"

#include <cstddef>
#include <optional>
#include <vector>

namespace retronomicon::graphics::renderer {

// Work done by one completed frame.
struct FrameStatistics {
    std::size_t submittedCommands = 0; // accepted into the queue
    std::size_t batches = 0;           // renderer calls. Drivers may split or merge them.
    std::size_t textureChanges = 0;    // includes the first texture of the frame
};

// The application owns the renderer and its initialization/shutdown.
class RenderingServer {
public:
    explicit RenderingServer(IRenderer& renderer) : m_renderer(renderer) {}

    // Draw in a fixed resolution, scaled and centered in the output. The bars
    // keep the clear color. Applies from the next frame. A size that is not
    // positive restores one unit per output pixel.
    void setLogicalSize(int width, int height);

    // The drawing area in the units used by submitted commands.
    int getWidth() const { return hasLogicalSize() ? m_logicalWidth : m_renderer.getWidth(); }
    int getHeight() const { return hasLogicalSize() ? m_logicalHeight : m_renderer.getHeight(); }

    // Convert output pixels, such as a mouse position, to drawing units.
    // Points on the bars fall outside [0, width) x [0, height).
    Vec2 outputToDrawing(const Vec2& pixels) const;

    // A frame starts with one view that covers the drawing area and no camera.
    void beginFrame();

    // Send later commands through a camera into part of the drawing area.
    // Everything in a view draws over earlier views, whatever its layer.
    // Throws if the zoom is not positive or a clip is still pushed.
    void beginView(const Camera& camera);
    void beginView(const Camera& camera, const Rect& area);

    // Limit later commands to an area in the current view's units.
    // Nested clips intersect. Pop each clip before the next view or the frame end.
    void pushClip(const Rect& area);
    void popClip();

    // Commands without a texture or with nothing left after clipping are dropped.
    void submit(DrawCommand command);
    void endFrame();

    // The last completed frame. Unchanged while the next one is being collected.
    /// The part of the world that the current view shows, from its top-left corner.
    /// Renderables can use it to skip what is out of sight.
    Rect visibleArea() const;

    const FrameStatistics& statistics() const { return m_statistics; }

private:
    using Clip = std::optional<Rect>; // drawing units, empty means unlimited

    bool hasLogicalSize() const { return m_logicalWidth > 0; }
    Viewport viewport() const;
    void startView(const Camera& camera, const Rect& area, const Clip& clip);
    Rect toDrawing(const Rect& rect) const;

    int m_logicalWidth = 0;
    int m_logicalHeight = 0;

    Camera m_camera;
    Rect m_viewArea;
    int m_view = 0;
    std::vector<Clip> m_clips{std::nullopt}; // the first entry belongs to the view

    IRenderer& m_renderer;
    RenderQueue m_queue;
    FrameStatistics m_statistics;
};

} // namespace retronomicon::graphics::renderer
