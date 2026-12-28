add_library(retronomicon-graphics STATIC
    src/render_queue.cpp
    src/rendering_server.cpp
    src/texture_manager.cpp
)
add_library(Retronomicon::Graphics ALIAS retronomicon-graphics)
target_compile_features(retronomicon-graphics PUBLIC cxx_std_17)
target_include_directories(retronomicon-graphics PUBLIC include)
target_link_libraries(retronomicon-graphics PUBLIC retronomicon-math)
