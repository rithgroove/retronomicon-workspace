#pragma once

// Opens a window, sound and buttons with the drivers of this build. A program that includes
// this defines EXAMPLE_SDL, EXAMPLE_OPENGL or EXAMPLE_DIRECTX and links the drivers.

#include "retronomicon/graphics/texture/texture_manager.h"

#ifdef EXAMPLE_SDL
#include "retronomicon/asset/sdl_font_asset.h"
#include "retronomicon/graphics/renderer/sdl_renderer.h"
#include "retronomicon/graphics/sdl_window.h"
#include "retronomicon/input/sdl_raw_input.h"
#include "retronomicon/manager/sdl_texture_manager.h"
#elif defined(EXAMPLE_DIRECTX)
#include "retronomicon/asset/directx_font_asset.h"
#include "retronomicon/graphics/directx_window.h"
#include "retronomicon/graphics/renderer/directx_renderer.h"
#include "retronomicon/input/win32_raw_input.h"
#include "retronomicon/manager/directx_texture_manager.h"
#else
#include "retronomicon/asset/opengl_font_asset.h"
#include "retronomicon/graphics/opengl_window.h"
#include "retronomicon/graphics/renderer/opengl_renderer.h"
#include "retronomicon/input/glfw_raw_input.h"
#include "retronomicon/manager/opengl_texture_manager.h"
#endif

#if defined(RETRONOMICON_AUDIO_BACKEND_SDL_MIXER)
#include "retronomicon/audio/sdl_audio_player.h"
using AudioPlayer = retronomicon::sdl::audio::SDLAudioPlayer;
#elif defined(RETRONOMICON_AUDIO_BACKEND_OPENAL)
#include "retronomicon/audio/openal_audio_player.h"
using AudioPlayer = retronomicon::opengl::audio::OpenALAudioPlayer;
#endif

#include "retronomicon/engine/game_engine.h"

#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>

namespace example {
using namespace retronomicon;

#ifdef EXAMPLE_SDL
// The facts needed to understand a problem on a handheld from its log.
inline void logDevice(SDL_Renderer* renderer) {
    SDL_version version{};
    SDL_GetVersion(&version);
    SDL_RendererInfo info{};
    int outputWidth = 0, outputHeight = 0;
    SDL_GetRendererInfo(renderer, &info);
    SDL_GetRendererOutputSize(renderer, &outputWidth, &outputHeight);
    std::cout << "SDL " << int(version.major) << '.' << int(version.minor) << '.' << int(version.patch)
              << " video=" << SDL_GetCurrentVideoDriver() << " renderer=" << (info.name ? info.name : "unknown")
              << " output=" << outputWidth << 'x' << outputHeight << '\n';
    for (int i = 0; i < SDL_NumJoysticks(); ++i) {
        const char* name = SDL_JoystickNameForIndex(i);
        std::cout << "gamepad: " << (name ? name : "unnamed")
                  << (SDL_IsGameController(i) ? "" : " (no button mapping, cannot be used)") << '\n';
    }
    std::cout << std::flush;
}
#endif

/// Runs a game until it stops. `setup` receives the engine, the texture cache and the font.
template <typename Setup>
int runGame(int argc, char** argv, const char* name, const char* title,
            const std::string& fontPath, int fontSize, const Setup& setup) try {
    bool fullscreen = false;
    bool once = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view option(argv[i]);
        if (option == "--fullscreen") fullscreen = true;
        else if (option == "--once") once = true;
        else throw std::runtime_error("expected --fullscreen or --once");
    }
    constexpr int windowWidth = 960, windowHeight = 720;

    // The window comes first, so that it outlives everything that uses it.
#ifdef EXAMPLE_SDL
    SDL_SetMainReady();
    sdl::graphics::SDLWindow window(title, windowWidth, windowHeight);
    auto renderer = std::make_shared<sdl::graphics::renderer::SDLRenderer>(
        window.getSDLWindow(), window.getSDLRenderer(), windowWidth, windowHeight);
    sdl::manager::SDLTextureManager factory(window.getSDLRenderer());
    auto input = std::make_shared<sdl::input::SDLRawInput>(window.getSDLWindow());
    auto font = std::make_shared<sdl::asset::SDLFontAsset>(fontPath, fontSize);
#elif defined(EXAMPLE_DIRECTX)
    directx::DirectXWindow window(title, windowWidth, windowHeight);
    auto renderer = std::make_shared<directx::DirectXRenderer>(window);
    directx::DirectXTextureManager factory;
    auto input = std::make_shared<directx::Win32RawInput>(window);
    auto font = std::make_shared<directx::DirectXFontAsset>(fontPath, fontSize);
#else
    opengl::graphics::OpenGLWindow window(title, windowWidth, windowHeight);
    auto renderer = std::make_shared<opengl::graphics::renderer::OpenGLRenderer>(
        window.getGLFWwindow(), windowWidth, windowHeight);
    opengl::manager::OpenGLTextureManager factory;
    auto input = std::make_shared<opengl::input::GLFWRawInput>(window.getGLFWwindow());
    auto font = std::make_shared<opengl::asset::OpenGLFontAsset>(fontPath, fontSize);
#endif
    if (fullscreen) window.toggleFullscreen();
    renderer->init();
#ifdef EXAMPLE_SDL
    logDevice(window.getSDLRenderer());
#endif
    if (!font->load()) throw std::runtime_error("Could not load " + fontPath);

    auto textures = std::make_shared<graphics::TextureManager>(factory);
    auto engine = std::make_shared<engine::GameEngine>(
        std::make_shared<manager::RenderManager>(renderer), std::make_shared<scene::SceneManager>());
    engine->setInputModule(std::make_shared<input::InputMap>(), input);
#if defined(RETRONOMICON_AUDIO_BACKEND_SDL_MIXER) || defined(RETRONOMICON_AUDIO_BACKEND_OPENAL)
    auto audio = std::make_shared<AudioPlayer>();
    if (audio->init()) engine->setAudioPlayer(audio);
    else std::cerr << name << ": playing without sound\n";
#if defined(EXAMPLE_SDL) && defined(RETRONOMICON_AUDIO_BACKEND_SDL_MIXER)
    const char* driver = SDL_GetCurrentAudioDriver();
    std::cout << "audio: " << (driver ? driver : "none") << std::endl;
#endif
#endif

    setup(engine, textures, font);
    if (once) engine->tick(1.0f / 60.0f);
    else engine->run();
    return 0;
} catch (const std::exception& error) {
    std::cerr << name << ": " << error.what() << '\n';
    return 1;
}

} // namespace example
