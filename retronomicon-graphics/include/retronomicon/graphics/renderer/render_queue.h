#pragma once

#include "retronomicon/graphics/renderer/draw_command.h"
#include <cstddef>
#include <vector>

namespace retronomicon::graphics::renderer {

// Consecutive commands that share a texture, sampling mode, and clip.
struct DrawBatch {
    std::size_t first = 0;
    std::size_t count = 0;
};

class RenderQueue {
public:
    void submit(DrawCommand command);
    void sort();
    // Split the current order into batches. This never reorders commands.
    std::vector<DrawBatch> batches() const;
    const std::vector<DrawCommand>& commands() const { return m_commands; }
    void clear() { m_commands.clear(); }

private:
    std::vector<DrawCommand> m_commands;
};

} // namespace retronomicon::graphics::renderer
