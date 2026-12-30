#include "retronomicon/component/camera_component.h"
#include "retronomicon/component/screen_space_component.h"
#include "retronomicon/component/sprite_component.h"
#include "retronomicon/system/render_system.h"
#include "retronomicon/graphics/renderer/rendering_server.h"
#include "retronomicon/graphics/texture/texture_manager.h"

#ifdef DEMO_SDL
#include "retronomicon/graphics/sdl_window.h"
#include "retronomicon/graphics/renderer/sdl_renderer.h"
#include "retronomicon/input/sdl_raw_input.h"
#include "retronomicon/manager/sdl_texture_manager.h"
#elif defined(DEMO_VULKAN)
#include "retronomicon/graphics/renderer/vulkan_renderer.h"
#include <SDL.h>
#elif defined(DEMO_DIRECTX)
#include "retronomicon/graphics/renderer/directx_renderer.h"
#include "retronomicon/manager/directx_texture_manager.h"
#else
#include "retronomicon/graphics/opengl_window.h"
#include "retronomicon/graphics/renderer/opengl_renderer.h"
#include "retronomicon/manager/opengl_texture_manager.h"
#endif

#include <algorithm>
#include <chrono>
#include <iostream>
#include <optional>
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

std::shared_ptr<entity::Entity> makeScene(graphics::ITextureFactory& factory) {
    auto root = std::make_shared<entity::Entity>("logo");
    auto image = loadImage("retronomicon_logo_v2.png");
    auto shadow = std::make_shared<entity::Entity>("shadow");
    root->addChildEntity(shadow);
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

// Show the logo twice, with a UI sprite across the boundary that ignores both cameras.
void addViews(entity::Entity& root, graphics::ITextureFactory& factory) {
    for (int i = 0; i < 2; ++i) {
        auto entity = std::make_shared<entity::Entity>("camera");
        root.addChildEntity(entity);
        // Positions are relative to the logo. The second view looks at its left end.
        entity->addComponent<component::TransformComponent>(i * -200, 0);
        auto camera = entity->addComponent<component::CameraComponent>();
        camera->setViewport(i * 0.5f, 0, 0.5f, 1);
        camera->setZoom(i == 0 ? 0.5f : 1.5f);
    }
    auto ui = std::make_shared<entity::Entity>("ui");
    root.addChildEntity(ui);
    // Undo the logo's position to place the UI from the top left.
    ui->addComponent<component::TransformComponent>(0, 40 - height / 2);
    ui->addComponent<component::ScreenSpaceComponent>();
    ui->addComponent<component::SpriteComponent>(loadImage("space.png"))->generateTexture(
        std::make_shared<graphics::TextureManager>(factory));
    root.start();
}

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
        system::RenderSystem::submitScene(root, server);
        server.endFrame();
        if (i >= warmup) times.push_back(std::chrono::duration<double, std::milli>(Clock::now() - start).count());
    }
    std::nth_element(times.begin(), times.begin() + frames / 2, times.end());
    const auto& stats = server.statistics();
    std::cout << "commands=" << stats.submittedCommands << " batches=" << stats.batches
              << " texture_changes=" << stats.textureChanges
              << " median_frame_ms=" << times[frames / 2] << " frames=" << frames << std::endl;
}

#ifdef DEMO_SDL
// Logs what a handheld run needs to show: which gamepads SDL found, and each button press.
class ButtonCheck {
public:
    ButtonCheck() {
        std::cout << "Gamepads: " << SDL_NumJoysticks() << '\n';
        for (int i = 0; i < SDL_NumJoysticks(); ++i) {
            const char* name = SDL_JoystickNameForIndex(i);
            char guid[33];
            SDL_JoystickGetGUIDString(SDL_JoystickGetDeviceGUID(i), guid, sizeof(guid));
            char* mapping = SDL_GameControllerMappingForDeviceIndex(i);
            std::cout << "  " << (name ? name : "unnamed") << " guid=" << guid
                      << " mapping=" << (mapping ? mapping : "none, so its buttons cannot be read") << '\n';
            SDL_free(mapping);
        }
        std::cout << std::flush;
    }

    // Returns whether a button went down in this frame.
    bool update(const input::RawInput& input) {
        bool any = false;
        for (auto& button : m_buttons) {
            const bool down = input.isKeyPressed(button.key);
            if (down && !button.down) {
                // Flush each press, so the log survives a crash.
                std::cout << "Button: " << button.name << std::endl;
                button.seen = any = true;
            }
            button.down = down;
        }
        return any;
    }

    void report() const {
        std::cout << "Buttons not pressed:";
        bool none = true;
        for (const auto& button : m_buttons) {
            if (!button.seen) {
                std::cout << ' ' << button.name;
                none = false;
            }
        }
        std::cout << (none ? " none" : "") << std::endl;
    }

private:
    struct Button {
        input::Key key;
        const char* name;
        bool down = false;
        bool seen = false;
    };
    Button m_buttons[15] = {
        {input::Key::PadUp, "Up"}, {input::Key::PadDown, "Down"},
        {input::Key::PadLeft, "Left"}, {input::Key::PadRight, "Right"},
        {input::Key::PadA, "A"}, {input::Key::PadB, "B"}, {input::Key::PadX, "X"}, {input::Key::PadY, "Y"},
        {input::Key::PadL1, "L1"}, {input::Key::PadR1, "R1"}, {input::Key::PadL2, "L2"}, {input::Key::PadR2, "R2"},
        {input::Key::PadSelect, "Select"}, {input::Key::PadStart, "Start"}, {input::Key::PadMenu, "Menu"},
    };
};
#endif
} // namespace

int main(int argc, char** argv) try {
    const bool once = argc > 1 && std::string_view(argv[1]) == "--once";
    const bool views = argc > 1 && std::string_view(argv[1]) == "--views";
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
        if (SDL_SetWindowFullscreen(window.getSDLWindow(), SDL_WINDOW_FULLSCREEN_DESKTOP) != 0) {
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
#elif defined(DEMO_VULKAN)
    SDL_SetMainReady();
    vulkan::VulkanRenderer renderer("Retronomicon | Vulkan", width, height);
    vulkan::VulkanTextureFactory factory;
#elif defined(DEMO_DIRECTX)
    directx::DirectXWindow window("Retronomicon | DirectX", width, height);
    directx::DirectXRenderer renderer(window);
    directx::DirectXTextureManager factory;
    if (benchmark) renderer.setVSync(false);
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
    auto root = makeScene(factory);
    if (views) addViews(*root, factory);
    graphics::renderer::RenderingServer server(renderer);
    server.setLogicalSize(width, height);

#ifdef DEMO_SDL
    constexpr Uint32 idleLimit = 10000; // Milliseconds without a button press
    sdl::input::SDLRawInput input(window.getSDLWindow());
    std::optional<ButtonCheck> buttons;
    if (device) buttons.emplace();
    auto lastPress = SDL_GetTicks();
#endif
    do {
#ifdef DEMO_VULKAN
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT || (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE))
                return 0;
        }
#elif defined(DEMO_SDL)
        input.poll();
        if (input.isQuitRequested()) return 0;
        if (buttons && buttons->update(input)) lastPress = SDL_GetTicks();
#elif defined(DEMO_DIRECTX)
        window.pollEvents();
#endif
        server.beginFrame();
        system::RenderSystem::submitScene(*root, server);
        server.endFrame();
#ifdef DEMO_SDL
        if (buttons && SDL_GetTicks() - lastPress >= idleLimit) {
            buttons->report();
            std::cout << "Completed display and button check.\n";
            break;
        }
#endif
#ifndef DEMO_VULKAN
        if (renderer.shouldClose()) break;
#endif
    } while (!once);
    return 0;
} catch (const std::exception& error) {
    std::cerr << "graphics-demo: " << error.what() << '\n';
    return 1;
}
