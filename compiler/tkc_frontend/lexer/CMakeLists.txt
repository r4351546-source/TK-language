add_library(tkc_lexer STATIC
src/lexer.cxx
src/read_identifiers.cxx
src/read_operators.cxx
)

target_link_libraries(
tkc_lexer
PUBLIC
tkc_includes
)

target_include_directories(tkc_lexer PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/
)

if(BUILD_TESTING)
    add_executable(lexer_test tests/test_lexer.cxx)
    target_link_libraries(lexer_test PRIVATE tkc_lexer tkc_includes)
    add_test(NAME lexer_test COMMAND lexer_test)
endif()

