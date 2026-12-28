cmake_minimum_required(VERSION 3.15)
project(retronomicon-graphics LANGUAGES CXX)

if(NOT TARGET Retronomicon::Core)
    add_subdirectory(../retronomicon/core retronomicon_core_build)
endif()

add_library(retronomicon-graphics STATIC
    src/render_queue.cpp
    src/rendering_server.cpp
    src/texture_manager.cpp
)
add_library(Retronomicon::Graphics ALIAS retronomicon-graphics)
target_compile_features(retronomicon-graphics PUBLIC cxx_std_17)
target_include_directories(retronomicon-graphics PUBLIC include)
target_link_libraries(retronomicon-graphics PUBLIC Retronomicon::Core)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    include(CTest)
    if(BUILD_TESTING)
        include(../retronomicon/cmake/RetronomiconTests.cmake)
        add_subdirectory(../retronomicon/external/catch2 catch2_build)
        add_subdirectory(tests)
    endif()
endif()
