#include <opencv2/opencv.hpp>
#include <vector>

namespace va_util::Framecomposer_C
{
    template<uint8_t N>
    class FrameComposer
    {
    public:
        FrameComposer() = default;
        static bool composeTo(const std::vector<cv::Mat> in, cv::Mat& out)
        {
            if(in.empty()) return false;

            cv::Mat refData = in[0];
            int cellWidth  = refData.cols;
            int cellHeight = refData.rows;

            if(out.empty() || out.cols != cellWidth || out.rows != cellHeight)
                out = cv::Mat::zeros(cellHeight * N, cellWidth * N, CV_8UC3);
            else
                out.setTo(cv::Scalar::all(0));

            size_t frameNum = N*N < in.size()? N*N : in.size();
            for(size_t idx=0; idx<in.size(); ++idx)
            {
                size_t row_idx = idx / N;
                size_t col_idx = idx % N;
                in[idx].copyTo(out(cv::Rect(col_idx * cellWidth, row_idx * cellHeight, cellWidth, cellHeight)));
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