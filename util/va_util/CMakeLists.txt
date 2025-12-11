add_subdirectory(codec)

set(lib "va_util_lib")
add_library(${lib} INTERFACE)
target_link_libraries(${lib} INTERFACE
    codec_lib
)