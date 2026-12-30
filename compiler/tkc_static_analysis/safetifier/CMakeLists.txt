project(tkc_uaf_analyzer_test LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)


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

if(BUILD_TESTING)
    # uaf analyzer test
project(tkc_uaf_analyzer_test LANGUAGES CXX)
    add_executable(tkc_uaf_analyzer_test tests/test_uaf_analyzer.cxx)
    target_link_libraries( PRIVATE tkc)
    add_test(NAME tkc_uaf_analyzer_test COMMAND tkc_uaf_analyzer_test)

endif()


