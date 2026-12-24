cmake_minimum_required(VERSION 3.20)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

project(tkc
    VERSION 1.0
    LANGUAGES CXX
)

add_subdirectory(compiler/tkc_frontend)
add_subdirectory(compiler/tkc_ir_middleend)
add_subdirectory(compiler/tkc_static_analysis/semantic)
add_subdirectory(compiler/tkc_static_analysis/safetifier)
add_subdirectory(compiler/tkc_frontend)
add_subdirectory(compiler/tkc_diagnostics)
add_subdirectory(compiler/tkc_global_symbol_Table)

include(cmake/compiler_options.cmake)


target_include_directories(tkc INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/tkc_frontend/lexer
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/tkc_static_analysis/semantic
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/tkc_frontend/common
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/tkc_frontend/common/file
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/tkc_frontend/common/source
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/tkc_frontend/parser
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/tkc_ir_middleend/ir
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/tkc_static_analysis/safetifier
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/tkc_frontend/ast
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/tkc_static_analysis
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/tkc_frontend
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/tkc_ir_middleend
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/tkc_diagnostics
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/
)




