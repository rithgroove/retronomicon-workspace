cmake_minimum_required(VERSION 3.18)
project(retronomicon-scripting LANGUAGES C CXX)

include(FetchContent)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

add_library(${RETRONOMICON_SCRIPTING_TARGET} STATIC
    src/script_component.cpp src/script_system.cpp src/${scripting_language}/instance.cpp)
target_compile_features(${RETRONOMICON_SCRIPTING_TARGET} PUBLIC cxx_std_17)
target_include_directories(${RETRONOMICON_SCRIPTING_TARGET} PUBLIC include)
target_link_libraries(${RETRONOMICON_SCRIPTING_TARGET} PUBLIC retronomicon)
add_subdirectory(src/${scripting_language})
set(RETRONOMICON_SCRIPT_EXTENSION "${RETRONOMICON_SCRIPT_EXTENSION}" PARENT_SCOPE)

if(COMMAND retronomicon_register_tests)
    add_executable(retronomicon-scripting-tests tests/test_scripting.cpp)
    target_link_libraries(retronomicon-scripting-tests PRIVATE ${RETRONOMICON_SCRIPTING_TARGET} Catch2::Catch2WithMain)
    target_compile_definitions(retronomicon-scripting-tests PRIVATE SCRIPT_EXT=".${RETRONOMICON_SCRIPT_EXTENSION}" SCRIPT_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/tests/")
    retronomicon_register_tests(retronomicon-scripting-tests)
endif()
