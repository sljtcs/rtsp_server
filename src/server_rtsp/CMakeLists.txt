set(src_source
    "rtsp_server.cpp"
)

set(lib "rtsp_server_lib")
add_library(${lib} STATIC ${src_source})
target_include_directories(${lib} PRIVATE
    ${project_dir}
    ${ydproto_include_dir}
    ${live555_include_dir}
    ${opencv_include_dir}
)

target_link_libraries(${lib} PUBLIC
    ${windows_lib}
    ${live555_lib}
    ${opencv_lib}
    util_lib
)