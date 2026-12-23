cmake_minimum_required(VERSION 3.20)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

project(tkc
    VERSION 1.0
    LANGUAGES CXX
)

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


