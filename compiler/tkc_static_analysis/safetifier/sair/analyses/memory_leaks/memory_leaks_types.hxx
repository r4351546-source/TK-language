#pragma once

enum class mlresult {
    MEMORY_LEAK,
    MAYBE_MEMORY_LEAK,
    SAFE,
    UNKOWN
};

enum class mlresults {
    ALL_MEMORY_LEAKS,
    ALL_SAFES,
    ALL_UNKOWN,

    HAVE_MEMORY_LEAKS,
    HAVE_MEMORY_LEAKS_AND_UNKOWN,
    HAVE_SAFES_AND_UNKOWN,
    HAVE_MEMORY_LEAKS_AND_SAFES
};

