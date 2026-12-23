cmake_minimum_required(VERSION 3.20)
project(TKCLexerTests LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)

include(CTest)

add_library(tkc_lexer STATIC
    src/lexer.cxx
    ../common/file/file.cxx
    src/read_identifiers.cxx
    src/read_operators.cxx
)



target_include_directories(tkc_lexer PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/
    ${CMAKE_CURRENT_SOURCE_DIR}/../common
)

if(BUILD_TESTING)

    add_executable(lexer_test
        tests/test_lexer.cxx
    )

    target_link_libraries(lexer_test PRIVATE
        tkc_lexer
    )

    add_test(NAME lexer_test COMMAND lexer_test)
endif()

