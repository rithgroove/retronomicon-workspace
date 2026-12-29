#include "retronomicon/input/input_map.h"
#include <catch2/catch_test_macros.hpp>
#include <memory>

#ifdef TEST_SDL
#include "retronomicon/input/sdl_raw_input.h"
#else
#include "retronomicon/input/glfw_raw_input.h"

// A single frame of device state, with the gamepad in the last slot.
static int keyboard = GLFW_KEY_UNKNOWN;
static int button = -1;
void glfwSetInputMode(GLFWwindow*, int, int) {}
void glfwPollEvents() {}
void glfwGetCursorPos(GLFWwindow*, double* x, double* y) { *x = *y = 0; }
void glfwGetWindowSize(GLFWwindow*, int* w, int* h) { *w = *h = 64; }
void glfwGetFramebufferSize(GLFWwindow*, int* w, int* h) { *w = *h = 64; }
int glfwWindowShouldClose(GLFWwindow*) { return GLFW_FALSE; }
int glfwGetMouseButton(GLFWwindow*, int) { return GLFW_RELEASE; }
int glfwGetKey(GLFWwindow*, int code) { return code == keyboard ? GLFW_PRESS : GLFW_RELEASE; }
int glfwGetGamepadState(int id, GLFWgamepadstate* state) {
    if (id != GLFW_JOYSTICK_LAST || button < 0) return GLFW_FALSE;
    *state = {};
    state->buttons[button] = GLFW_PRESS;
    return GLFW_TRUE;
}
#endif

TEST_CASE("Keyboard and gamepad drive the same menu actions", "[input][adapter]") {
    using namespace retronomicon;
    struct Binding { const char* action; int key; int pad; };
#ifdef TEST_SDL
    SDL_SetMainReady();
    SDL_SetHint(SDL_HINT_VIDEODRIVER, "dummy");
    REQUIRE(SDL_Init(SDL_INIT_VIDEO) == 0);
    struct Shutdown { ~Shutdown() { SDL_Quit(); } } shutdown;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("test", 0, 0, 64, 64, 0), SDL_DestroyWindow);
    REQUIRE(window);
    auto raw = std::make_shared<sdl::input::SDLRawInput>(window.get());
    const Binding bindings[] = {
        {"up", SDL_SCANCODE_UP, SDL_CONTROLLER_BUTTON_DPAD_UP},
        {"down", SDL_SCANCODE_DOWN, SDL_CONTROLLER_BUTTON_DPAD_DOWN},
        {"confirm", SDL_SCANCODE_RETURN, SDL_CONTROLLER_BUTTON_A},
        {"confirm", SDL_SCANCODE_SPACE, SDL_CONTROLLER_BUTTON_A},
        {"cancel", SDL_SCANCODE_ESCAPE, SDL_CONTROLLER_BUTTON_B}
    };
#else
    auto raw = std::make_shared<opengl::input::GLFWRawInput>(nullptr);
    const Binding bindings[] = {
        {"up", GLFW_KEY_UP, GLFW_GAMEPAD_BUTTON_DPAD_UP},
        {"down", GLFW_KEY_DOWN, GLFW_GAMEPAD_BUTTON_DPAD_DOWN},
        {"confirm", GLFW_KEY_ENTER, GLFW_GAMEPAD_BUTTON_A},
        {"confirm", GLFW_KEY_SPACE, GLFW_GAMEPAD_BUTTON_A},
        {"cancel", GLFW_KEY_ESCAPE, GLFW_GAMEPAD_BUTTON_B}
    };
#endif
    auto map = std::make_shared<input::InputMap>();
    map->bindMenuActions();
    auto state = std::make_shared<input::InputState>(raw, map);
    const auto frame = [&] {
        state->beginFrame();
        map->updateFromRawInput(raw, state);
    };

    for (const auto& [action, key, pad] : bindings) {
        CAPTURE(action, key, pad);
#ifdef TEST_SDL
        SDL_Event event{};
        event.type = SDL_KEYDOWN;
        event.key.keysym.scancode = static_cast<SDL_Scancode>(key);
        REQUIRE(SDL_PushEvent(&event) == 1);
#else
        keyboard = key;
#endif
        frame();
        REQUIRE(state->wasActionJustPressed(action));

        // Switch devices without an idle frame. Confirm must not advance twice.
#ifdef TEST_SDL
        event = {};
        event.type = SDL_CONTROLLERBUTTONDOWN;
        event.cbutton.button = static_cast<Uint8>(pad);
        REQUIRE(SDL_PushEvent(&event) == 1);
#else
        keyboard = GLFW_KEY_UNKNOWN;
        button = pad;
#endif
        frame();
        REQUIRE(state->isActionActive(action));
        REQUIRE_FALSE(state->wasActionJustPressed(action));
#ifndef TEST_SDL
        button = -1;
#endif
        frame();
        REQUIRE(state->wasActionJustReleased(action));
    }
}
