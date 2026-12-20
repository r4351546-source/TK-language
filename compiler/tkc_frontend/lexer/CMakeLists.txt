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