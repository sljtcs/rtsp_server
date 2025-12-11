# 3rd
set(3rd_dir ${CMAKE_CURRENT_SOURCE_DIR}/third_party)

# opencv
set(opencv_include_dir ${3rd_dir}/opencv/include)
set(opencv_lib ${3rd_dir}/opencv/lib/opencv_world4100.lib)

# libcurl
set(libcurl_include_dir ${3rd_dir}/libcurl/include)
set(libcurl_lib ${3rd_dir}/libcurl/lib/libcurl.lib)

# libdatachannel
set(libdatachannel_include_dir ${3rd_dir}/libdatachannel/include)
set(libdatachannel_lib ${3rd_dir}/libdatachannel/lib/datachannel.lib)

# live555
set(live555_include_dir ${3rd_dir}/live555/include)
set(live555_lib
    ${3rd_dir}/live555/lib/groupsock.lib
    ${3rd_dir}/live555/lib/liveMedia.lib
    ${3rd_dir}/live555/lib/UsageEnvironment.lib
    ${3rd_dir}/live555/lib/BasicUsageEnvironment.lib
    ${3rd_dir}/live555/lib/libssl.lib
    ${3rd_dir}/live555/lib/libcrypto.lib
)

# windows
set(windows_lib
    Ws2_32
)

# ffmpeg
set(ffmpeg_include_dir ${3rd_dir}/ffmpeg/include)
set(ffmpeg_lib
    ${3rd_dir}/ffmpeg/lib/avcodec.lib
    # ${3rd_dir}/ffmpeg/lib/avdevice.lib
    # ${3rd_dir}/ffmpeg/lib/avfilter.lib
    ${3rd_dir}/ffmpeg/lib/avformat.lib
    ${3rd_dir}/ffmpeg/lib/avutil.lib
    # ${3rd_dir}/ffmpeg/lib/swresample.lib
    ${3rd_dir}/ffmpeg/lib/swscale.lib
)

# cuda
set(cuda_include_dir ${3rd_dir}/cuda/11.8/include)
set(cuda_lib
    ${3rd_dir}/cuda/11.8/lib/nppicc.lib
)

# ydproto
set(ydproto_include_dir ${3rd_dir}/ydproto/include)