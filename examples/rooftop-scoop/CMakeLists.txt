# The story comes from the conversation module and the level from the platformer demo.
set(ROOFTOPS "${PROJECT_SOURCE_DIR}/retronomicon-platformer-demo")

# The game itself needs no driver, so its tests run in every build.
add_library(rooftop-scoop-game STATIC game.cpp)
target_include_directories(rooftop-scoop-game PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(rooftop-scoop-game PUBLIC Retronomicon::Conversation Retronomicon::PlatformerDemo)

if(TARGET Catch2::Catch2WithMain)
    add_executable(rooftop-scoop-tests test_game.cpp)
    target_link_libraries(rooftop-scoop-tests PRIVATE rooftop-scoop-game Catch2::Catch2WithMain)
    target_include_directories(rooftop-scoop-tests PRIVATE "${PROJECT_SOURCE_DIR}/retronomicon-platformer/tests")
    target_compile_definitions(rooftop-scoop-tests PRIVATE
        EXAMPLE_ROOT="${PROJECT_SOURCE_DIR}"
    EXAMPLE_ROOFTOPS="${ROOFTOPS}"
        EXAMPLE_STORIES="${CMAKE_CURRENT_SOURCE_DIR}/story")
    retronomicon_register_tests(rooftop-scoop-tests)
endif()

if(NOT RETRONOMICON_GRAPHICS_BACKEND MATCHES "^(SDL|OPENGL|DIRECTX)$")
    return()
endif()

add_executable(rooftop-scoop main.cpp)
target_link_libraries(rooftop-scoop PRIVATE
    rooftop-scoop-game Retronomicon::Graphics
    Retronomicon::GraphicsBackend $<TARGET_NAME_IF_EXISTS:Retronomicon::Audio>)
target_compile_definitions(rooftop-scoop PRIVATE
    EXAMPLE_${RETRONOMICON_GRAPHICS_BACKEND}
    EXAMPLE_ROOT="${PROJECT_SOURCE_DIR}"
    EXAMPLE_ROOFTOPS="${ROOFTOPS}"
    EXAMPLE_STORIES="${CMAKE_CURRENT_SOURCE_DIR}/story")
if(RETRONOMICON_GRAPHICS_BACKEND STREQUAL "SDL")
    target_link_libraries(rooftop-scoop PRIVATE SDL2 SDL2_ttf)
    target_compile_definitions(rooftop-scoop PRIVATE SDL_MAIN_HANDLED)
elseif(RETRONOMICON_GRAPHICS_BACKEND STREQUAL "OPENGL")
    target_link_libraries(rooftop-scoop PRIVATE glad glfw)
endif()

# A folder that runs on its own. Configure with BUILD_SHARED_LIBS=OFF, so that only
# libraries without further bundled dependencies remain to be copied. SDL also needs
# SDL_SHARED=ON, or the game would link the system's SDL2.
set(component COMPONENT rooftop-scoop EXCLUDE_FROM_ALL)
install(TARGETS rooftop-scoop RUNTIME DESTINATION . ${component})
install(DIRECTORY story DESTINATION . ${component})
if(CMAKE_CROSSCOMPILING)
    # A handheld must use its own SDL2, which has the driver for its screen.
    install(DIRECTORY muos/ DESTINATION . USE_SOURCE_PERMISSIONS ${component})
else()
    set_target_properties(rooftop-scoop PROPERTIES INSTALL_RPATH "$ORIGIN/lib")
    install(CODE "
    file(GLOB libraries \"${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/*.so.[0-9]*\")
    list(FILTER libraries EXCLUDE REGEX libCatch2)
    file(INSTALL \${libraries} DESTINATION \"\${CMAKE_INSTALL_PREFIX}/lib\"
         TYPE SHARED_LIBRARY FOLLOW_SYMLINK_CHAIN)" ${component})
endif()
foreach(file IN ITEMS
        conversation/characters.json conversation/characters/jenna_liss.json
        font/manaspc.ttf
        image/office_door.png image/retronomicon_logo_v2.png
        image/rooftop.png image/space.png
        sound/foley/funny_swish.ogg sound/music/background_music.ogg
        tachi/reporter.png)
    get_filename_component(folder "${file}" DIRECTORY)
    install(FILES "${PROJECT_SOURCE_DIR}/asset/${file}" DESTINATION "asset/${folder}" ${component})
endforeach()
install(DIRECTORY "${ROOFTOPS}/level" DESTINATION . ${component})
install(DIRECTORY "${ROOFTOPS}/asset/platformer" DESTINATION asset ${component})
# The effects are Ogg files. The folder also holds an MP3 that no game uses.
install(DIRECTORY "${ROOFTOPS}/asset/sound/foley" DESTINATION asset/sound ${component} FILES_MATCHING PATTERN "*.ogg")
