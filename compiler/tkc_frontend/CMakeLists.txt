project(tkc_source_tests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


include(CTest)

add_library(tkc_frontend STATIC

# source
source/source_loader.cxx
file/file.cxx

# lexer
lexer/src/lexer.cxx
lexer/src/read_identifiers.cxx
lexer/src/read_operators.cxx

# parser
parser/src/memory.cxx
parser/src/expressions.cxx
parser/src/statements.cxx



)




target_include_directories(tkc_frontend PUBLIC
${CMAKE_CURRENT_SOURCE_DIR}/
${CMAKE_CURRENT_SOURCE_DIR}/../../include
)

if(BUILD_TESTING)
    add_subdirectory(common/tests)

    # source loader test
    add_executable(source_loader_test
        common/source/tests/test_source_loader.cxx
    )

    target_link_libraries(source_loader_test
        PRIVATE
        tkc_frontend
    )

    add_test(
        NAME source_loader_test
        COMMAND source_loader_test
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/source_loader"
    )

    # parser test
    add_executable(parser_test parser/tests/test_parser.cxx)
    target_link_libraries(parser_test PRIVATE tkc_parser)
    add_test(NAME parser_test COMMAND parser_test)

    # lexer test
    add_executable(lexer_test
        lexer/tests/test_lexer.cxx
    )

    target_link_libraries(lexer_test PRIVATE
        tkc_frontend
    )

    add_test(NAME lexer_test COMMAND lexer_test)

endif()


