#pragma once
#include <QImage>
#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>
namespace OpenTwin {
    inline cv::Mat qimage_to_mat(const QImage &img) {
        if (img.isNull()) return {};
        switch (img.format()) {
            case QImage::Format_RGBA8888_Premultiplied:
            case QImage::Format_RGBA8888:
            case QImage::Format_RGB32: {
                cv::Mat view(img.height(), img.width(), CV_8UC4, (void*)img.constBits(), img.bytesPerLine());
                return view.clone();
            }
            case QImage::Format_RGB888: {
                cv::Mat view(img.height(), img.width(), CV_8UC3, (void*)img.constBits(), img.bytesPerLine());
                cv::Mat bgr;
                cv::cvtColor(view, bgr, cv::COLOR_RGB2BGR);
                return bgr;
            }
            case QImage::Format_Grayscale8: {
                cv::Mat view(img.height(), img.width(), CV_8UC1, (void*)img.constBits(), img.bytesPerLine());
                return view.clone();
            }
            default:
                QImage conv = img.convertToFormat(QImage::Format_RGBA8888);
                cv::Mat view(conv.height(), conv.width(), CV_8UC4, (void*)conv.constBits(), conv.bytesPerLine());
                return view.clone();
        }
    }
    inline QImage mat_to_qimage(const cv::Mat &mat) {
        if (mat.empty()) return {};
        switch (mat.type()) {
            case CV_8UC4:
                return QImage(mat.data, mat.cols, mat.rows, (int)mat.step, QImage::Format_RGBA8888).copy();
            case CV_8UC3:
                return QImage(mat.data, mat.cols, mat.rows, (int)mat.step, QImage::Format_BGR888).rgbSwapped();
            case CV_8UC1:
                return QImage(mat.data, mat.cols, mat.rows, (int)mat.step, QImage::Format_Grayscale8).copy();
            default: {
                cv::Mat temp;
                mat.convertTo(temp, CV_8UC1);
                return QImage(temp.data, temp.cols, temp.rows, (int)temp.step, QImage::Format_Grayscale8).copy();
            }
        }
    }
}
