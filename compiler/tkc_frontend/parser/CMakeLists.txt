add_library(tkc_parser STATIC 
src/memory.cxx
src/parser.cxx
)

target_include_directories(tkc_parser PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/
)

target_link_libraries(
tkc_parser
PUBLIC
tkc_includes
)

if(BUILD_TESTING)
    add_executable(parser_test tests/test_parser.cxx)
    target_link_libraries(parser_test PRIVATE tkc_parser tkc_includes)
    add_test(NAME parser_test COMMAND parser_test)
endif()

