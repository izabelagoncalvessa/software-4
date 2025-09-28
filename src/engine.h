#pragma once
#include <opencv2/core.hpp>
#include <functional>
namespace OpenTwin {
struct EngineParams { int min_trace_width_px = 2; };
cv::Mat segment_traces(const cv::Mat& bgrInput, const cv::Mat& seedMask8u,
                       const EngineParams& p,
                       std::function<void(int)> progress=nullptr);
}
