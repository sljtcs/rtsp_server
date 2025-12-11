#pragma once
#include <string>
#include <chrono>
#include <thread>
#include <functional>

#include <liveMedia.hh>
#include <BasicUsageEnvironment.hh>
#include <GroupsockHelper.hh>
#include <opencv2/opencv.hpp>
#include "util/va_util/codec/ffmpeg/codecH264_G.hpp"

namespace RTSP
{
    struct EncodeData
    {
        unsigned char* dataPtr;
        size_t length;
        double timeStamp;
    };
    using FetchDataCallback = std::function<bool(EncodeData& encodeData)>;
}

namespace RTSP
{
    class RTSP_Server
    {
    public:
        using Encoder = va_util::codec_ffmpeg_G::EncoderH264;
        using CodecParam = va_util::codec_ffmpeg_G::EncoderH264::CodecParam;
        using OutData = va_util::codec_ffmpeg_G::EncoderH264::EncodeData;
        using FrameData = cv::cuda::GpuMat;
        using TimeStamp = double;
    public:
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
    public:
        void init(Param& param);
        bool start();
        void stop();
        void updateData(FrameData& img, TimeStamp timeStamp);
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
        OutData m_outData;

        Param m_param;
        FrameData m_data;
        TimeStamp m_timeStamp;
        std::thread m_thread;
        std::mutex m_mutex;
        std::mutex m_dataMutex;
        bool m_isInit{false};
        bool m_isOpen{false};
        bool m_isUpdate{false};
    };
}