#pragma once
#include <QImage>
#include <opencv2/core.hpp>
namespace OpenTwin {
inline cv::Mat qimage_to_mat(const QImage &img) {
    QImage in = img.convertToFormat(QImage::Format_RGB888);
    return cv::Mat(in.height(), in.width(), CV_8UC3,
                   const_cast<uchar*>(in.bits()), in.bytesPerLine()).clone();
}
inline QImage mat_to_qimage(const cv::Mat &m) {
    cv::Mat rgb;
    if      (m.type()==CV_8UC1) cv::cvtColor(m, rgb, cv::COLOR_GRAY2RGB);
    else if (m.type()==CV_8UC3) cv::cvtColor(m, rgb, cv::COLOR_BGR2RGB);
    else if (m.type()==CV_8UC4) cv::cvtColor(m, rgb, cv::COLOR_BGRA2RGBA);
    else return {};
    return QImage(rgb.data, rgb.cols, rgb.rows, rgb.step, QImage::Format_RGB888).copy();
}
}
