add_executable(input-adapter-tests test_menu_input.cpp)
target_link_libraries(input-adapter-tests PRIVATE Retronomicon::Input Catch2::Catch2WithMain)
if(TARGET retronomicon-sdl-input)
    target_compile_definitions(input-adapter-tests PRIVATE TEST_SDL SDL_MAIN_HANDLED)
    target_link_libraries(input-adapter-tests PRIVATE retronomicon-sdl-input SDL2)
else()
    # Exercise the production object with test implementations of the GLFW calls.
    target_sources(input-adapter-tests PRIVATE $<TARGET_OBJECTS:retronomicon-opengl-input>)
    target_include_directories(input-adapter-tests PRIVATE
        ${RETRO_OPENGL_DIR}/include ${RETRO_OPENGL_DIR}/external/glfw/include)
    target_compile_definitions(input-adapter-tests PRIVATE GLFW_INCLUDE_NONE)
endif()
retronomicon_register_tests(input-adapter-tests)
