add_library(tkc_file_source STATIC 
file/file.cxx
)

target_include_directories(tkc_file_source PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/
)

add_library(tkc_include_sourcre_get STATIC
source/source_loader.cxx
)

if(BUILD_TESTING)
    add_executable(source_loader_test tests/test_source_loader.cxx)
    target_link_libraries(source_loader_test PRIVATE tkc_include_sourcre_get tkc_includes)
    add_test(NAME source_loader_test COMMAND source_loader_test
             "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/source_loader")
endif()


target_include_directories(tkc_include_sourcre_get PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/
)


target_link_libraries(
tkc_include_sourcre_get
PUBLIC
tkc_includes
)


target_link_libraries(
tkc_file_source
PUBLIC
tkc_includes
)