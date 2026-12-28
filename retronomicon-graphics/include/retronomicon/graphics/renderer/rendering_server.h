#pragma once

#include "retronomicon/graphics/renderer/i_renderer.h"
#include "retronomicon/graphics/renderer/render_queue.h"

#include <cstddef>

namespace retronomicon::graphics::renderer {

// Work done by one completed frame. Drivers may batch or skip renderer calls,
// so rendererCalls is not a count of GPU draw calls.
struct FrameStatistics {
    std::size_t submittedCommands = 0; // accepted into the queue
    std::size_t rendererCalls = 0;
    std::size_t textureChanges = 0;    // includes the first texture of the frame
};

// The application owns the renderer and its initialization/shutdown.
class RenderingServer {
public:
    explicit RenderingServer(IRenderer& renderer) : m_renderer(renderer) {}

    void beginFrame();
    void submit(DrawCommand command);
    void endFrame();

    // The last completed frame. Unchanged while the next one is being collected.
    const FrameStatistics& statistics() const { return m_statistics; }

private:
    IRenderer& m_renderer;
    RenderQueue m_queue;
    FrameStatistics m_statistics;
};

} // namespace retronomicon::graphics::renderer
