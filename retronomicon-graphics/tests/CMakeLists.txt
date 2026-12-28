add_executable(retronomicon-graphics-tests test_graphics.cpp)
target_link_libraries(retronomicon-graphics-tests PRIVATE
    Retronomicon::Graphics Catch2::Catch2WithMain)
retronomicon_register_tests(retronomicon-graphics-tests)
