#pragma once
#include <string>
#include <chrono>
#include <thread>
#include <functional>

#include <liveMedia.hh>
#include <BasicUsageEnvironment.hh>
#include <GroupsockHelper.hh>
#include <opencv2/opencv.hpp>
#include "util/va_util/codec/H264/encoderG.h"

namespace RTSP
{
    struct EncodeData
    {
        std::vector<uint8_t> buffer;
        size_t offset{0};
    };
    using FetchDataCallback = std::function<bool(EncodeData& encodeData)>;
}

namespace RTSP
{
    class RTSP_Server
    {
    public:
        using Encoder = va_util::codec::H264::Encoder;
        using CodecParam = va_util::codec::H264::Encoder::CodecParam;
        using FrameData = cv::cuda::GpuMat;
        struct Payload
        {
            size_t frame_idx;
            double timeStamp;
        };
        struct Param
        {
            std::string path;
            size_t port;
            size_t width;
            size_t height;
            size_t frameRate;
        };
    public:
        RTSP_Server();
        ~RTSP_Server();
        void init(Param& param);
        bool start();
        void stop();
        void updateData(FrameData& img, const Payload& payload);
    private:
        bool m_fetchData(EncodeData& out);
        void m_serverLoop();

    public:
        std::string url;
    private:
        struct Context{
            TaskScheduler* scheduler{nullptr};
            UsageEnvironment* env   {nullptr};
            RTSPServer* rtspServer  {nullptr};
            ServerMediaSession* sms {nullptr};
            EventLoopWatchVariable flag_stop{false};
        }m_context;
        Encoder m_encoder;
        Param m_param;
        FrameData m_data;
        Payload m_payload;
        std::thread m_thread;
        std::mutex m_mutex;
        std::mutex m_dataMutex;
        bool m_isInit{false};
        bool m_isOpen{false};
        bool m_isUpdate{false};
    };
}