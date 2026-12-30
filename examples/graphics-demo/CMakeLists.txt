# Both executables need a real display. Keep them out of headless builds.
add_executable(graphics-demo EXCLUDE_FROM_ALL main.cpp)
set(demo_targets graphics-demo)
if(RETRONOMICON_GRAPHICS_BACKEND STREQUAL "VULKAN")
    target_link_libraries(graphics-demo PRIVATE Retronomicon::Engine)
    target_compile_definitions(graphics-demo PRIVATE SDL_MAIN_HANDLED)
else()
    add_executable(graphics-verification EXCLUDE_FROM_ALL verify.cpp)
    list(APPEND demo_targets graphics-verification)
    target_compile_definitions(graphics-verification PRIVATE
        TEST_FONT="${RETRONOMICON_EXAMPLE_ASSET_DIR}/font/manaspc.ttf")
endif()
foreach(target IN LISTS demo_targets)
    target_link_libraries(${target} PRIVATE Retronomicon::Graphics Retronomicon::GraphicsBackend)
    target_compile_definitions(${target} PRIVATE DEMO_${RETRONOMICON_GRAPHICS_BACKEND})
    if(RETRONOMICON_GRAPHICS_BACKEND STREQUAL "SDL")
        target_link_libraries(${target} PRIVATE SDL2)
        target_compile_definitions(${target} PRIVATE SDL_MAIN_HANDLED)
    elseif(RETRONOMICON_GRAPHICS_BACKEND STREQUAL "OPENGL")
        target_link_libraries(${target} PRIVATE glad glfw)
    endif()
endforeach()
target_compile_definitions(graphics-demo PRIVATE
    DEMO_IMAGES="${RETRONOMICON_EXAMPLE_ASSET_DIR}/image/")
if(RETRONOMICON_GRAPHICS_BACKEND STREQUAL "SDL")
    target_link_libraries(graphics-verification PRIVATE SDL2_ttf)
endif()

# Stage a relocatable Linux demo that uses the device's SDL video drivers.
if(CMAKE_CROSSCOMPILING AND CMAKE_SYSTEM_NAME STREQUAL "Linux"
        AND RETRONOMICON_GRAPHICS_BACKEND STREQUAL "SDL")
    install(TARGETS graphics-demo RUNTIME DESTINATION .
            COMPONENT graphics-device EXCLUDE_FROM_ALL)
    install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/../../asset/image/retronomicon_logo_v2.png"
            DESTINATION asset/image COMPONENT graphics-device EXCLUDE_FROM_ALL)
    install(PROGRAMS run-device.sh DESTINATION .
            COMPONENT graphics-device EXCLUDE_FROM_ALL)
endif()
