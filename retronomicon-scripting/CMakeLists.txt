cmake_minimum_required(VERSION 3.18)
project(retronomicon-scripting LANGUAGES C CXX)

include(FetchContent)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
FetchContent_Declare(retro_lua
    URL https://www.lua.org/ftp/lua-5.4.8.tar.gz
    URL_HASH SHA256=4f18ddae154e793e46eeab727c59ef1c0c0c2b744e7b94219710d76f530629ae)
# Only use the header tree. sol2's own CMake project configures a second Lua.
FetchContent_Declare(retro_sol2
    URL https://codeload.github.com/ThePhD/sol2/tar.gz/refs/tags/v3.5.0
    URL_HASH SHA256=86c0f6d2836b184a250fc2907091c076bf53c9603dd291eaebade36cc342e13c
    SOURCE_SUBDIR include)
FetchContent_MakeAvailable(retro_lua retro_sol2)

file(GLOB lua_sources "${retro_lua_SOURCE_DIR}/src/*.c")
list(REMOVE_ITEM lua_sources "${retro_lua_SOURCE_DIR}/src/lua.c" "${retro_lua_SOURCE_DIR}/src/luac.c")
add_library(retronomicon-lua-runtime STATIC ${lua_sources})
target_include_directories(retronomicon-lua-runtime PUBLIC "${retro_lua_SOURCE_DIR}/src")
if(UNIX)
    target_link_libraries(retronomicon-lua-runtime PRIVATE m)
endif()

add_library(retronomicon-scripting-lua STATIC src/script_component.cpp src/script_system.cpp)
target_compile_features(retronomicon-scripting-lua PUBLIC cxx_std_17)
target_include_directories(retronomicon-scripting-lua PUBLIC include)
target_include_directories(retronomicon-scripting-lua SYSTEM PRIVATE "${retro_sol2_SOURCE_DIR}/include")
target_link_libraries(retronomicon-scripting-lua PUBLIC retronomicon PRIVATE retronomicon-lua-runtime)

if(COMMAND retronomicon_register_tests)
    add_executable(retronomicon-scripting-tests tests/test_scripting.cpp)
    target_link_libraries(retronomicon-scripting-tests PRIVATE retronomicon-scripting-lua Catch2::Catch2WithMain)
    target_compile_definitions(retronomicon-scripting-tests PRIVATE SCRIPT_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/tests/")
    retronomicon_register_tests(retronomicon-scripting-tests)
endif()
