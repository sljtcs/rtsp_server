#pragma once
#include <opencv2/opencv.hpp>
extern "C" void convertBGRtoNV12_GPU(const cv::cuda::GpuMat& gpuBGR, uint8_t* dY, uint8_t* dUV, int W, int H, int yStride, int uvStride);