cmake_minimum_required(VERSION 3.15)
set(CMAKE_CXX_STANDARD 20)
project(test LANGUAGES CXX CUDA)

set(test_dir "${CMAKE_SOURCE_DIR}/bin_test/$<CONFIG>")
set(src_source
    "main.cpp"
)

set(exe "server_test")
add_executable(${exe} ${src_source})

target_include_directories(${exe} PRIVATE
    ${project_dir}
    ${live555_include_dir}
    ${opencv_include_dir}
    ${ffmpeg_include_dir}
    ${cuda_include_dir}
)

target_link_libraries(${exe}
    ${windows_lib}
    ${live555_lib}
    ${opencv_lib}
    ${ffmpeg_lib}
    rtsp_server_lib
)

set_target_properties(${exe} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${test_dir}
)