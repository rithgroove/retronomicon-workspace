#pragma once

#include "retronomicon/graphics/renderer/i_renderer.h"
#include "retronomicon/graphics/renderer/render_queue.h"

namespace retronomicon::graphics::renderer {

// The application owns the renderer and its initialization/shutdown.
class RenderingServer {
public:
    explicit RenderingServer(IRenderer& renderer) : m_renderer(renderer) {}

    void beginFrame();
    void submit(DrawCommand command);
    void endFrame();

private:
    IRenderer& m_renderer;
    RenderQueue m_queue;
};

} // namespace retronomicon::graphics::renderer
