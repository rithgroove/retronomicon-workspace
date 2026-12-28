// Compare each driver's back buffer with the same expected pixel values.
#include "retronomicon/component/text_label_component.h"
#include "retronomicon/system/render_system.h"

#ifdef DEMO_SDL
#include "retronomicon/asset/sdl_font_asset.h"
#include "retronomicon/graphics/sdl_texture.h"
#include "retronomicon/graphics/sdl_window.h"
#include "retronomicon/graphics/renderer/sdl_renderer.h"
#include "retronomicon/manager/sdl_texture_manager.h"
#else
#include "retronomicon/asset/opengl_font_asset.h"
#include "retronomicon/graphics/opengl_texture.h"
#include "retronomicon/graphics/opengl_window.h"
#include "retronomicon/graphics/renderer/opengl_renderer.h"
#include "retronomicon/manager/opengl_texture_manager.h"
#endif

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iostream>
#include <stdexcept>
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
#else
using Driver = opengl::graphics::renderer::OpenGLRenderer;
using Font = opengl::asset::OpenGLFontAsset;
#endif

class CaptureRenderer : public Driver {
public:
    using Driver::Driver;
    std::vector<Pixel> frame = std::vector<Pixel>(width * height);

    void show() override {
        // Read before presentation. The back buffer is undefined after swapping.
#ifdef DEMO_SDL
        SDL_Rect area{0, 0, width, height};
        if (SDL_RenderReadPixels(getRawRenderer(), &area, SDL_PIXELFORMAT_RGBA32,
                                 frame.data(), width * sizeof(Pixel)) != 0) {
            throw std::runtime_error(SDL_GetError());
        }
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
#else
    opengl::graphics::OpenGLWindow window("Verify OpenGL", width, height);
    CaptureRenderer renderer(window.getGLFWwindow(), width, height);
    auto factory = std::make_shared<opengl::manager::OpenGLTextureManager>();
    renderer.init();
    auto texture = std::make_shared<opengl::graphics::OpenGLTexture>(
        reinterpret_cast<const unsigned char*>(atlas), 4, 4, 4);
#endif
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
    return verify(renderer.frame) ? 0 : 1;
} catch (const std::exception& error) {
    std::cerr << "graphics-verification: " << error.what() << '\n';
    return 1;
}
