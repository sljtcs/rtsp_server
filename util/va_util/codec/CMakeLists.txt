add_subdirectory(H264)

set(lib "codec_lib")
add_library(${lib} INTERFACE)
target_link_libraries(${lib} INTERFACE
    codec_H264_lib
)