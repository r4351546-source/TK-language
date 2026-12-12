cmake_minimum_required(VERSION 3.20)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

project(tklc
    VERSION 1.0
    LANGUAGES CXX
)

add_executable(tklc

    # source loader for reading source files
    file/source_loader.cxx

    # IR
    ir/allocfree.cxx
    ir/ir.cxx

    # lexer
    lexer/lexer.cxx

    #parser
    parser/memory.cxx
    
    # get file source
    file/file.cxx
    # parser
    parser/parser.cxx
    # semantic analysis
    semantic/analyzer/analyzer.cxx
    semantic/symboltable/smb.cxx
    semantic/symbol/symbol.cxx
    semantic/Type/type.cxx

    # safetifier
    safetifier/state/pointer.cpp
    safetifier/state/allocation.cxx
    safetifier/state/memory_state_merging.cpp
    safetifier/CFG/analysis/dataflow/dataflow.cxx
    safetifier/CFG/analysis/dataflow/dataflowstate.cxx
    safetifier/CFG/analysis/dataflow/transferFunctions.cxx
    safetifier/CFG/analysis/cfg.cpp
    safetifier/CFG/analysis/dataflow/solver/solver.cxx
    
)

target_include_directories(tklc PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/lexer
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/semantic
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/file
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/parser
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/ir
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/safetifier
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler
)



include(CTest)

if(BUILD_TESTING)

    add_executable(lexer_test
        tests/test_lexer.cxx
        lexer/lexer.cxx
        file/file.cxx
    )
    
    add_test(
        NAME lexer_test
        COMMAND lexer_test
    )


    target_include_directories(lexer_test PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/lexer
        ${CMAKE_CURRENT_SOURCE_DIR}/file
    )

    
endif()