#pragma once
#include "rtsp_server.h"
#include "util/data_util/serial.hpp"
#include "util/debug/log.hpp"
#include "util/debug/time.hpp"
#include <ydproto/videoStream.hpp>

// 数据源逻辑
namespace RTSP
{
    class H264FrameSource : public FramedSource
    {
    public:
        static const size_t BUFFER_SIZE{204800};
    public:
        static H264FrameSource* createNew(UsageEnvironment& env, FetchDataCallback cb)
        {
            return new H264FrameSource(env, cb);
        }
    protected:
        H264FrameSource(UsageEnvironment& env, FetchDataCallback cb)
        : FramedSource(env), m_fetchDataCB(cb)
        {
            m_data.buffer.reserve(1*1024*1024);
        }
        virtual ~H264FrameSource()
        {
            if(m_delayedTaskToken)
            {
                envir().taskScheduler().unscheduleDelayedTask(m_delayedTaskToken);
                m_delayedTaskToken = nullptr;
            }
        }
    private:
        /**
         * @brief 处理数据帧
         * @details 主动拉取数据帧 并且设置成员变量
         * -fFrameSize
         * -fNumTruncatedBytes
         * -fPresentationTime
         */
        virtual void doGetNextFrame() override;

        /**
         * @brief 停止悬空任务
         * @details 调度器依旧持有pending任务
         * - 若不注销pending任务 FrameSource析构完则会访问空指针
         */
        virtual void doStopGettingFrames() override;

        /**
         * @brief 调度函数
         */
        static void afterGettingDummy(void* clientData)
        {
            FramedSource* source = (FramedSource*)clientData;
            source->doGetNextFrame();
        }
    private:
        TaskToken m_delayedTaskToken{nullptr};
        EncodeData m_data;
        struct timeval m_last_tv;
        FetchDataCallback m_fetchDataCB;
    };
}

namespace RTSP
{
    void H264FrameSource::doStopGettingFrames()
    {
        if(m_delayedTaskToken)
        {
            envir().taskScheduler().unscheduleDelayedTask(m_delayedTaskToken);
            m_delayedTaskToken = nullptr;
        }
        FramedSource::doStopGettingFrames();
    }

    void H264FrameSource::doGetNextFrame()
    {
        size_t left = m_data.buffer.size() - m_data.offset;
        if(left)
        {
            size_t sendSize = left>fMaxSize? fMaxSize : left;
            memcpy(fTo, m_data.buffer.data()+m_data.offset, sendSize);
            m_data.offset += sendSize;

            fFrameSize = sendSize;
            fNumTruncatedBytes = m_data.buffer.size() - m_data.offset;
            fPresentationTime = m_last_tv;

            afterGetting(this);
            return;
        }

        if(!m_fetchDataCB(m_data))
        {
            // 保留token 用于析构取消
            m_delayedTaskToken = envir().taskScheduler().scheduleDelayedTask(1000/30, (TaskFunc*)afterGettingDummy, this);
            return;
        }

        DEBUG_FRAME_RATE(SEND, 3000);

        // 填充数据
        {
            // 重置缓冲区
            m_data.offset = 0;

            // 计算提交参数
            size_t totalSize = m_data.buffer.size();
            size_t sendSize = totalSize<fMaxSize? totalSize:fMaxSize;
            size_t storeSize = totalSize-sendSize;
            // 更新提交参数
            fFrameSize = sendSize;
            fNumTruncatedBytes = storeSize;
            /* fPresentationTime =*/gettimeofday(&fPresentationTime, NULL);
            m_last_tv = fPresentationTime;

            // 填充数据
            memcpy(fTo, m_data.buffer.data(), sendSize);
            m_data.offset += sendSize;
            afterGetting(this);
            return;
        }
    }
}



// 会话逻辑
namespace RTSP
{
    class H264LiveServerMediaSubsession : public OnDemandServerMediaSubsession
    {
    public:
        /**
         * @param reuseFirstSource
         * -true: 客户端共享唯一FrameSource(单播共享流)
         * -false: 客户端连接成功创建独立FrameSource(独立流)
         */
        static H264LiveServerMediaSubsession* createNew(UsageEnvironment& env, FramedSource* source, FetchDataCallback cb, Boolean reuseFirstSource)
        {
            return new H264LiveServerMediaSubsession(env, source, cb, reuseFirstSource);
        }

    protected:
        H264LiveServerMediaSubsession(UsageEnvironment& env, FramedSource* source, FetchDataCallback cb, Boolean reuseFirstSource)
        : OnDemandServerMediaSubsession(env, reuseFirstSource), fSource(source), m_fetchDataCB(cb){}

        virtual RTPSink* createNewRTPSink(Groupsock* rtpGroupsock, unsigned char rtpPayloadTypeIfDynamic, FramedSource* /*inputSource*/) override
        {
            return H264VideoRTPSink::createNew(envir(), rtpGroupsock, rtpPayloadTypeIfDynamic);
        }

        /**
         * @brief 创建新的媒体流源
         * @details 客户端建立连接时 该函数会被调用2次 使用clientSessionID区分
         * - OPTIONS        不调用
         * - DESCRIBE       调用1次 创建流源估算比特率 随后立即销毁 clientSessionID为0
         * - SETUP/PLAY     调用1次 
         */
        virtual FramedSource* createNewStreamSource(unsigned /*clientSessionID*/, unsigned& estBitrate) override
        {
            estBitrate = 6000;
            FramedSource* rawSource = H264FrameSource::createNew(envir(), m_fetchDataCB);
            // 包装为H264VideoStreamFramer 使Live555自动处理SPS/PPS
            return H264VideoStreamFramer::createNew(envir(), rawSource);
        }
    private:
        FramedSource* fSource;
        FetchDataCallback m_fetchDataCB;
    };
}



// 服务端逻辑
namespace RTSP
{
    RTSP_Server:: RTSP_Server()
    {}

    RTSP_Server:: ~RTSP_Server()
    {
        stop();
    }

    void RTSP_Server::init(Param& param)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_param = param;

        // 初始化live
        {
            OutPacketBuffer::maxSize = 4096000;
        }
        // 初始化编码器
        {
            CodecParam codecParam;
            codecParam.width        = m_param.width;
            codecParam.height       = m_param.height;
            codecParam.frameRate    = m_param.frameRate;
            m_encoder.init(codecParam);
        }
        m_isInit = true;
    }

    bool RTSP_Server::start()
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if(!m_isInit) return false;
        if(m_isOpen) return true;

        m_context.scheduler = BasicTaskScheduler::createNew();
        m_context.env = BasicUsageEnvironment::createNew(*m_context.scheduler);
        m_context.rtspServer = RTSPServer::createNew(*m_context.env, m_param.port);
        if(!m_context.rtspServer)
        {
            std::cerr << "RTSP_Server: create failed" << std::endl;
            return false;
        }

        m_context.sms = ServerMediaSession::createNew(*m_context.env, m_param.path.c_str(), "Live Stream", "H264 live stream", true);
        auto cb = std::bind(&RTSP_Server::m_fetchData, this, std::placeholders::_1);
        auto liveSubsession = H264LiveServerMediaSubsession::createNew(*m_context.env, nullptr, cb, true);
        m_context.sms->addSubsession(liveSubsession);
        m_context.rtspServer->addServerMediaSession(m_context.sms);

        // 获取推流地址
        url = m_context.rtspServer->rtspURL(m_context.sms);

        // 开启推流线程
        m_context.flag_stop = false;
        m_thread = std::thread(&RTSP_Server::m_serverLoop, this);

        m_isOpen = true;
        return true;
    }

    void RTSP_Server::stop()
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if(!m_isOpen) return;

        // 退出事件循环
        m_context.flag_stop = true;
        m_context.env->taskScheduler().triggerEvent(0);

        // 等待线程退出
        if(m_thread.joinable()) m_thread.join();

        // 释放资源
        {
            if(m_context.rtspServer){
                Medium::close(m_context.rtspServer);
                m_context.rtspServer = nullptr;
            }
            if(m_context.sms){
                Medium::close(m_context.sms);
                m_context.sms = nullptr;
            }
            if(m_context.env){
                m_context.env->reclaim();
                m_context.env = nullptr;
            }
            if(m_context.scheduler){
                delete m_context.scheduler;
                m_context.scheduler = nullptr;
            }
        }

        m_isOpen = false;
    }

    void RTSP_Server::updateData(FrameData& img, const Payload& payload)
    {
        std::lock_guard<std::mutex> lock(m_dataMutex);
        m_data      = img;
        m_payload   = payload;
        m_isUpdate  = true;
    }

    void RTSP_Server::m_serverLoop()
    {
        m_context.env->taskScheduler().doEventLoop(&m_context.flag_stop);
    }

    bool RTSP_Server::m_fetchData(EncodeData& out)
    {
        std::lock_guard<std::mutex> lock(m_dataMutex);
        if(!m_isUpdate) return false;
        m_isUpdate = false;

        ydproto::FrameMeta frameMeta;{
            frameMeta.idx = m_payload.frame_idx;
            frameMeta.timeSec = m_payload.timeStamp;
        }
        std::vector<uint8_t> payload = data_util::serialize<ydproto::FrameMeta>(frameMeta);

        if(!m_encoder.encode(m_data, out.buffer, payload)) return false;
        return true;
    }
}