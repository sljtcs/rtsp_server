#include <opencv2/opencv.hpp>
#include <vector>

namespace va_util::Framecomposer_G
{
    template<uint8_t N>
    class FrameComposer
    {
    public:
        static bool composeTo(const std::vector<cv::cuda::GpuMat>& in, cv::cuda::GpuMat& out)
        {
            if(in.empty()) return false;
            int cellWidth  = in[0].cols;
            int cellHeight = in[0].rows;

            if(out.empty() || out.cols != cellWidth || out.rows != cellHeight)
                out = cv::cuda::GpuMat(cellHeight * N, cellWidth * N, in[0].type());
            else
                out.setTo(cv::Scalar::all(0));

            size_t numFrame = std::min<size_t>(N*N, in.size());
            for(size_t idx=0; idx<numFrame; ++idx)
            {
                size_t row_idx = idx / N;
                size_t col_idx = idx % N;

                cv::cuda::GpuMat roi = out(cv::Rect(col_idx * cellWidth, row_idx * cellHeight, cellWidth, cellHeight));
                in[idx].copyTo(roi);
            }
            return true;
        }

        static bool compose(const std::vector<cv::cuda::GpuMat>& in, std::vector<cv::cuda::GpuMat>& outs)
        {
            if(in.empty()) return false;
            size_t numFrame = in.size();
            size_t numOut = (numFrame + N*N - 1) / (N*N);
            outs.clear(); outs.reserve(numOut);

            int cellWidth  = in[0].cols;
            int cellHeight = in[0].rows;

            for(size_t idx=0; idx<numFrame; idx+=(N*N))
            {
                cv::cuda::GpuMat out = cv::cuda::GpuMat(cellHeight * N, cellWidth * N, in[0].type());
                for(size_t sub_idx=0; sub_idx<(N*N); ++sub_idx)
                {
                    size_t row_idx = sub_idx / N;
                    size_t col_idx = sub_idx % N;
                    cv::cuda::GpuMat roi = out(cv::Rect(col_idx * cellWidth, row_idx * cellHeight, cellWidth, cellHeight));
                    in[idx+sub_idx].copyTo(roi);
                }
                outs.push_back(out);
            }
            return true;
        }

        static bool parse(const cv::Mat& in, std::vector<cv::Mat>& out)
        {
            if(in.empty()) return false;
            out.clear();
            int cellWidth  = in.cols / N;
            int cellHeight = in.rows / N;

            for(size_t row_idx=0; row_idx<N; ++row_idx)
            {
                for(size_t col_idx=0; col_idx<N; ++col_idx)
                {
                    cv::Mat cell = in(cv::Rect(col_idx * cellWidth, row_idx * cellHeight, cellWidth, cellHeight)).clone();
                    out.push_back(cell);
                }
            }
            return true;
        }
    };
}