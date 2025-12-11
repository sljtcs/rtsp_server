#pragma once

#include <opencv2/opencv.hpp>
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavutil/imgutils.h>
#include <libswscale/swscale.h>
}

namespace va_util::codec::H264
{
    class Encoder
    {
    public:
        struct CodecParam
        {
            size_t width;
            size_t height;
            size_t frameRate{30};
            size_t bitRate{6000000};
        };
    public:
        Encoder();
        ~Encoder();
    public:
        void init(CodecParam& codecParam);
        bool encode(cv::cuda::GpuMat& img, std::vector<uint8_t>& out);
        bool encode(cv::cuda::GpuMat& img, std::vector<uint8_t>& out, const std::vector<uint8_t>& payload);
    private:
        AVPacket pkt;
        cv::cuda::GpuMat gpuBGR;
        AVCodecContext* codecCtx    {nullptr};
        AVFrame* frame_cpu          {nullptr};
        AVFrame* frame_gpu          {nullptr};
        AVBufferRef* hw_device_ctx  {nullptr};
    };
}