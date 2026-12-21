cmake_minimum_required(VERSION 3.20)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

project(tkc
    VERSION 1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_COMPILER "g++")

add_subdirectory(compiler/tkc_frontend/lexer)
add_subdirectory(compiler/tkc_frontend/parser)
add_subdirectory(compiler/tkc_ir_middleend)
add_subdirectory(compiler/tkc_static_analysis/semantic)
add_subdirectory(compiler/tkc_static_analysis/safetifier)
add_subdirectory(compiler/tkc_frontend/common)
add_subdirectory(compiler/tkc_diagnostics)

include(cmake/compiler_options.cmake)


add_library(tkc_includes INTERFACE)

# tkc_includes — shared library for include 

target_include_directories(tkc_includes INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/tkc_frontend/lexer
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/tkc_static_analysis/semantic
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/tkc_frontend/common
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/tkc_frontend/common/file
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/tkc_frontend/common/getSource
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/tkc_frontend/parser
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/tkc_ir_middleend/ir
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/tkc_static_analysis/safetifier
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/tkc_frontend/ast
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/tkc_static_analysis
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/tkc_frontend
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/tkc_ir_middleend
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/tkc_diagnostics
)

target_link_libraries(tkc_file_source PRIVATE tkc_includes)
target_link_libraries(tkc_lexer PRIVATE tkc_includes tkc_file_source)
target_link_libraries(tkc_include_sourcre_get PRIVATE tkc_includes tkc_lexer tkc_file_source)

include(CTest)

if(BUILD_TESTING)
    add_executable(lexer_test tests/test_lexer.cxx)
    target_link_libraries(lexer_test PRIVATE tkc_lexer tkc_includes)
    add_test(NAME lexer_test COMMAND lexer_test)

    add_executable(parser_test tests/test_parser.cxx)
    target_link_libraries(parser_test PRIVATE tkc_parser tkc_includes)
    add_test(NAME parser_test COMMAND parser_test)

    add_executable(source_loader_test tests/test_source_loader.cxx)
    target_link_libraries(source_loader_test PRIVATE tkc_include_sourcre_get tkc_includes)
    add_test(NAME source_loader_test COMMAND source_loader_test
             "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/source_loader")
endif()
