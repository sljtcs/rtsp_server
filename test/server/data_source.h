#pragma once
#include "util/cam_util/fakeCam.hpp"
#include "util/debug/log.hpp"
#include "util/debug/time.hpp"

namespace test
{
    cam_util::FakeCam sg_fakeCam;
    cam_util::FakeCam::Param sg_param{
        .source     = "./video/test.avi",
        .camCount   = 7,
        .frameRate  = 30
    };
    cam_util::FakeCam::CamParam sg_camParam;

    // 寄存器
    std::mutex sg_mutex;
    bool sg_isUpdate{false};
    std::vector<cv::Mat> sg_frameData;
    std::chrono::time_point<std::chrono::steady_clock> sg_timeStamp;
}

namespace test
{
    // 模拟ydmocap调用端
    static bool sg_readData(std::vector<cv::Mat>& frameMocap, cv::Mat& frameAnnotate, std::chrono::time_point<std::chrono::steady_clock>& timeStamp)
    {
        std::lock_guard<std::mutex> lock(sg_mutex);
        if(!sg_isUpdate || sg_frameData.empty()) return false;
        sg_isUpdate = false;

        // 相机图像
        frameMocap = sg_frameData;
        // 标注图像
        cv::Mat annotateData = frameMocap[0].clone();
        cv::putText(
            annotateData,
            "annotate",
            cv::Point(150, 200),
            cv::FONT_HERSHEY_SIMPLEX,
            1.5,
            cv::Scalar(255, 0, 0),
            3,
            cv::LINE_AA
        );
        frameAnnotate = annotateData;
        // 时间戳
        timeStamp = sg_timeStamp;
        return true;
    }

    static void sg_initCam()
    {
        sg_fakeCam.setParam(sg_param);
        sg_fakeCam.setCallback([](std::vector<cam_util::FrameData>& frameDatas){
            std::lock_guard<std::mutex> lock(sg_mutex);
            if(frameDatas.empty()) return;
            // DEBUG_FRAME_RATE(CALLBACK, 3000);
            sg_frameData.clear();
            sg_frameData.reserve(frameDatas.size());
            for(const auto& frameData : frameDatas)
                sg_frameData.push_back(frameData.data);

            sg_timeStamp = frameDatas[0].timeStamp;
            sg_isUpdate = true;
        });

        sg_fakeCam.start();
        sg_fakeCam.getCamParam(sg_camParam);
    }
}