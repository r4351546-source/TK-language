add_library(tkc_diagnostic STATIC
src/diagnostic_code_generator.cxx
)

target_link_libraries(
tkc_diagnostic
PUBLIC
tkc_includes
)

