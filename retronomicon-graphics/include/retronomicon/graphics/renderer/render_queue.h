#pragma once

#include "retronomicon/graphics/renderer/draw_command.h"
#include <vector>

namespace retronomicon::graphics::renderer {

class RenderQueue {
public:
    void submit(DrawCommand command);
    void sort();
    const std::vector<DrawCommand>& commands() const { return m_commands; }
    void clear() { m_commands.clear(); }

private:
    std::vector<DrawCommand> m_commands;
};

} // namespace retronomicon::graphics::renderer
