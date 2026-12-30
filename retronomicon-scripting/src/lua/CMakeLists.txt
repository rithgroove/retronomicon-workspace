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

target_include_directories(${RETRONOMICON_SCRIPTING_TARGET} SYSTEM PRIVATE "${retro_sol2_SOURCE_DIR}/include")
target_link_libraries(${RETRONOMICON_SCRIPTING_TARGET} PRIVATE retronomicon-lua-runtime)
set(RETRONOMICON_SCRIPT_EXTENSION lua PARENT_SCOPE)
