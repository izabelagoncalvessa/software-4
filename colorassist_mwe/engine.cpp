#include "engine.h"
#include <vector>

namespace OpenTwin {
cv::Mat segment_traces(const cv::Mat& bgr_image, const cv::Mat& seed_mask, const EngineParams& params, std::function<void(int)> progress) {
    if (bgr_image.empty()) return {};
    progress(5);
    cv::Mat lab_image;
    cv::cvtColor(bgr_image, lab_image, cv::COLOR_BGR2Lab);
    std::vector<cv::Mat> lab_channels;
    cv::split(lab_image, lab_channels);
    cv::Mat channel_a = lab_channels[1];
    progress(15);
    cv::Mat normalized_a;
    cv::normalize(channel_a, normalized_a, 0, 255, cv::NORM_MINMAX);
    progress(25);
    cv::Mat final_mask;
    cv::Mat fg_seeds;
    cv::inRange(seed_mask, 2, 2, fg_seeds);
    if (cv::countNonZero(fg_seeds) > 10) {
        cv::Scalar mean, stddev;
        cv::meanStdDev(normalized_a, mean, stddev, fg_seeds);
        double threshold_value = mean[0] - 0.75 * stddev[0];
        cv::threshold(normalized_a, final_mask, threshold_value, 255, cv::THRESH_BINARY);
    } else {
        cv::threshold(normalized_a, final_mask, 0, 255, cv::THRESH_BINARY | cv::THRESH_OTSU);
    }
    progress(50);
    cv::Mat bg_seeds;
    cv::inRange(seed_mask, 1, 1, bg_seeds);
    final_mask.setTo(0, bg_seeds);
    progress(60);
    int k_size = std::max(1, params.min_trace_width_px);
    cv::Mat kernel = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(k_size, k_size));
    cv::morphologyEx(final_mask, final_mask, cv::MORPH_CLOSE, kernel);
    progress(80);
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(final_mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
    int min_area = std::max(4, k_size * k_size);
    for (const auto& contour : contours) {
        if (cv::contourArea(contour) < min_area) {
            cv::drawContours(final_mask, {contour}, -1, cv::Scalar(0), cv::FILLED);
        }
    }
    progress(100);
    return final_mask;
}
} // namespace OpenTwin
