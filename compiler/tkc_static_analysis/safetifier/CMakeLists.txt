add_library(tkc_safetifier STATIC
    # Safetifier
    cfg/analysis/cfg.cxx
    cfg/analysis/dataflow/dataflow.cxx
    cfg/analysis/dataflow/dataflowstate.cxx
    cfg/analysis/dataflow/transfer_functions.cxx
    cfg/analysis/dataflow/solver/solver.cxx
    
    # SAIR
    sair/analyses/uaf/uaf.cxx
)

add_subdirectory(state)

