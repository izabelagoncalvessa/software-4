#pragma once
#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>

namespace otpcb {
struct Params { double labTolerance = 12.0; int minWidthPx = 1; };
cv::Mat simple_segment(const cv::Mat& bgr, const cv::Mat& seedMask, const Params& p);
}
