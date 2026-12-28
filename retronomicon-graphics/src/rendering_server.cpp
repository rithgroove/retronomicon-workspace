#include "retronomicon/graphics/renderer/rendering_server.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace retronomicon::graphics::renderer {
namespace {
// Clips use top-left corners. Resolve the anchor once so they can be compared.
Rect fromCorner(const Rect& rect) {
    return {rect.getX() - rect.getWidth() * rect.getAnchor().getX(),
            rect.getY() - rect.getHeight() * rect.getAnchor().getY(),
            rect.getWidth(), rect.getHeight()};
}

std::optional<Rect> intersect(const std::optional<Rect>& a, const Rect& b) {
    if (!a) return b;
    const float left = std::max(a->getX(), b.getX());
    const float top = std::max(a->getY(), b.getY());
    const float right = std::min(a->getX() + a->getWidth(), b.getX() + b.getWidth());
    const float bottom = std::min(a->getY() + a->getHeight(), b.getY() + b.getHeight());
    return Rect(left, top, std::max(0.0f, right - left), std::max(0.0f, bottom - top));
}

bool isEmpty(const std::optional<Rect>& clip) {
    return clip && (clip->getWidth() <= 0 || clip->getHeight() <= 0);
}

// Round edges instead of sizes so that neighbouring areas share a boundary.
Viewport toPixels(const Rect& clip, const Viewport& viewport, float scaleX, float scaleY) {
    const auto edge = [](float value, float scale, int offset, int length) {
        return offset + static_cast<int>(std::lround(std::clamp(value * scale, 0.0f, float(length))));
    };
    const int left = edge(clip.getX(), scaleX, viewport.x, viewport.width);
    const int right = edge(clip.getX() + clip.getWidth(), scaleX, viewport.x, viewport.width);
    const int top = edge(clip.getY(), scaleY, viewport.y, viewport.height);
    const int bottom = edge(clip.getY() + clip.getHeight(), scaleY, viewport.y, viewport.height);
    return {left, top, right - left, bottom - top};
}
} // namespace

void RenderingServer::setLogicalSize(int width, int height) {
    const bool valid = width > 0 && height > 0;
    m_logicalWidth = valid ? width : 0;
    m_logicalHeight = valid ? height : 0;
}

Viewport RenderingServer::viewport() const {
    return letterbox(m_renderer.getWidth(), m_renderer.getHeight(), getWidth(), getHeight());
}

Vec2 RenderingServer::outputToDrawing(const Vec2& pixels) const {
    const Viewport area = viewport();
    if (area.width <= 0 || area.height <= 0) return pixels;
    return {(pixels.x - area.x) * getWidth() / area.width,
            (pixels.y - area.y) * getHeight() / area.height};
}

void RenderingServer::beginFrame() {
    m_queue.clear();
    m_renderer.clear();
    if (hasLogicalSize()) {
        m_renderer.setViewport(viewport(), Vec2(getWidth(), getHeight()));
    }
    m_clips.clear(); // Recover if the previous frame was abandoned.
    m_clips.emplace_back();
    m_view = -1;
    startView(Camera{}, Rect(0, 0, getWidth(), getHeight()), std::nullopt);
}

void RenderingServer::beginView(const Camera& camera) {
    startView(camera, Rect(0, 0, getWidth(), getHeight()), std::nullopt);
}

void RenderingServer::beginView(const Camera& camera, const Rect& area) {
    const Rect corner = fromCorner(area);
    startView(camera, corner, corner);
}

void RenderingServer::startView(const Camera& camera, const Rect& area, const Clip& clip) {
    if (!(camera.zoom > 0) || !std::isfinite(camera.zoom)) {
        throw std::invalid_argument("Camera zoom must be positive");
    }
    if (m_clips.size() != 1) throw std::logic_error("Pop every clip before starting a view");
    m_camera = camera;
    m_viewArea = area;
    m_clips.front() = clip;
    ++m_view;
}

Rect RenderingServer::toDrawing(const Rect& rect) const {
    const Rect view = m_camera.toView(rect, Vec2(m_viewArea.getWidth(), m_viewArea.getHeight()));
    return {math::Point(view.getX() + m_viewArea.getX(), view.getY() + m_viewArea.getY()),
            view.getAnchor(), view.getWidth(), view.getHeight()};
}

Rect RenderingServer::visibleArea() const {
    const Vec2 size(m_viewArea.getWidth(), m_viewArea.getHeight());
    const Vec2 corner = m_camera.toWorld(Vec2(0, 0), size);
    return {corner.x, corner.y, size.x / m_camera.zoom, size.y / m_camera.zoom};
}

void RenderingServer::pushClip(const Rect& area) {
    m_clips.push_back(intersect(m_clips.back(), fromCorner(toDrawing(area))));
}

void RenderingServer::popClip() {
    if (m_clips.size() == 1) throw std::logic_error("popClip without pushClip");
    m_clips.pop_back();
}

void RenderingServer::submit(DrawCommand command) {
    if (!command.texture) return;
    command.clip = command.clip
        ? intersect(m_clips.back(), fromCorner(toDrawing(*command.clip))) : m_clips.back();
    if (isEmpty(command.clip)) return;
    command.destination = toDrawing(command.destination);
    command.view = m_view;
    m_queue.submit(std::move(command));
}

void RenderingServer::endFrame() {
    if (m_clips.size() != 1) throw std::logic_error("Pop every clip before ending the frame");
    m_queue.sort();
    const auto& commands = m_queue.commands();
    const auto batches = m_queue.batches();
    const Viewport area = viewport();

    FrameStatistics statistics;
    statistics.submittedCommands = commands.size();
    const Texture* previous = nullptr;
    bool clipped = false;
    for (const auto& batch : batches) {
        const auto& first = commands[batch.first];
        if (first.clip) {
            const Viewport pixels = toPixels(*first.clip, area, float(area.width) / getWidth(),
                                             float(area.height) / getHeight());
            if (pixels.width <= 0 || pixels.height <= 0) continue;
            m_renderer.setClip(pixels);
        } else if (clipped) {
            m_renderer.setClip(std::nullopt);
        }
        clipped = first.clip.has_value();
        m_renderer.renderBatch(&first, batch.count);
        ++statistics.batches;
        if (first.texture.get() != previous) ++statistics.textureChanges;
        previous = first.texture.get();
    }
    if (clipped) m_renderer.setClip(std::nullopt);
    m_renderer.show();
    m_queue.clear();
    m_statistics = statistics;
}

} // namespace retronomicon::graphics::renderer
