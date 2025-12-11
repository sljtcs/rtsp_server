set(lib "util_lib")
add_subdirectory(va_util)
add_library(${lib} INTERFACE)
target_link_libraries(${lib} INTERFACE
    va_util_lib
)