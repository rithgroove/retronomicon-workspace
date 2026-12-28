#include "retronomicon/graphics/renderer/rendering_server.h"
#include <utility>

namespace retronomicon::graphics::renderer {

void RenderingServer::beginFrame() {
    m_queue.clear();
    m_renderer.clear();
}

void RenderingServer::submit(DrawCommand command) {
    if (command.texture) m_queue.submit(std::move(command));
}

void RenderingServer::endFrame() {
    m_queue.sort();
    for (const auto& cmd : m_queue.commands()) {
        // The legacy driver API has a separate opacity argument.
        const Color rgb(cmd.tint.r(), cmd.tint.g(), cmd.tint.b(), 1.0f);
        m_renderer.renderQuad(cmd.texture, cmd.destination, cmd.source,
                              cmd.rotation, cmd.tint.a(), rgb);
    }
    m_renderer.show();
    m_queue.clear();
}

} // namespace retronomicon::graphics::renderer
