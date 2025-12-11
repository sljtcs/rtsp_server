#pragma once
#include "encoderG.h"
#include "sei.hpp"
#include "nv12_cuda.h"
#include <opencv2/cudaimgproc.hpp>
// #include <cuda_runtime.h>

namespace va_util::codec::H264
{
    Encoder::Encoder()
    {
        av_init_packet(&pkt);
        pkt.data = nullptr;
        pkt.size = 0;
        av_packet_unref(&pkt);
    }

    Encoder::~Encoder()
    {
        av_packet_unref(&pkt);
        if(frame_cpu) av_frame_free(&frame_cpu);
        if(frame_gpu) av_frame_free(&frame_gpu);
        if(codecCtx) avcodec_free_context(&codecCtx);
        if(hw_device_ctx) av_buffer_unref(&hw_device_ctx);
    }
}

namespace va_util::codec::H264
{
    void Encoder::init(CodecParam& codecParam)
    {
        const AVCodec* codec = avcodec_find_encoder_by_name("h264_nvenc");
        codecCtx = avcodec_alloc_context3(codec);

        {
            codecCtx->width = codecParam.width;
            codecCtx->height = codecParam.height;
            codecCtx->bit_rate = codecParam.bitRate;
            codecCtx->time_base = AVRational{1, (int)codecParam.frameRate};
            codecCtx->pix_fmt = AV_PIX_FMT_CUDA;
            codecCtx->gop_size = codecParam.frameRate;
        }

        // CUDA设备上下文
        av_hwdevice_ctx_create(&hw_device_ctx, AV_HWDEVICE_TYPE_CUDA, nullptr, nullptr, 0);
        codecCtx->hw_device_ctx = av_buffer_ref(hw_device_ctx);

        // 硬件帧上下文
        AVBufferRef* hw_frames_ref = av_hwframe_ctx_alloc(codecCtx->hw_device_ctx);
        AVHWFramesContext* frames_ctx = (AVHWFramesContext*)hw_frames_ref->data;
        frames_ctx->format    = AV_PIX_FMT_CUDA;   // GPU buffer格式
        frames_ctx->sw_format = AV_PIX_FMT_NV12;   // CPU 访问格式
        frames_ctx->width     = codecParam.width;
        frames_ctx->height    = codecParam.height;
        av_hwframe_ctx_init(hw_frames_ref); // 初始化
        codecCtx->hw_frames_ctx = av_buffer_ref(hw_frames_ref);

        // 开启编码器
        AVDictionary* param = nullptr;
        av_dict_set(&param, "rc", "cbr", 0);
        av_dict_set(&param, "gpu", "0", 0);
        av_dict_set(&param, "preset", "p7", 0);
        av_dict_set(&param, "max_w", "8192", 0);
        av_dict_set(&param, "max_h", "8192", 0);
        avcodec_open2(codecCtx, codec, &param);
        av_dict_free(&param); // 释放编码器参数内存

        // CPU->GPU
        {
            frame_cpu = av_frame_alloc();
            frame_cpu->format   = AV_PIX_FMT_NV12;
            frame_cpu->width    = codecCtx->width;
            frame_cpu->height   = codecCtx->height;
            av_frame_get_buffer(frame_cpu, 32); // 分配buffer

            frame_gpu = av_frame_alloc();
            frame_gpu->format   = AV_PIX_FMT_CUDA;
            frame_gpu->width    = codecCtx->width;
            frame_gpu->height   = codecCtx->height;
            frame_gpu->hw_frames_ctx = av_buffer_ref(codecCtx->hw_frames_ctx);
            av_frame_get_buffer(frame_gpu, 32); // 分配buffer
            av_hwframe_get_buffer(codecCtx->hw_frames_ctx, frame_gpu, 0); // 分配buffer
        }
    }
}

namespace va_util::codec::H264
{
    bool Encoder::encode(cv::cuda::GpuMat& img, std::vector<uint8_t>& out)
    {
        gpuBGR = img;
        convertBGRtoNV12_GPU(
            gpuBGR,
            frame_gpu->data[0], frame_gpu->data[1],
            codecCtx->width, codecCtx->height,
            frame_gpu->linesize[0], frame_gpu->linesize[1]
        );

        if(avcodec_send_frame(codecCtx, frame_gpu) != 0) return false;
        av_packet_unref(&pkt);
        if(avcodec_receive_packet(codecCtx, &pkt) != 0) return false;

        out.assign(pkt.data, pkt.data + pkt.size);
        return true;
    }

    bool Encoder::encode(cv::cuda::GpuMat& img, std::vector<uint8_t>& out, const std::vector<uint8_t>& payload)
    {
        gpuBGR = img;
        convertBGRtoNV12_GPU(
            gpuBGR,
            frame_gpu->data[0], frame_gpu->data[1],
            codecCtx->width, codecCtx->height,
            frame_gpu->linesize[0], frame_gpu->linesize[1]
        );

        if(avcodec_send_frame(codecCtx, frame_gpu) != 0) return false;
        av_packet_unref(&pkt);
        if(avcodec_receive_packet(codecCtx, &pkt) != 0) return false;

        {
            std::vector<uint8_t> SEI = protocol::H264::SEIHandle::build((uint8_t*)payload.data(), payload.size());
            size_t length = pkt.size + SEI.size();
            out.resize(SEI.size() + pkt.size);
            std::memcpy(out.data(), SEI.data(), SEI.size());
            std::memcpy(out.data() + SEI.size(), pkt.data, pkt.size);
        }
        return true;
    }
}