
cmake_minimum_required(VERSION 3.20)

project(tkc_uaf_analyzer_tests
    VERSION 1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)

# --------------------------------------------------
# Paths
# --------------------------------------------------

set(SAFETIFIER_DIR
    "${CMAKE_CURRENT_LIST_DIR}/.."
)

set(STATIC_ANALYSIS_DIR
    "${SAFETIFIER_DIR}/.."
)

set(IR_MIDDLEEND_DIR
    "${STATIC_ANALYSIS_DIR}/../tkc_ir_middleend"
)

set(REPOSITORY_ROOT
    "${CMAKE_CURRENT_LIST_DIR}/../../../.."
)


# --------------------------------------------------
# UAF Analyzer test executable
# --------------------------------------------------

if(BUILD_TESTING)

    add_executable(tkc_uaf_analyzer_test

        # Test suite
        test_uaf_analyzer.cxx

        # UAF Analyzer
        "${SAFETIFIER_DIR}/sair/analyses/uaf/uaf.cxx"

        # Memory State implementation
        "${SAFETIFIER_DIR}/state/src/allocation.cxx"
        "${SAFETIFIER_DIR}/state/src/pointer.cpp"
    )

    # --------------------------------------------------
    # Include directories
    # --------------------------------------------------

    target_include_directories(tkc_uaf_analyzer_test
    PRIVATE
        # Repository root
        "${REPOSITORY_ROOT}"

        # Public headers
        "${REPOSITORY_ROOT}/include"

        # Static analysis
        "${STATIC_ANALYSIS_DIR}"

        # Safetifier internal headers
        "${SAFETIFIER_DIR}"

        # IR headers
        "${IR_MIDDLEEND_DIR}/ir"
        )

    # --------------------------------------------------
    # Compiler options
    # --------------------------------------------------

    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(tkc_uaf_analyzer_test
            PRIVATE
                -Wall
                -Wextra
                -Wpedantic
                -Wconversion
                -Wshadow
        )
    elseif(MSVC)
        target_compile_options(tkc_uaf_analyzer_test
            PRIVATE
                /W4
            )
    endif()

    # --------------------------------------------------
    # CTest
    # --------------------------------------------------

    add_test(
        NAME tkc_uaf_analyzer_test
        COMMAND tkc_uaf_analyzer_test
    )

endif()

