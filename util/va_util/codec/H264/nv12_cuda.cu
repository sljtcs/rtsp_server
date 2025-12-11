#include "nv12_cuda.h"
#include <cuda_runtime.h>
#include <opencv2/core/cuda.hpp>

/**
 * NV12格式
 * Y plane     width*height bytes (Y0 Y1 Y2)
 * UV plane    width*height/2 bytes (UV交错 U0 V0 U1 V1 U2 V2)
 * [Y0 Y1 Y2 ...][U0 V0 U1 V1 U2 V2 ...]
 */

/**
 * @brief BGR转换至NV12
 * @param bgr_step  每行的字节跨度(通常:width*3)
 * @param y_step    每行Y分量步长(通常:width*3)
 * @param uv_step   每行UV平面步长(通常:width)
 * @param dY        NV12的Y平面指针
 * @param dUV       NV12的UV平面指针
 * 
 */
__global__ void bgr2yuv420p_kernel(
    const uint8_t* bgr, int bgr_step,
    uint8_t* dY, int y_step,
    uint8_t* dUV, int uv_step,
    int width, int height)
{
    // GPU内建线程的上下文变量
    // blockIdx     当前block在grid中的索引
    // threadIdx    当前thread在当前block中的索引
    // blockDim     每个block包含多少个thread
    // gridDim      每个grid包含多少个block(系统提供)
    int x = blockIdx.x * blockDim.x + threadIdx.x;
    int y = blockIdx.y * blockDim.y + threadIdx.y;

    if(x >= width || y >= height) return;

    const uint8_t* pix = bgr + y * bgr_step + x * 3;
    uint8_t B = pix[0];
    uint8_t G = pix[1];
    uint8_t R = pix[2];

    // BT.601
    uint8_t Y = static_cast<uint8_t>(( 0.299*R + 0.587*G + 0.114*B));
    dY[y * y_step + x] = Y;

    // UV subsample 2x2
    // if (!((x | y) & 1)) CUDA自动优化
    if ((x % 2 == 0) && (y % 2 == 0))
    {
        uint8_t U = static_cast<uint8_t>((-0.169*R -0.331*G +0.5*B +128));
        uint8_t V = static_cast<uint8_t>(( 0.5*R -0.419*G -0.081*B +128));
        int uv_x = x;
        int uv_y = y / 2;
        dUV[uv_y * uv_step + uv_x]     = U;
        dUV[uv_y * uv_step + uv_x + 1] = V;
    }
}

void convertBGRtoNV12_GPU(
    const cv::cuda::GpuMat& gpuBGR,
    uint8_t* dY, uint8_t* dUV,
    int width, int height,
    int yStride, int uvStride)
{
    // 线程块 16*16=256 个线程
    dim3 block(16,16);
    // 计算覆盖图像的网格所需线程块数 (640+16-1)/16=40, (480+16-1)/16=30, 40*30=1200 个线程块
    dim3 grid((width + block.x - 1)/block.x, (height + block.y - 1)/block.y);

    // func<<<grid, block>>>(args) kernel启动语法
    bgr2yuv420p_kernel<<<grid, block>>>(
        gpuBGR.ptr<uint8_t>(), (int)gpuBGR.step,
        dY, yStride,
        dUV, uvStride,
        width, height
    );

    // 等待GPU调用完成
    cudaDeviceSynchronize();
}