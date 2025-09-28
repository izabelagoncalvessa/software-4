find_path(POTRACE_INCLUDE_DIR potrace/potracelib.h
    HINTS
        ${CMAKE_CURRENT_LIST_DIR}/../external/potrace/include
        ENV POTRACE_INCLUDE
)

find_library(POTRACE_LIBRARY NAMES potrace
    HINTS
        ${CMAKE_CURRENT_LIST_DIR}/../external/potrace/lib
        ENV POTRACE_LIB
)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(Potrace DEFAULT_MSG POTRACE_LIBRARY POTRACE_INCLUDE_DIR)

mark_as_advanced(POTRACE_LIBRARY POTRACE_INCLUDE_DIR)