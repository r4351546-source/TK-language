function(set_compiler_options TARGET_NAME)

    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU")

        target_compile_options(${TARGET_NAME} PRIVATE
            -Wall
            -Wextra
            -Wpedantic
            -Wconversion
            -Wshadow
        )

    endif()

    target_compile_options(${TARGET_NAME} PRIVATE
        $<$<CONFIG:Debug>:-O0>
        $<$<CONFIG:Release>:-O3>
    )

endfunction()

