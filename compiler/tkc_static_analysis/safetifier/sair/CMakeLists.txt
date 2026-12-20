
# SAIR(Semantic Analysis for Intermediate Represantation(IR)) - the part of tkl safetifier 
# SAIR analyses IR for memory leaks and memory-related error

add_library(tkc_sftr_sair STATIC
analysis/cfg.cpp

analysis/dataflow/dataflow.cxx
analysis/dataflow/dataflowstate.cxx
analysis/dataflow/transferFunctions.cxx

analysis/dataflow/solver/solver.cxx
)

target_link_libraries(
tkc_sftr_sair
PUBLIC
tkc_includes
)