add_library(tkc_file_source STATIC 
file/file.cxx
)

target_include_directories(tkc_file_source PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/
)

add_library(tkc_include_sourcre_get STATIC
source/source_loader.cxx
)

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