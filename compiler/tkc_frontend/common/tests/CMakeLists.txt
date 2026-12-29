cmake_minimum_required(VERSION 3.20)

# The header-only tests can also run independently of the compiler build.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
    project(tkc_common_tests LANGUAGES CXX)
    enable_testing()
endif()

add_executable(source_location_test test_source_location.cxx)
target_compile_features(source_location_test PRIVATE cxx_std_20)
target_include_directories(source_location_test PRIVATE ..)
add_test(NAME source_location_test COMMAND source_location_test)
