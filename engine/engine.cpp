#include "engine.h"
#include <algorithm>
#include <vector>
using namespace cv;

namespace otpcb {

static inline cv::Mat bgr_to_lab_a(const cv::Mat& bgr){
    cv::Mat lab; cv::cvtColor(bgr, lab, cv::COLOR_BGR2Lab);
    std::vector<cv::Mat> ch; cv::split(lab, ch); // L,a,b
    return ch[1];
}

cv::Mat simple_segment(const cv::Mat& bgr, const cv::Mat& seedMask, const Params& p){
    CV_Assert(!bgr.empty() && bgr.channels()==3);
    CV_Assert(seedMask.empty() || (seedMask.size()==bgr.size() && seedMask.type()==CV_8UC1));

    cv::Mat blur, a; medianBlur(bgr, blur, 3); a = bgr_to_lab_a(blur);
    cv::Mat an; normalize(a, an, 0, 255, NORM_MINMAX);

    cv::Mat mask;
    if (!seedMask.empty()){
        cv::Mat fg; inRange(seedMask, 2, 2, fg);
        if (countNonZero(fg)>0){
            cv::Scalar meanFG, stdFG; meanStdDev(an, meanFG, stdFG, fg);
            double thr = std::clamp(meanFG[0] - 0.5*p.labTolerance, 0.0, 255.0);
            threshold(an, mask, thr, 255, THRESH_BINARY);
        } else threshold(an, mask, 0, 255, THRESH_BINARY|THRESH_OTSU);
        cv::Mat bg; inRange(seedMask, 1, 1, bg); mask.setTo(0, bg);
    } else threshold(an, mask, 0, 255, THRESH_BINARY|THRESH_OTSU);

    int k = std::max(1, p.minWidthPx);
    cv::Mat kernel = getStructuringElement(MORPH_ELLIPSE, cv::Size(2*k+1,2*k+1));
    morphologyEx(mask, mask, MORPH_CLOSE, kernel);

    int minArea = std::max(4, k*k/2);
    std::vector<std::vector<cv::Point>> cc; findContours(mask, cc, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);
    for (auto& c : cc) if (contourArea(c)<minArea) drawContours(mask, std::vector<std::vector<cv::Point>>{c}, -1, Scalar(0), FILLED);

    return mask;
}

}
