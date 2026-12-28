#include "retronomicon/graphics/renderer/render_queue.h"

#include <algorithm>
#include <tuple>
#include <utility>

namespace retronomicon::graphics::renderer {

void RenderQueue::submit(DrawCommand command) {
    m_commands.push_back(std::move(command));
}

void RenderQueue::sort() {
    std::stable_sort(m_commands.begin(), m_commands.end(),
        [](const DrawCommand& a, const DrawCommand& b) {
            return std::tie(a.layer, a.zIndex) < std::tie(b.layer, b.zIndex);
        });
}

} // namespace retronomicon::graphics::renderer
