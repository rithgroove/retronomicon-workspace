#include "retronomicon/graphics/renderer/render_queue.h"
#include "retronomicon/graphics/renderer/quad_parameters.h"

#include <algorithm>
#include <tuple>
#include <utility>

namespace retronomicon::graphics::renderer {
namespace {
bool isCrop(const DrawCommand& command) {
    return QuadParameters(command.destination, command.source, 1, command.tint).isCrop(*command.texture);
}

bool sameClip(const std::optional<math::Rect>& a, const std::optional<math::Rect>& b) {
    if (!a || !b) return !a && !b;
    return a->getX() == b->getX() && a->getY() == b->getY() &&
           a->getWidth() == b->getWidth() && a->getHeight() == b->getHeight();
}
} // namespace

void RenderQueue::submit(DrawCommand command) {
    m_commands.push_back(std::move(command));
}

void RenderQueue::sort() {
    const auto before = [](const DrawCommand& a, const DrawCommand& b) {
        return std::tie(a.view, a.layer, a.zIndex) < std::tie(b.view, b.layer, b.zIndex);
    };
    // Scenes are often submitted in order already.
    if (std::is_sorted(m_commands.begin(), m_commands.end(), before)) return;
    std::stable_sort(m_commands.begin(), m_commands.end(), before);
}

std::vector<DrawBatch> RenderQueue::batches() const {
    std::vector<DrawBatch> result;
    for (std::size_t i = 0; i < m_commands.size(); ++i) {
        if (!result.empty()) {
            const auto& first = m_commands[result.back().first];
            const auto& next = m_commands[i];
            if (first.texture == next.texture && sameClip(first.clip, next.clip) &&
                (!first.texture || isCrop(first) == isCrop(next))) {
                ++result.back().count;
                continue;
            }
        }
        result.push_back({i, 1});
    }
    return result;
}

} // namespace retronomicon::graphics::renderer
