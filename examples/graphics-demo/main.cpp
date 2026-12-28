#include "retronomicon/graphics/renderer/rendering_server.h"
#include "retronomicon/graphics/texture/texture_manager.h"

#ifdef DEMO_SDL
#include "retronomicon/graphics/sdl_window.h"
#include "retronomicon/graphics/renderer/sdl_renderer.h"
#include "retronomicon/manager/sdl_texture_manager.h"
#else
#include "retronomicon/graphics/opengl_window.h"
#include "retronomicon/graphics/renderer/opengl_renderer.h"
#include "retronomicon/manager/opengl_texture_manager.h"
#endif

#include <iostream>
#include <stdexcept>
#include <string_view>

namespace {
using namespace retronomicon;
constexpr int width = 800;
constexpr int height = 450;

void drawScene(graphics::renderer::RenderingServer& server, const graphics::TexturePtr& logo) {
    graphics::renderer::DrawCommand command;
    command.texture = logo;
    command.source = math::Rect(0, 0, logo->getWidth(), logo->getHeight());
    command.destination = math::Rect(100, 165, 600, 120);
    command.layer = 1;

    server.beginFrame();
    server.submit(command);

    // Submit the shadow last to exercise layer ordering and tint alpha.
    command.layer = 0;
    command.destination = math::Rect(108, 175, 600, 120);
    command.tint = graphics::Color(0, 0, 0, 0.5f);
    server.submit(command);
    server.endFrame();
}
} // namespace

int main(int argc, char** argv) try {
    const bool once = argc > 1 && std::string_view(argv[1]) == "--once";
#ifdef DEMO_SDL
    SDL_SetMainReady();
    sdl::graphics::SDLWindow window("Retronomicon | SDL", width, height);
    sdl::graphics::renderer::SDLRenderer renderer(
        window.getSDLWindow(), window.getSDLRenderer(), width, height);
    sdl::manager::SDLTextureManager factory(window.getSDLRenderer());
#else
    opengl::graphics::OpenGLWindow window("Retronomicon | OpenGL", width, height);
    opengl::graphics::renderer::OpenGLRenderer renderer(window.getGLFWwindow(), width, height);
    opengl::manager::OpenGLTextureManager factory;
#endif
    renderer.init();
    graphics::TextureManager textures(factory);
    auto logo = textures.createTexture(std::make_shared<asset::ImageAsset>(DEMO_LOGO));
    if (!logo) throw std::runtime_error("Could not create logo texture");
    graphics::renderer::RenderingServer server(renderer);

    do {
#ifdef DEMO_SDL
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) return 0;
        }
#endif
        drawScene(server, logo);
    } while (!once && !renderer.shouldClose());
    return 0;
} catch (const std::exception& error) {
    std::cerr << "graphics-demo: " << error.what() << '\n';
    return 1;
}
