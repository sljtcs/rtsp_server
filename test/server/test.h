#pragma once
#include "rely.h"

#include "adaptor.h"
#include "data_source.h"
#include "util/time_util/convert.hpp"

namespace test
{
    int testServer()
    {
        RTSP_Adaptor RTSPAdaptor;
        RTSP_Adaptor::Param param;{
            param.frameNum  = 3;
            param.width     = sg_camParam.width;
            param.height    = sg_camParam.height;
            param.frameRate = sg_camParam.frameRate; 
            param.port      = 8554;
            param.path      = "live";
        }
        RTSPAdaptor.init(param);
        RTSPAdaptor.start();

        {
            RTSP_Adaptor::State state;
            RTSPAdaptor.getState(state);
            LOG("server: ", state.numServer);
            for(const std::string& url : state.URL)
                LOG("listen on: ", url);
        }

        cv::Mat data;
        cv::cuda::GpuMat gpuData;
        std::vector<cv::Mat> frameMocap;
        cv::Mat frameAnnotate;
        std::chrono::time_point<std::chrono::steady_clock> timeStamp;
        size_t frameCount{0};

        // 动捕循环
        while(true)
        {
            if(GetAsyncKeyState('W') & 0x8000){break;}

            // 动捕更新数据
            if(sg_readData(frameMocap, frameAnnotate, timeStamp))
            {
                double time_sec = time_util::ChronoToSecond(timeStamp);
                time_sec = 0.0f;
                // LOG("time: ", time_sec);
                // DEBUG_FRAME_RATE(UPDATE, 3000);
                RTSPAdaptor.updateData(frameMocap, frameAnnotate, frameCount, time_sec);
            }
        }
        RTSPAdaptor.stop();
        return 0;
    }

    void test()
    {
        sg_initCam();
        testServer();
    }
}