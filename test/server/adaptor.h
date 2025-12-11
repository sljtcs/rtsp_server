#pragma once
#include "src/server_rtsp/rtsp_server.h"
#include "util/va_util/filter/compose/frameComposer_G.hpp"

namespace test
{
    class RTSP_Adaptor
    {
    public:
        static const size_t N{2};
    public:
        struct Param
        {
            size_t frameNum;
            size_t width, height;
            size_t frameRate;
            size_t port;
            std::string path;
        };
    public:
        void init(const Param& param);
        void start();
        void stop();
        void updateData(const std::vector<cv::Mat>& mocapFrame, const cv::Mat& annotateFrame, size_t frame_idx, double time_sec);
        struct State
        {
            size_t numServer;
            std::vector<std::string> URL;
        };
        void getState(State& state);
    private:
        Param m_param;
        size_t m_numServer;
        cv::cuda::GpuMat m_data;
        std::vector<RTSP::RTSP_Server*> m_server;
    };
    
    void RTSP_Adaptor::init(const Param& param)
    {
        m_param = param;
        m_numServer = (m_param.frameNum + N*N -1)/ (N*N);
        RTSP::RTSP_Server::Param t_param;{
            t_param.width     = m_param.width*N;
            t_param.height    = m_param.height*N;
            t_param.frameRate = m_param.frameRate; 
            t_param.port      = m_param.port;
            t_param.path      = m_param.path;
        }

        m_server.resize(m_numServer);
        for(size_t idx=0; idx<m_numServer; ++idx)
        {
            m_server[idx] = new RTSP::RTSP_Server();
            RTSP::RTSP_Server::Param temp_param = t_param;
            temp_param.port += idx;
            m_server[idx]->init(temp_param);
        }
    }
    
    void RTSP_Adaptor::start()
    {
        for(size_t idx=0; idx<m_numServer; ++idx)
            m_server[idx]->start();
    }

    void RTSP_Adaptor::stop()
    {
        for(size_t idx=0; idx<m_numServer; ++idx)
            m_server[idx]->stop();
    }

    void RTSP_Adaptor::getState(State& state)
    {
        state.numServer = m_numServer;
        state.URL.clear(); state.URL.reserve(m_numServer);
        for(size_t idx=0; idx<m_numServer; ++idx)
            state.URL.push_back(m_server[idx]->url);
    }

    void RTSP_Adaptor::updateData(const std::vector<cv::Mat>& mocapFrame, const cv::Mat& annotateFrame,
        size_t frame_idx,
        double time_sec
    )
    {
        // 上传至GPU
        std::vector<cv::cuda::GpuMat> frameList;
        std::vector<cv::cuda::GpuMat> outList;
        frameList.reserve(mocapFrame.size()+1);
        for(size_t idx=0; idx<mocapFrame.size(); ++idx)
        {
            cv::cuda::GpuMat gpuImg;
            gpuImg.upload(mocapFrame[idx]);
            frameList.push_back(gpuImg);
        }

        // 上传至GPU
        {
            cv::cuda::GpuMat gpuImg;
            gpuImg.upload(annotateFrame);
            frameList.push_back(gpuImg);
        }

        // 合成图像
        va_util::Framecomposer_G::FrameComposer<N>::compose(frameList, outList);

        /*
        // 预览图像
        {
            cv::Mat cvData;
            outList[0].download(cvData);
            cv::namedWindow("RTSP Stream", cv::WINDOW_NORMAL);
            cv::resizeWindow("RTSP Stream", 1280, 720);
            cv::imshow("RTSP Stream", cvData);
            if(cv::waitKey(1) == 27) return;
        }
        */

        RTSP::RTSP_Server::Payload payload;
        payload.frame_idx = frame_idx;
        payload.timeStamp = time_sec;

        size_t numSource = std::min<size_t>(outList.size(), m_numServer);
        for(size_t idx=0; idx<numSource; ++idx)
            m_server[idx]->updateData(outList[idx], payload);
    }
}