# The game itself needs no driver, so its tests run in every build.
add_library(conversation-example-game STATIC game.cpp)
target_include_directories(conversation-example-game PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(conversation-example-game PUBLIC Retronomicon::Conversation)

if(TARGET Catch2::Catch2WithMain)
    add_executable(conversation-example-tests test_game.cpp)
    target_link_libraries(conversation-example-tests PRIVATE conversation-example-game Catch2::Catch2WithMain)
    target_compile_definitions(conversation-example-tests PRIVATE
        EXAMPLE_ROOT="${PROJECT_SOURCE_DIR}"
        EXAMPLE_STORIES="${CMAKE_CURRENT_SOURCE_DIR}/story")
    retronomicon_register_tests(conversation-example-tests)
endif()

if(NOT RETRONOMICON_GRAPHICS_BACKEND MATCHES "^(SDL|OPENGL|DIRECTX)$")
    return()
endif()

add_executable(conversation-example main.cpp)
target_link_libraries(conversation-example PRIVATE
    conversation-example-game Retronomicon::Graphics
    Retronomicon::GraphicsBackend $<TARGET_NAME_IF_EXISTS:Retronomicon::Audio>)
target_compile_definitions(conversation-example PRIVATE
    EXAMPLE_${RETRONOMICON_GRAPHICS_BACKEND}
    EXAMPLE_ROOT="${PROJECT_SOURCE_DIR}"
    EXAMPLE_STORIES="${CMAKE_CURRENT_SOURCE_DIR}/story")
if(RETRONOMICON_GRAPHICS_BACKEND STREQUAL "SDL")
    target_link_libraries(conversation-example PRIVATE SDL2 SDL2_ttf)
    target_compile_definitions(conversation-example PRIVATE SDL_MAIN_HANDLED)
    if(NOT CMAKE_CROSSCOMPILING AND SDL_DUMMYVIDEO AND SDL_RENDER AND RETRONOMICON_AUDIO_BACKEND STREQUAL "NONE")
        foreach(story IN ITEMS scoop interview)
            add_test(NAME conversation-render-${story} COMMAND conversation-example --story ${story} --once)
            set_tests_properties(conversation-render-${story} PROPERTIES
                ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software" TIMEOUT 15)
        endforeach()
    endif()
elseif(RETRONOMICON_GRAPHICS_BACKEND STREQUAL "OPENGL")
    target_link_libraries(conversation-example PRIVATE glad glfw)
endif()

# A folder that runs on its own. Configure with BUILD_SHARED_LIBS=OFF, so that only
# libraries without further bundled dependencies remain to be copied. SDL also needs
# SDL_SHARED=ON, or the game would link the system's SDL2.
set(component COMPONENT conversation-example EXCLUDE_FROM_ALL)
install(TARGETS conversation-example RUNTIME DESTINATION . ${component})
install(DIRECTORY story DESTINATION . ${component})
if(CMAKE_CROSSCOMPILING)
    # A handheld must use its own SDL2, which has the driver for its screen.
    install(DIRECTORY muos/ DESTINATION . USE_SOURCE_PERMISSIONS ${component})
else()
    set_target_properties(conversation-example PROPERTIES INSTALL_RPATH "$ORIGIN/lib")
    install(CODE "
    file(GLOB libraries \"${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/*.so.[0-9]*\")
    list(FILTER libraries EXCLUDE REGEX libCatch2)
    file(INSTALL \${libraries} DESTINATION \"\${CMAKE_INSTALL_PREFIX}/lib\"
         TYPE SHARED_LIBRARY FOLLOW_SYMLINK_CHAIN)" ${component})
endif()
foreach(file IN ITEMS
        conversation/characters.json conversation/characters/jenna_liss.json conversation/conversation.json
        font/manaspc.ttf
        image/menu_background.png image/office_door.png image/retronomicon_logo_v2.png
        image/rooftop.png image/space.png
        sound/foley/funny_swish.ogg sound/music/background_music.ogg
        tachi/reporter.png)
    get_filename_component(folder "${file}" DIRECTORY)
    install(FILES "${PROJECT_SOURCE_DIR}/asset/${file}" DESTINATION "asset/${folder}" ${component})
endforeach()
