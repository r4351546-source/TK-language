add_library(tkc_semantic STATIC 
analyzer/analyzer.cxx
analyzer/statements.cxx
analyzer/expressions.cxx
analyzer/variables.cxx
type/type.cxx
symbol/symbol.cxx
symboltable/smb.cxx
)

target_link_libraries(
tkc_semantic
PUBLIC
tkc_includes
)
