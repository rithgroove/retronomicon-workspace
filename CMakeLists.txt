cmake_minimum_required(VERSION 3.15)
project(retronomicon-workspace LANGUAGES CXX)

message(STATUS "==== Processing ${CMAKE_CURRENT_LIST_FILE} ====")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# SDL turns on BUILD_SHARED_LIBS while it is configured. Libraries added before it stay
# static on the first run and are then linked into the shared ones added after it.
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

set(RETRONOMICON_GRAPHICS_BACKEND "NONE" CACHE STRING "Graphics backend: NONE, SDL, OPENGL, VULKAN, DIRECTX")
set_property(CACHE RETRONOMICON_GRAPHICS_BACKEND PROPERTY STRINGS NONE SDL OPENGL VULKAN DIRECTX)

set(RETRONOMICON_SCRIPTING_BACKEND "NONE" CACHE STRING "Scripting backend: NONE, LUA, PYTHON")
set_property(CACHE RETRONOMICON_SCRIPTING_BACKEND PROPERTY STRINGS NONE LUA PYTHON)

set(RETRONOMICON_AUDIO_BACKEND "NONE" CACHE STRING "Audio backend: NONE, SDL_MIXER, OPENAL, XAUDIO2")
set_property(CACHE RETRONOMICON_AUDIO_BACKEND PROPERTY STRINGS NONE SDL_MIXER OPENAL XAUDIO2)

option(RETRONOMICON_BUILD_CONVERSATION "Build the backend-neutral conversation module" ON)
option(RETRONOMICON_BUILD_PLATFORMER "Build the platformer module" ON)
option(RETRONOMICON_BUILD_PLATFORMER_DEMO "Build the platformer demo game" ON)
option(RETRONOMICON_BUILD_CARD_BATTLE "Build the legacy card battle module" OFF)
option(RETRONOMICON_BUILD_SANDBOX "Build the legacy sandbox executable" OFF)
option(RETRONOMICON_BUILD_CONVERSATION_EXAMPLE "Build the backend-neutral conversation console example" ON)

enable_testing()
if(NOT CMAKE_CROSSCOMPILING)
    find_package(Python3 3.9 QUIET COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
        add_test(NAME library-selection
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_fetch_libraries.py")
    endif()
endif()

# A selection of just the foundation libraries needs no engine or Catch2.
set(RETRONOMICON_FOUNDATION_LIBRARIES "" CACHE STRING "Build only these foundation libraries")
if(RETRONOMICON_FOUNDATION_LIBRARIES)
    foreach(module IN LISTS RETRONOMICON_FOUNDATION_LIBRARIES)
        if(NOT module MATCHES "^(core|graphics|input)$")
            message(FATAL_ERROR "Unknown foundation library: ${module}")
        endif()
    endforeach()
    if("core" IN_LIST RETRONOMICON_FOUNDATION_LIBRARIES OR "graphics" IN_LIST RETRONOMICON_FOUNDATION_LIBRARIES)
        add_subdirectory(retronomicon/core retronomicon_core_build)
    endif()
    if("graphics" IN_LIST RETRONOMICON_FOUNDATION_LIBRARIES)
        add_subdirectory(retronomicon-graphics)
    endif()
    if("input" IN_LIST RETRONOMICON_FOUNDATION_LIBRARIES)
        add_subdirectory(retronomicon-input)
    endif()
    return()
endif()

include(retronomicon/cmake/RetronomiconTests.cmake)

add_subdirectory(retronomicon/core retronomicon_core_build)
add_subdirectory(retronomicon-graphics)
add_subdirectory(retronomicon-input)
add_subdirectory(retronomicon retronomicon_build)
add_subdirectory(retronomicon-graphics/tests)
add_subdirectory(retronomicon-input/tests)

set(RETRONOMICON_SCRIPTING_TARGET "")
if(RETRONOMICON_SCRIPTING_BACKEND MATCHES "^(LUA|PYTHON)$")
    string(TOLOWER "${RETRONOMICON_SCRIPTING_BACKEND}" scripting_language)
    set(RETRONOMICON_SCRIPTING_TARGET retronomicon-scripting-${scripting_language})
    add_subdirectory(retronomicon-scripting)
elseif(NOT RETRONOMICON_SCRIPTING_BACKEND STREQUAL "NONE")
    message(FATAL_ERROR "Unknown RETRONOMICON_SCRIPTING_BACKEND: ${RETRONOMICON_SCRIPTING_BACKEND}")
endif()

set(RETRONOMICON_GRAPHICS_TARGET "")
set(RETRONOMICON_AUDIO_TARGET "")

if(RETRONOMICON_GRAPHICS_BACKEND STREQUAL "SDL")
    add_subdirectory(drivers/graphics/sdl retronomicon_sdl_build)
    target_link_libraries(retronomicon-sdl-input PUBLIC Retronomicon::Input)
    set(RETRONOMICON_GRAPHICS_TARGET retronomicon-sdl)
elseif(RETRONOMICON_GRAPHICS_BACKEND STREQUAL "OPENGL")
    add_subdirectory(drivers/graphics/opengl retronomicon_opengl_build)
    target_link_libraries(retronomicon-opengl-input Retronomicon::Input)
    set(RETRONOMICON_GRAPHICS_TARGET retronomicon-opengl)
elseif(RETRONOMICON_GRAPHICS_BACKEND STREQUAL "VULKAN")
    add_subdirectory(drivers/graphics/vulkan retronomicon_vulkan_build)
    set(RETRONOMICON_GRAPHICS_TARGET retronomicon-vulkan)
elseif(RETRONOMICON_GRAPHICS_BACKEND STREQUAL "DIRECTX")
    add_subdirectory(drivers/graphics/directx retronomicon_directx_build)
    set(RETRONOMICON_GRAPHICS_TARGET retronomicon-directx)
elseif(NOT RETRONOMICON_GRAPHICS_BACKEND STREQUAL "NONE")
    message(FATAL_ERROR "Unknown RETRONOMICON_GRAPHICS_BACKEND: ${RETRONOMICON_GRAPHICS_BACKEND}")
endif()

if(TARGET retronomicon-sdl-input OR TARGET retronomicon-opengl-input)
    add_subdirectory(tests/input)
endif()

if(NOT RETRONOMICON_AUDIO_BACKEND STREQUAL "NONE")
    add_subdirectory(retronomicon-audio retronomicon_audio_build)
    if(RETRONOMICON_AUDIO_BACKEND STREQUAL "SDL_MIXER")
        set(RETRONOMICON_AUDIO_TARGET retronomicon-audio-sdl-mixer)
    elseif(RETRONOMICON_AUDIO_BACKEND STREQUAL "OPENAL")
        set(RETRONOMICON_AUDIO_TARGET retronomicon-audio-openal)
    elseif(RETRONOMICON_AUDIO_BACKEND STREQUAL "XAUDIO2")
        set(RETRONOMICON_AUDIO_TARGET retronomicon-audio-xaudio2)
    else()
        message(FATAL_ERROR "Unknown RETRONOMICON_AUDIO_BACKEND: ${RETRONOMICON_AUDIO_BACKEND}")
    endif()
endif()

if(RETRONOMICON_BUILD_CONVERSATION OR RETRONOMICON_BUILD_CONVERSATION_EXAMPLE)
    add_subdirectory(retronomicon-conversation retronomicon_conversation_build)
endif()

if(RETRONOMICON_BUILD_PLATFORMER OR RETRONOMICON_BUILD_PLATFORMER_DEMO)
    add_subdirectory(retronomicon-platformer retronomicon_platformer_build)
endif()

if(RETRONOMICON_BUILD_CARD_BATTLE)
    add_subdirectory(retronomicon-card-battle retronomicon_card_battle_build)
endif()

if(RETRONOMICON_BUILD_SANDBOX)
    add_subdirectory(sandbox)
endif()

# build-arkos.sh stages assets next to the target executables.
if(CMAKE_CROSSCOMPILING)
    set(RETRONOMICON_EXAMPLE_ASSET_DIR "asset")
else()
    set(RETRONOMICON_EXAMPLE_ASSET_DIR "${CMAKE_CURRENT_SOURCE_DIR}/asset")
endif()

if(RETRONOMICON_BUILD_PLATFORMER_DEMO)
    add_subdirectory(retronomicon-platformer-demo retronomicon_platformer_demo_build)
endif()

include(cmake/RetronomiconTargets.cmake)
# JSON support was added in CMake 3.19. Keep older workspace builds working.
if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.19)
    include(tests/check_library_targets.cmake)
    check_library_targets("${CMAKE_CURRENT_SOURCE_DIR}/retronomicon-libraries.json")
endif()

if(RETRONOMICON_BUILD_CONVERSATION_EXAMPLE)
    add_subdirectory(examples/conversation-console)
    add_subdirectory(examples/conversation-example)
endif()

if(RETRONOMICON_BUILD_CONVERSATION_EXAMPLE AND RETRONOMICON_BUILD_PLATFORMER_DEMO)
    add_subdirectory(examples/rooftop-scoop)
endif()

if(RETRONOMICON_SCRIPTING_TARGET)
    add_subdirectory(examples/scripting-console)
endif()
message(STATUS "Retronomicon scripting backend: ${RETRONOMICON_SCRIPTING_BACKEND}")
message(STATUS "Retronomicon graphics backend: ${RETRONOMICON_GRAPHICS_BACKEND}")
message(STATUS "Retronomicon audio backend: ${RETRONOMICON_AUDIO_BACKEND}")

if(RETRONOMICON_GRAPHICS_BACKEND MATCHES "^(SDL|OPENGL|VULKAN|DIRECTX)$")
    add_subdirectory(examples/graphics-demo)
endif()
