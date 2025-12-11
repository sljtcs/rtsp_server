set(codec_src ${CMAKE_SOURCE_DIR}/util/va_util/codec/ffmpeg/nv12_cuda.cu)

set(src_source
    "rtsp_server.cpp"
    ${codec_src}
)

set(lib "rtsp_server_lib")
add_library(${lib} STATIC ${src_source})
target_include_directories(${lib} PRIVATE
    ${project_dir}
    ${live555_include_dir}
    ${opencv_include_dir}
    ${ffmpeg_include_dir}
    ${cuda_include_dir}
)

target_link_libraries(${lib}
    ${windows_lib}
    ${live555_lib}
    ${opencv_lib}
    ${ffmpeg_lib}
)