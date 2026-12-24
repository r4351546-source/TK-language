
# SAIR(Semantic Analysis for Intermediate Represantation(IR)) - the part of tkl safetifier 
# SAIR analyses IR for memory leaks and memory-related error

add_library(tkc_sftr_sair STATIC
cfg/analysis/cfg.cpp

cfg/analysis/dataflow/dataflow.cxx
cfg/analysis/dataflow/dataflowstate.cxx
cfg/analysis/dataflow/transferFunctions.cxx

cfg/analysis/dataflow/solver/solver.cxx

analyses/uaf/uaf.cpp
)

target_link_libraries(
tkc_sftr_sair
PUBLIC
tkc
)