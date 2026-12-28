#include "retronomicon/component/sprite_component.h"
#include "retronomicon/system/render_system.h"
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

std::shared_ptr<entity::Entity> makeScene(graphics::ITextureFactory& factory) {
    auto root = std::make_shared<entity::Entity>("logo");
    auto shadow = std::make_shared<entity::Entity>("shadow");
    root->addChildEntity(shadow);
    auto image = std::make_shared<asset::ImageAsset>(DEMO_LOGO);
    const float scale = (width * 0.84f) / image->getWidth();
    root->addComponent<component::TransformComponent>(width / 2, height / 2, 0, scale, scale);
    shadow->addComponent<component::TransformComponent>(5, 7, 0, scale, scale);

    auto textures = std::make_shared<graphics::TextureManager>(factory);
    if (!textures->createTexture(image)) throw std::runtime_error("Could not create logo texture");

    auto logo = root->addComponent<component::SpriteComponent>(image);
    logo->generateTexture(textures);
    // The child is submitted last but its lower layer puts it behind the logo.
    auto shade = shadow->addComponent<component::SpriteComponent>(image);
    shade->generateTexture(textures);
    shade->setLayer(-1);
    shade->setTint(graphics::Color(0, 0, 0, 0.5f));
    root->start();
    return root;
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
    auto root = makeScene(factory);
    graphics::renderer::RenderingServer server(renderer);

    do {
#ifdef DEMO_SDL
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) return 0;
        }
#endif
        server.beginFrame();
        system::RenderSystem::submit(*root, server);
        server.endFrame();
    } while (!once && !renderer.shouldClose());
    return 0;
} catch (const std::exception& error) {
    std::cerr << "graphics-demo: " << error.what() << '\n';
    return 1;
}
