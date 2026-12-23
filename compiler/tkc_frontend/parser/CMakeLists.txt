cmake_minimum_required(VERSION 3.20)

project(tkc_source_tests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


add_library(tkc_parser STATIC 
src/memory.cxx
src/parser.cxx
)

target_include_directories(tkc_parser PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/
    ${CMAKE_CURRENT_SOURCE_DIR}/../lexer
    ${CMAKE_CURRENT_SOURCE_DIR}/../ast
)


if(BUILD_TESTING)
    add_executable(parser_test tests/test_parser.cxx)
    target_link_libraries(parser_test PRIVATE tkc_parser)
    add_test(NAME parser_test COMMAND parser_test)
endif()

