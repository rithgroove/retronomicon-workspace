add_executable(graphics-demo EXCLUDE_FROM_ALL main.cpp)
target_link_libraries(graphics-demo PRIVATE Retronomicon::Graphics ${RETRONOMICON_GRAPHICS_TARGET})
target_compile_definitions(graphics-demo PRIVATE
    DEMO_${RETRONOMICON_GRAPHICS_BACKEND}
    DEMO_LOGO="${RETRONOMICON_EXAMPLE_ASSET_DIR}/image/retronomicon_logo_v2.png"
)
if(RETRONOMICON_GRAPHICS_BACKEND STREQUAL "SDL")
    target_link_libraries(graphics-demo PRIVATE SDL2)
    target_compile_definitions(graphics-demo PRIVATE SDL_MAIN_HANDLED)
else()
    target_link_libraries(graphics-demo PRIVATE glad glfw)
endif()
