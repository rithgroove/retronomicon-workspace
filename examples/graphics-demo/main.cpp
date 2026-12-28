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

#include <algorithm>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {
using namespace retronomicon;
constexpr int width = 800;
constexpr int height = 450;

std::shared_ptr<asset::ImageAsset> loadImage(const std::string& name) {
    auto image = std::make_shared<asset::ImageAsset>(DEMO_IMAGES + name);
    if (image->getWidth() <= 0) throw std::runtime_error("Could not load " DEMO_IMAGES + name);
    return image;
}

struct LogoScene {
    std::shared_ptr<entity::Entity> root = std::make_shared<entity::Entity>("logo");
    std::shared_ptr<component::TransformComponent> logoTransform, shadowTransform;
    std::shared_ptr<asset::ImageAsset> image = loadImage("retronomicon_logo_v2.png");

    explicit LogoScene(graphics::ITextureFactory& factory) {
        auto shadow = std::make_shared<entity::Entity>("shadow");
        root->addChildEntity(shadow);
        logoTransform = root->addComponent<component::TransformComponent>();
        shadowTransform = shadow->addComponent<component::TransformComponent>(5, 7);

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
    }

    // Center the logo in the current drawing area without distorting it.
    void layout(float outputWidth, float outputHeight) {
        const float scale = 0.84f * std::min(outputWidth / image->getWidth(),
                                             outputHeight / image->getHeight());
        logoTransform->setPosition(outputWidth / 2, outputHeight / 2);
        logoTransform->setScale(scale, scale);
        shadowTransform->setScale(scale, scale);
    }
};

// A repeatable load with two textures submitted alternately. Separate layers
// sort them into two runs. A shared layer changes texture on every sprite.
std::shared_ptr<entity::Entity> makeSprites(graphics::ITextureFactory& factory, int count, bool interleaved) {
    auto root = std::make_shared<entity::Entity>("sprites");
    auto textures = std::make_shared<graphics::TextureManager>(factory);
    const std::shared_ptr<asset::ImageAsset> images[] = {loadImage("space.png"), loadImage("space2.png")};
    for (int i = 0; i < count; ++i) {
        auto sprite = std::make_shared<entity::Entity>();
        root->addChildEntity(sprite);
        sprite->addComponent<component::TransformComponent>((i * 37) % width, (i * 53) % height, (i * 15) % 360, 0.5f, 0.5f);
        auto component = sprite->addComponent<component::SpriteComponent>(images[i % 2]);
        component->generateTexture(textures);
        component->setLayer(interleaved ? 0 : i % 2);
    }
    root->start();
    return root;
}

void runBenchmark(graphics::renderer::IRenderer& renderer, const entity::Entity& root) {
    constexpr int warmup = 30, frames = 300;
    using Clock = std::chrono::steady_clock;
    graphics::renderer::RenderingServer server(renderer);
    std::vector<double> times;
    for (int i = 0; i < warmup + frames; ++i) {
        const auto start = Clock::now();
        server.beginFrame();
        system::RenderSystem::submit(root, server);
        server.endFrame();
        if (i >= warmup) times.push_back(std::chrono::duration<double, std::milli>(Clock::now() - start).count());
    }
    std::nth_element(times.begin(), times.begin() + frames / 2, times.end());
    const auto& stats = server.statistics();
    std::cout << "commands=" << stats.submittedCommands << " renderer_calls=" << stats.rendererCalls
              << " texture_changes=" << stats.textureChanges
              << " median_frame_ms=" << times[frames / 2] << " frames=" << frames << std::endl;
}
} // namespace

int main(int argc, char** argv) try {
    const bool once = argc > 1 && std::string_view(argv[1]) == "--once";
    const bool benchmark = argc > 1 && std::string_view(argv[1]) == "--sprites";
    const int spriteCount = benchmark && argc > 2 ? std::stoi(argv[2]) : 2000;
    const bool interleaved = argc > 3 && std::string_view(argv[3]) == "--interleaved";
    if (spriteCount <= 0) throw std::runtime_error("Usage: graphics-demo --sprites [count] [--interleaved]");
#ifdef DEMO_SDL
    const bool device = argc > 1 && std::string_view(argv[1]) == "--device";
    SDL_SetMainReady();
    // Without this hint the window asks for vsync, which would hide the frame cost.
    if (benchmark) SDL_SetHint(SDL_HINT_RENDER_VSYNC, "0");
    sdl::graphics::SDLWindow window("Retronomicon | SDL", width, height);
    auto* output = window.getSDLRenderer();
    if (device) {
        if (SDL_SetWindowFullscreen(window.getSDLWindow(), SDL_WINDOW_FULLSCREEN_DESKTOP) != 0 ||
            SDL_RenderSetLogicalSize(output, width, height) != 0) {
            throw std::runtime_error(SDL_GetError());
        }
    }
    SDL_RendererInfo info{};
    int outputWidth, outputHeight;
    if (SDL_GetRendererInfo(output, &info) != 0 ||
        SDL_GetRendererOutputSize(output, &outputWidth, &outputHeight) != 0) {
        throw std::runtime_error(SDL_GetError());
    }
    SDL_version version{};
    SDL_GetVersion(&version);
    std::cout << "SDL " << int(version.major) << '.' << int(version.minor) << '.' << int(version.patch)
              << " video=" << SDL_GetCurrentVideoDriver() << " renderer=" << info.name
              << " output=" << outputWidth << 'x' << outputHeight
              << " scene=" << width << 'x' << height << std::endl;
    sdl::graphics::renderer::SDLRenderer renderer(
        window.getSDLWindow(), output, width, height);
    sdl::manager::SDLTextureManager factory(output);
#else
    opengl::graphics::OpenGLWindow window("Retronomicon | OpenGL", width, height);
    opengl::graphics::renderer::OpenGLRenderer renderer(window.getGLFWwindow(), width, height);
    opengl::manager::OpenGLTextureManager factory;
    if (benchmark) glfwSwapInterval(0);
#endif
    renderer.init();
    if (benchmark) {
        runBenchmark(renderer, *makeSprites(factory, spriteCount, interleaved));
        return 0;
    }
    LogoScene scene(factory);
    graphics::renderer::RenderingServer server(renderer);

#ifdef DEMO_SDL
    const auto start = SDL_GetTicks();
#endif
    do {
#ifdef DEMO_SDL
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) return 0;
        }
#endif
        server.beginFrame();
        scene.layout(renderer.getWidth(), renderer.getHeight());
        system::RenderSystem::submit(*scene.root, server);
        server.endFrame();
#ifdef DEMO_SDL
        if (device && SDL_GetTicks() - start >= 5000) {
            std::cout << "Completed five-second display check.\n";
            break;
        }
#endif
    } while (!once && !renderer.shouldClose());
    return 0;
} catch (const std::exception& error) {
    std::cerr << "graphics-demo: " << error.what() << '\n';
    return 1;
}
