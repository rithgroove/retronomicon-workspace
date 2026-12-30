add_executable(scripting-console EXCLUDE_FROM_ALL main.cpp)
target_link_libraries(scripting-console PRIVATE Retronomicon::Scripting)
target_compile_definitions(scripting-console PRIVATE SCRIPT_PATH="${RETRONOMICON_EXAMPLE_ASSET_DIR}/scripting/move.${RETRONOMICON_SCRIPT_EXTENSION}")
