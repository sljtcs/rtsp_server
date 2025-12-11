set(src_source
    "encoderG.cpp"
    "nv12_cuda.cu"
)

set(lib "codec_H264_lib")
add_library(${lib} STATIC ${src_source})
target_include_directories(${lib} PUBLIC
    ${opencv_include_dir}
    ${ffmpeg_include_dir}
    ${cuda_include_dir}
)
target_link_libraries(${lib} PUBLIC
    ${opencv_lib}
    ${ffmpeg_lib}
)