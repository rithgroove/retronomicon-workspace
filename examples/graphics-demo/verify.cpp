// Compare each driver's back buffer with the same expected pixel values.
#ifdef DEMO_DIRECTX
// Before the engine, whose headers import std::byte next to Windows' own byte.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#include "retronomicon/component/camera_component.h"
#include "retronomicon/component/clip_component.h"
#include "retronomicon/component/screen_space_component.h"
#include "retronomicon/component/text_label_component.h"
#include "retronomicon/engine/game_engine.h"
#include "retronomicon/system/render_system.h"

#ifdef DEMO_SDL
#include "retronomicon/asset/sdl_font_asset.h"
#include "retronomicon/graphics/sdl_texture.h"
#include "retronomicon/graphics/sdl_window.h"
#include "retronomicon/graphics/renderer/sdl_renderer.h"
#include "retronomicon/input/sdl_raw_input.h"
#include "retronomicon/manager/sdl_texture_manager.h"
#elif defined(DEMO_DIRECTX)
#include "retronomicon/asset/directx_font_asset.h"
#include "retronomicon/graphics/directx_texture.h"
#include "retronomicon/graphics/renderer/directx_renderer.h"
#include "retronomicon/input/win32_raw_input.h"
#include "retronomicon/manager/directx_texture_manager.h"
#else
#include "retronomicon/asset/opengl_font_asset.h"
#include "retronomicon/graphics/opengl_texture.h"
#include "retronomicon/graphics/opengl_window.h"
#include "retronomicon/graphics/renderer/opengl_renderer.h"
#include "retronomicon/input/glfw_raw_input.h"
#include "retronomicon/manager/opengl_texture_manager.h"
#endif

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <vector>

namespace {
using namespace retronomicon;
using graphics::Color;
using math::Rect;
using Pixel = std::array<unsigned char, 4>;
constexpr int width = 320;
constexpr int height = 224;
constexpr Pixel background{25, 25, 50, 255};
constexpr Pixel border{255, 0, 255, 255};
constexpr Pixel red{255, 0, 0, 255}, green{0, 255, 0, 255};
constexpr Pixel blue{0, 0, 255, 255}, yellow{255, 255, 0, 255};
constexpr Pixel atlas[] = {
    border, border, border, border,
    border, red,    green,  border,
    border, blue,   yellow, border,
    border, border, border, border
};

#ifdef DEMO_SDL
using Driver = sdl::graphics::renderer::SDLRenderer;
using Font = sdl::asset::SDLFontAsset;
#elif defined(DEMO_DIRECTX)
using Driver = directx::DirectXRenderer;
using Font = directx::DirectXFontAsset;
#else
using Driver = opengl::graphics::renderer::OpenGLRenderer;
using Font = opengl::asset::OpenGLFontAsset;
#endif

class CaptureRenderer : public Driver {
public:
    using Driver::Driver;
    std::vector<Pixel> frame;

    void show() override {
        // Read before presentation. The back buffer is undefined after swapping.
        const int width = getWidth(), height = getHeight();
        frame.assign(width * height, Pixel{}); // Unread pixels must not look valid.
#ifdef DEMO_SDL
        // SDL only reads inside the viewport, so include the bars.
        setViewport({0, 0, width, height}, math::Vec2(width, height));
        SDL_Rect area{0, 0, width, height};
        if (SDL_RenderReadPixels(getRawRenderer(), &area, SDL_PIXELFORMAT_RGBA32,
                                 frame.data(), width * sizeof(Pixel)) != 0) {
            throw std::runtime_error(SDL_GetError());
        }
#elif defined(DEMO_DIRECTX)
        const auto pixels = readPixels();
        if (pixels.size() != frame.size() * sizeof(Pixel)) throw std::runtime_error("Direct3D readback failed");
        std::memcpy(frame.data(), pixels.data(), pixels.size());
#else
        glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, frame.data());
        if (glGetError() != GL_NO_ERROR) throw std::runtime_error("OpenGL readback failed");
        for (int y = 0; y < height / 2; ++y) {
            auto row = frame.begin() + y * width;
            std::swap_ranges(row, row + width, frame.begin() + (height - 1 - y) * width);
        }
#endif
        Driver::show();
    }
};

void submitLabels(graphics::renderer::RenderingServer& server,
                  const std::shared_ptr<graphics::ITextureFactory>& factory) {
    auto font = std::make_shared<Font>(TEST_FONT, 32);
    if (!font->load()) throw std::runtime_error("Could not load " TEST_FONT);
    for (int line = 0; line < 2; ++line) {
        auto label = std::make_shared<entity::Entity>();
        auto transform = label->addComponent<component::TransformComponent>();
        transform->setPosition(16, 4 + line * 60);
        transform->setAnchor(0, 0);
        auto tint = std::make_shared<Color>(1, 1, 1, line == 0 ? 1.0f : 0.5f);
        label->addComponent<component::TextLabelComponent>(font, tint, "RETRO")->generateTexture(factory);
        label->start();
        system::RenderSystem::submit(*label, server);
    }
}

bool verify(const std::vector<Pixel>& frame) {
    // Compare coverage to the opaque glyphs from the same font rasterizer.
    int peak = 0, halfPeak = 0, labelError = 0;
    for (int i = 0; i < width * 60; ++i) {
        for (int c = 0; c < 3; ++c) {
            const int full = frame[i][c];
            const int half = frame[i + 60 * width][c];
            const int expected = (full + background[c] + 1) / 2;
            labelError = std::max(labelError, std::abs(half - expected));
        }
        peak = std::max(peak, int(frame[i][0]));
        halfPeak = std::max(halfPeak, int(frame[i + 60 * width][0]));
    }

    int cropErrors = 0, rotationErrors = 0, alphaErrors = 0;
    for (int y = 120; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            Pixel expected = background;
            if (x >= 16 && x < 80 && y >= 152 && y < 184) {
                expected = atlas[5 + (x >= 48) + 4 * (y >= 168)];
            } else if (x >= 148 && x < 180 && y >= 136 && y < 200) {
                // Clockwise 90 degrees around (156,152), 16 right and 24 down
                // from the unrotated top-left. Left becomes top, top becomes right.
                expected = atlas[5 + (y >= 168) + 4 * (x < 164)];
            } else if (x >= 232 && x < 264 && y >= 152 && y < 184) {
                expected = {83, 19, 38, 255}; // red at 0.5 opacity times 0.5 tint alpha
            }
            for (int c = 0; c < 3; ++c) {
                if (std::abs(frame[y * width + x][c] - expected[c]) > 1) {
                    if (x < 112) ++cropErrors;
                    else if (x < 208) ++rotationErrors;
                    else ++alphaErrors;
                    break;
                }
            }
        }
    }
    std::cout << "Label red peaks (100%, 50%): " << peak << ", " << halfPeak
              << ", maximum channel error: " << labelError
              << "\nMismatched pixels: crop=" << cropErrors << ", rotation=" << rotationErrors
              << ", combined alpha=" << alphaErrors << '\n';
    return peak >= 254 && labelError <= 2 && !cropErrors && !rotationErrors && !alphaErrors;
}
// Mirrored quads keep their place, also when they are rotated.
bool verifyFlip(CaptureRenderer& renderer, graphics::renderer::RenderingServer& server,
                const graphics::TexturePtr& texture) {
    server.beginFrame();
    graphics::renderer::DrawCommand quad{texture, Rect(1, 1, 2, 2), Rect(16, 52, 64, 32)};
    server.submit(quad);
    quad.flipX = true;
    quad.destination = Rect(96, 52, 64, 32);
    server.submit(quad);
    quad.destination = Rect({220, 52}, {0.25f, 0.75f}, 64, 32);
    quad.rotation = 90;
    server.submit(quad);
    server.endFrame();
    const int w = renderer.getWidth();
    int errors = 0;
    for (int y = 0; y < renderer.getHeight(); ++y) {
        for (int x = 0; x < w; ++x) {
            Pixel expected = background;
            if (x >= 16 && x < 80 && y >= 52 && y < 84) {
                expected = atlas[5 + (x >= 48) + 4 * (y >= 68)];
            } else if (x >= 96 && x < 160 && y >= 52 && y < 84) {
                expected = atlas[5 + (x < 128) + 4 * (y >= 68)];
            } else if (x >= 212 && x < 244 && y >= 36 && y < 100) {
                // Turned clockwise after mirroring: right becomes top, top becomes right.
                expected = atlas[5 + (y < 68) + 4 * (x < 228)];
            }
            for (int c = 0; c < 3; ++c) {
                if (std::abs(renderer.frame[y * w + x][c] - expected[c]) > 1) {
                    ++errors;
                    break;
                }
            }
        }
    }
    std::cout << "Mirrored quads: mismatched pixels=" << errors << '\n';
    return errors == 0;
}

// Letters of different heights must stand on one line.
bool verifyBaseline(CaptureRenderer& renderer, graphics::renderer::RenderingServer& server,
                    const std::shared_ptr<graphics::ITextureFactory>& factory) {
    const std::string text = "ExitHalm";
    auto font = std::make_shared<Font>(TEST_FONT, 32);
    if (!font->load()) throw std::runtime_error("Could not load " TEST_FONT);
    auto label = std::make_shared<entity::Entity>();
    label->addComponent<component::TransformComponent>(16, 40)->setAnchor(0, 0);
    label->addComponent<component::TextLabelComponent>(
        font, std::make_shared<Color>(Color::White()), text)->generateTexture(factory);
    label->start();
    server.beginFrame();
    system::RenderSystem::submit(*label, server);
    server.endFrame();

    // Find the lowest lit pixel of each letter from the columns that its advance covers.
    const int w = renderer.getWidth(), h = renderer.getHeight();
    std::vector<int> bottoms;
    int left = 16;
    for (char c : text) {
        const int right = left + font->glyphTable().at(c).advanceX;
        int bottom = -1;
        for (int y = 0; y < h; ++y)
            for (int x = left; x < right && x < w; ++x)
                if (renderer.frame[y * w + x][0] > 128) bottom = y;
        bottoms.push_back(bottom);
        left = right;
    }
    const auto [low, high] = std::minmax_element(bottoms.begin(), bottoms.end());
    std::cout << "Text baseline: letters end between rows " << *low << " and " << *high << '\n';
    return *low >= 0 && *low == *high;
}

// Resize the live window and wait for the driver to notice.
template <typename Resize>
bool resizeOutput(CaptureRenderer& renderer, Resize resize) {
    const int oldWidth = renderer.getWidth(), oldHeight = renderer.getHeight();
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    resize();
    do {
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
#ifdef DEMO_SDL
        SDL_PumpEvents();
#elif defined(DEMO_DIRECTX)
        MSG message;
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&message);
#else
        glfwPollEvents();
#endif
        renderer.clear();
    } while ((renderer.getWidth() == oldWidth || renderer.getHeight() == oldHeight) &&
             std::chrono::steady_clock::now() < deadline);
    const int w = renderer.getWidth(), h = renderer.getHeight();
    if (w == oldWidth || h == oldHeight) {
        std::cout << "Resize: the output size did not change\n";
        return false;
    }
#ifdef DEMO_OPENGL
    // GLFW can report the new size before the GL back buffer has grown.
    // Present the cleared resize frame before capturing the corner pattern.
    renderer.Driver::show();
#endif
    return true;
}

template <typename Expected>
int countErrors(const CaptureRenderer& renderer, Expected expectedAt, int tolerance = 1) {
    const int w = renderer.getWidth(), h = renderer.getHeight();
    int errors = 0;
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const Pixel expected = expectedAt(x, y);
            for (int c = 0; c < 3; ++c) {
                if (std::abs(renderer.frame[y * w + x][c] - expected[c]) > tolerance) {
                    ++errors;
                    break;
                }
            }
        }
    }
    return errors;
}

// One unit must map to one pixel up to every edge.
bool verifyCorners(CaptureRenderer& renderer, graphics::renderer::RenderingServer& server,
                   const graphics::TexturePtr& texture) {
    constexpr int size = 16;
    const int w = renderer.getWidth(), h = renderer.getHeight();
    server.beginFrame();
    for (int x : {0, w - size})
        for (int y : {0, h - size})
            server.submit({texture, Rect(1, 1, 1, 1), Rect(x, y, size, size)});
    server.endFrame();
    if (renderer.getWidth() != w || renderer.getHeight() != h) {
        std::cout << "Resize: the output size changed again during the check\n";
        return false;
    }

    const int errors = countErrors(renderer, [&](int x, int y) -> const Pixel& {
        const bool corner = (x < size || x >= w - size) && (y < size || y >= h - size);
        return corner ? red : background;
    });
    std::cout << "Output " << w << 'x' << h << ": mismatched pixels=" << errors << '\n';
    return errors == 0;
}

// Fill past every edge of a logical area. The bars must keep the clear color.
bool verifyViewport(CaptureRenderer& renderer, graphics::renderer::RenderingServer& server,
                    const graphics::TexturePtr& texture, int logicalWidth, int logicalHeight,
                    graphics::renderer::Viewport area, int scale) {
    server.setLogicalSize(logicalWidth, logicalHeight);
    server.beginFrame();
    server.submit({texture, Rect(1, 2, 1, 1), Rect(-200, -200, logicalWidth + 400, logicalHeight + 400)});
    server.submit({texture, Rect(1, 1, 1, 1), Rect(0, 0, 10, 10)});
    server.submit({texture, Rect(2, 1, 1, 1), Rect(logicalWidth - 10, logicalHeight - 10, 10, 10)});
    // Covers (18,16) to (26,32) after turning clockwise around its anchor.
    server.submit({texture, Rect(2, 2, 1, 1), Rect({20, 20}, {0.25f, 0.75f}, 16, 8), Color::White(), 90});
    server.endFrame();
    server.setLogicalSize(0, 0);

    const int errors = countErrors(renderer, [&](int x, int y) -> const Pixel& {
        x -= area.x;
        y -= area.y;
        if (x < 0 || y < 0 || x >= area.width || y >= area.height) return background;
        x /= scale;
        y /= scale;
        if (x < 10 && y < 10) return red;
        if (x >= logicalWidth - 10 && y >= logicalHeight - 10) return green;
        if (x >= 18 && x < 26 && y >= 16 && y < 32) return yellow;
        return blue;
    });
    std::cout << "Logical " << logicalWidth << 'x' << logicalHeight << " at " << area.x << ',' << area.y
              << ' ' << area.width << 'x' << area.height << ": mismatched pixels=" << errors << '\n';
    return errors == 0;
}

bool report(const char* name, int errors) {
    std::cout << name << ": mismatched pixels=" << errors << '\n';
    return errors == 0;
}

// The scene is 80 x 40 units at four pixels per unit, with bars on the sides.
bool verifyClip(CaptureRenderer& renderer, graphics::renderer::RenderingServer& server,
                const graphics::TexturePtr& texture) {
    server.setLogicalSize(80, 40);
    server.beginFrame();
    const Rect everything(-200, -200, 600, 600);
    server.pushClip(Rect(10, 10, 30, 20));
    server.submit({texture, Rect(1, 2, 1, 1), everything});
    server.pushClip(Rect(25, 15, 100, 100));
    // Clips stay unrotated around a rotated quad.
    server.submit({texture, Rect(1, 1, 1, 1), Rect({30, 20}, {0.5f, 0.5f}, 400, 400), Color::White(), 45});
    server.popClip();
    server.popClip();
    server.submit({texture, Rect(2, 1, 1, 1), Rect(60, 30, 10, 10)});
    server.endFrame();
    server.setLogicalSize(0, 0);
    return report("Nested clips", countErrors(renderer, [](int px, int py) {
        const float x = (px - 80) / 4.0f, y = py / 4.0f;
        if (x >= 25 && x < 40 && y >= 15 && y < 30) return red;
        if (x >= 10 && x < 40 && y >= 10 && y < 30) return blue;
        if (x >= 60 && x < 70 && y >= 30) return green;
        return background;
    }));
}

// A solid rectangle at the entity's position.
class Block : public component::Component, public component::Renderable {
public:
    Block(graphics::TexturePtr texture, Rect source, float width, float height)
        : m_texture(std::move(texture)), m_source(source), m_width(width), m_height(height) {}
    void submit(graphics::renderer::RenderingServer& server) const override {
        const auto position = getOwner()->getComponent<component::TransformComponent>()->getRenderPosition();
        submitQuad(server, m_texture, m_source, Rect(position.x, position.y, m_width, m_height), 0);
    }

private:
    graphics::TexturePtr m_texture;
    Rect m_source;
    float m_width, m_height;
};

bool verifyViews(CaptureRenderer& renderer, graphics::renderer::RenderingServer& server,
                 const graphics::TexturePtr& texture) {
    auto root = std::make_shared<entity::Entity>("views");
    const auto add = [&](float x, float y) {
        auto entity = std::make_shared<entity::Entity>();
        root->addChildEntity(entity);
        entity->addComponent<component::TransformComponent>(x, y);
        return entity;
    };
    add(-30, -30)->addComponent<Block>(texture, Rect(1, 2, 1, 1), 1000.0f, 60.0f);
    add(0, 0)->addComponent<Block>(texture, Rect(1, 1, 1, 1), 20.0f, 20.0f);
    auto ui = add(0, 0);
    ui->addComponent<Block>(texture, Rect(2, 1, 1, 1), 10.0f, 10.0f);
    ui->addComponent<component::ScreenSpaceComponent>();
    for (int i = 0; i < 2; ++i) {
        auto camera = add(0, 0)->addComponent<component::CameraComponent>();
        camera->setViewport(i * 0.5f, 0, 0.5f, 1);
        camera->setZoom(i + 1);
    }
    root->start();
    server.beginFrame();
    system::RenderSystem::submitScene(*root, server);
    server.endFrame();
    return report("Two cameras and UI", countErrors(renderer, [](int x, int y) {
        if (x < 10 && y < 10) return green;
        const int zoom = x < 240 ? 1 : 2;
        const float worldX = float(x - (x < 240 ? 120 : 360)) / zoom;
        const float worldY = float(y - 80) / zoom;
        if (worldX >= 0 && worldX < 20 && worldY >= 0 && worldY < 20) return red;
        if (worldX >= -30 && worldY >= -30 && worldY < 30) return blue;
        return background;
    }));
}

// Three translucent quads share a texture, so they form one batch. Their
// order must still decide the blended color.
bool verifyTransparency(CaptureRenderer& renderer, graphics::renderer::RenderingServer& server,
                        const graphics::TexturePtr& texture) {
    const Rect areas[] = {Rect(20, 20, 200, 80), Rect(100, 40, 200, 80), Rect(180, 10, 40, 140)};
    const Rect sources[] = {Rect(1, 1, 1, 1), Rect(2, 1, 1, 1), Rect(1, 2, 1, 1)};
    const Pixel colors[] = {red, green, blue};
    server.beginFrame();
    for (int i = 0; i < 3; ++i)
        server.submit({texture, sources[i], areas[i], Color::White().withAlpha(0.5f)});
    server.endFrame();
    const bool oneBatch = server.statistics().batches == 1;
    if (!oneBatch) std::cout << "Overlapping transparency: expected one batch\n";
    return report("Overlapping transparency", countErrors(renderer, [&](int x, int y) {
        Pixel result = background;
        for (int i = 0; i < 3; ++i) {
            const auto& area = areas[i];
            if (x < area.getX() || x >= area.getX() + area.getWidth() ||
                y < area.getY() || y >= area.getY() + area.getHeight()) continue;
            for (int c = 0; c < 3; ++c) result[c] = (result[c] + colors[i][c] + 1) / 2;
        }
        return result;
    }, 2)) && oneBatch;
}

// Nine touching slices must not show the background between them when a
// camera places their edges between pixels.
bool verifySeams(CaptureRenderer& renderer, graphics::renderer::RenderingServer& server,
                 const graphics::TexturePtr& texture) {
    int gaps = 0;
    for (int step = 0; step < 12; ++step) {
        const float zoom = 1.07f + step * 0.13f, start = 3.3f + step * 0.21f;
        const float lengths[] = {7, 23, 5};
        server.beginFrame();
        server.beginView({{0, 0}, zoom});
        float y = start;
        for (float height : lengths) {
            float x = start;
            for (float width : lengths) {
                server.submit({texture, Rect(1, 1, 1, 1), Rect(x, y, width, height)});
                x += width;
            }
            y += height;
        }
        server.endFrame();
        const int first = int(std::ceil(start * zoom)) + 1;
        const int last = int(std::floor((start + 35) * zoom)) - 1;
        gaps += countErrors(renderer, [&](int px, int py) {
            const bool inside = px >= first && px < last && py >= first && py < last;
            return inside ? red : renderer.frame[py * renderer.getWidth() + px];
        });
    }
    return report("Panel seams at fractional zoom", gaps);
}
// Edges of a crop on the exact centre of a pixel must not show its neighbours in the atlas.
bool verifyBleeding(CaptureRenderer& renderer, graphics::renderer::RenderingServer& server,
                    const graphics::TexturePtr& texture) {
    int errors = 0;
    for (int shift = 0; shift < 8; ++shift) {
        server.beginFrame();
        // Odd positions end on half a pixel at this zoom.
        server.beginView({{0, 0}, 1.5f});
        for (int row = 0; row < 5; ++row) {
            for (int column = 0; column < 8; ++column) {
                graphics::renderer::DrawCommand tile{texture, Rect(1, 1, 1, 1),
                                                     Rect(5 + shift + column * 35, 5 + shift + row * 35, 32, 32)};
                tile.flipX = column % 2;
                server.submit(tile);
            }
        }
        server.endFrame();
        errors += countErrors(renderer, [&](int x, int y) {
            const Pixel pixel = renderer.frame[y * renderer.getWidth() + x];
            return pixel == background ? background : red;
        });
    }
    return report("Atlas neighbours at tile edges", errors);
}
// A close request must end the engine loop through the driver's input class.
template <typename Close>
bool verifyQuit(std::shared_ptr<input::RawInput> rawInput, Close close) {
    class Timeout : public scene::Scene {
    public:
        explicit Timeout(engine::GameEngine& engine) : Scene("timeout"), m_engine(engine) {}
        void update(float) override {
            // Give up instead of hanging.
            if (++updates == 30) m_engine.stop();
        }
        int updates = 0;

    private:
        engine::GameEngine& m_engine;
    };
    rawInput->poll();
    const bool early = rawInput->isQuitRequested();
    engine::GameEngine engine(std::make_shared<manager::RenderManager>(nullptr),
                              std::make_shared<scene::SceneManager>());
    auto scene = std::make_shared<Timeout>(engine);
    engine.setScene(scene);
    engine.setInputModule(std::make_shared<input::InputMap>(), rawInput);
    close();
    engine.run();
    const bool passed = !early && scene->updates < 30;
    std::cout << "Close request stops the engine: " << (passed ? "yes" : "no") << '\n';
    return passed;
}
} // namespace

int main(int argc, char** argv) try {
#ifdef DEMO_SDL
    SDL_SetMainReady();
    sdl::graphics::SDLWindow window("Verify SDL", width, height);
    auto* device = window.getSDLRenderer();
    CaptureRenderer renderer(window.getSDLWindow(), device, width, height);
    auto factory = std::make_shared<sdl::manager::SDLTextureManager>(device);
    renderer.init();
    auto* raw = SDL_CreateTexture(device, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, 4, 4);
    if (!raw) throw std::runtime_error(SDL_GetError());
    auto texture = std::make_shared<sdl::graphics::SDLTexture>(device, raw);
    if (SDL_UpdateTexture(raw, nullptr, atlas, 4 * sizeof(Pixel)) ||
        SDL_SetTextureBlendMode(raw, SDL_BLENDMODE_BLEND)) throw std::runtime_error(SDL_GetError());
#elif defined(DEMO_DIRECTX)
    directx::DirectXWindow window("Verify DirectX", width, height);
    CaptureRenderer renderer(window);
    auto factory = std::make_shared<directx::DirectXTextureManager>();
    renderer.init();
    const auto* atlasBytes = reinterpret_cast<const std::uint8_t*>(atlas);
    auto texture = std::make_shared<directx::DirectXTexture>(
        4, 4, std::vector<std::uint8_t>(atlasBytes, atlasBytes + sizeof(atlas)));
#else
    opengl::graphics::OpenGLWindow window("Verify OpenGL", width, height);
    CaptureRenderer renderer(window.getGLFWwindow(), width, height);
    auto factory = std::make_shared<opengl::manager::OpenGLTextureManager>();
    renderer.init();
    auto texture = std::make_shared<opengl::graphics::OpenGLTexture>(
        reinterpret_cast<const unsigned char*>(atlas), 4, 4, 4);
#endif
    if (renderer.getWidth() != width || renderer.getHeight() != height)
        throw std::runtime_error("The pixel checks need a 320 x 224 output. Use 100% display scaling.");
    graphics::renderer::RenderingServer server(renderer);
    server.beginFrame();
    submitLabels(server, factory);
    const Rect crop(1, 1, 2, 2);
    server.submit({texture, crop, Rect(16, 152, 64, 32)});
    server.submit({texture, crop, Rect({156, 152}, {0.25f, 0.75f}, 64, 32), Color::White(), 90});
    renderer.renderQuad(texture, Rect(232, 152, 32, 32), Rect(1, 1, 1, 1),
                        0, 0.5f, Color::White().withAlpha(0.5f));
    server.endFrame();
    if (argc == 2) {
        std::ofstream output(argv[1], std::ios::binary);
        output << "P6\n" << width << ' ' << height << "\n255\n";
        for (const auto& pixel : renderer.frame)
            output.write(reinterpret_cast<const char*>(pixel.data()), 3);
        output.close();
        if (!output) throw std::runtime_error("Could not save frame");
    }
    const bool drawingPassed = verify(renderer.frame);
    // Grow one axis and shrink the other so a stale projection cannot pass.
    const bool resized = resizeOutput(renderer, [&] {
#ifdef DEMO_SDL
        SDL_SetWindowSize(window.getSDLWindow(), 480, 160);
#elif defined(DEMO_DIRECTX)
        RECT area{0, 0, 480, 160};
        AdjustWindowRectEx(&area, GetWindowLongW(window.getHandle(), GWL_STYLE), FALSE, 0);
        SetWindowPos(window.getHandle(), nullptr, 0, 0, area.right - area.left, area.bottom - area.top,
                     SWP_NOMOVE | SWP_NOZORDER);
#else
        glfwSetWindowSize(window.getGLFWwindow(), 480, 160);
#endif
    });
    if (!resized) return 1;
    if (renderer.getWidth() != 480 || renderer.getHeight() != 160)
        throw std::runtime_error("The window manager did not allow a 480 x 160 output.");
    const bool cornersPassed = verifyCorners(renderer, server, texture);
    // Bars on the sides, then above and below, then none again.
    const bool pillarPassed = verifyViewport(renderer, server, texture, 80, 40, {80, 0, 320, 160}, 4);
    const bool letterPassed = verifyViewport(renderer, server, texture, 240, 40, {0, 40, 480, 80}, 2);
    const bool clipPassed = verifyClip(renderer, server, texture);
    const bool viewsPassed = verifyViews(renderer, server, texture);
    const bool blendPassed = verifyTransparency(renderer, server, texture);
    const bool seamsPassed = verifySeams(renderer, server, texture);
    const bool baselinePassed = verifyBaseline(renderer, server, factory);
    const bool bleedingPassed = verifyBleeding(renderer, server, texture);
    const bool flipPassed = verifyFlip(renderer, server, texture);
    // Nothing above may leave a viewport or clip behind.
    const bool resetPassed = verifyCorners(renderer, server, texture);
#ifdef DEMO_SDL
    const bool quitPassed = verifyQuit(std::make_shared<sdl::input::SDLRawInput>(window.getSDLWindow()), [] {
        SDL_Event event{};
        event.type = SDL_QUIT;
        SDL_PushEvent(&event);
    });
#elif defined(DEMO_DIRECTX)
    const bool quitPassed = verifyQuit(std::make_shared<directx::Win32RawInput>(window), [&] {
        PostMessageW(window.getHandle(), WM_CLOSE, 0, 0);
    });
#else
    const bool quitPassed = verifyQuit(std::make_shared<opengl::input::GLFWRawInput>(window.getGLFWwindow()), [&] {
        glfwSetWindowShouldClose(window.getGLFWwindow(), GLFW_TRUE);
    });
#endif
    return quitPassed && drawingPassed && cornersPassed && pillarPassed && letterPassed && clipPassed &&
           viewsPassed && blendPassed && seamsPassed && baselinePassed && flipPassed &&
           bleedingPassed && resetPassed ? 0 : 1;
} catch (const std::exception& error) {
    std::cerr << "graphics-verification: " << error.what() << '\n';
    return 1;
}
