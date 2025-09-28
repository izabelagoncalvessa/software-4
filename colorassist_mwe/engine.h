#pragma once
#include <opencv2/opencv.hpp>
#include <functional>

namespace OpenTwin {
    struct EngineParams {
        double lab_tolerance = 15.0;
        int min_trace_width_px = 2;
    };
    cv::Mat segment_traces(const cv::Mat& bgr_image, const cv::Mat& seed_mask, const EngineParams& params, std::function<void(int)> progress);
}
