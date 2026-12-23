cmake_minimum_required(VERSION 3.20)

project(tkc_source_tests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)

add_library(tkc_file_source STATIC
    file/file.cxx
)

target_include_directories(tkc_file_source PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../lexer
)



add_library(tkc_include_sourcre_get STATIC
    source/source_loader.cxx
    file/file.cxx
    ../lexer/src/lexer.cxx
    ../lexer/src/read_identifiers.cxx
    ../lexer/src/read_operators.cxx
)

target_include_directories(tkc_include_sourcre_get PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../lexer
    ${CMAKE_CURRENT_SOURCE_DIR}/file
)

target_compile_features(tkc_include_sourcre_get PUBLIC cxx_std_20)

if(BUILD_TESTING)
    add_executable(source_loader_test
        tests/test_source_loader.cxx
    )

    target_link_libraries(source_loader_test
        PRIVATE
        tkc_include_sourcre_get
    )

    add_test(
        NAME source_loader_test
        COMMAND source_loader_test
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/source_loader"
    )
endif()


