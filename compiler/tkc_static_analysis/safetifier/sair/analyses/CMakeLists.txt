add_library(tkc_sftr_uaf_analysis STATIC
uaf/uaf.cpp
)

target_link_libraries(
tkc_sftr_uaf_analysis
PUBLIC
tkc_includes
)