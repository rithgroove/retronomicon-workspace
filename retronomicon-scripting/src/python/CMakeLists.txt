find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter Development.Embed)
FetchContent_Declare(retro_pybind11
    URL https://codeload.github.com/pybind/pybind11/tar.gz/refs/tags/v3.0.1
    URL_HASH SHA256=741633da746b7c738bb71f1854f957b9da660bcd2dce68d71949037f0969d0ca
    SOURCE_SUBDIR include)
FetchContent_MakeAvailable(retro_pybind11)
target_include_directories(${RETRONOMICON_SCRIPTING_TARGET} SYSTEM PRIVATE "${retro_pybind11_SOURCE_DIR}/include")
target_link_libraries(${RETRONOMICON_SCRIPTING_TARGET} PRIVATE Python3::Python)
set(RETRONOMICON_SCRIPT_EXTENSION py PARENT_SCOPE)
