#pragma once
#include <QImage>
#include <QString>
#include <QVariant>
#include <QVector>
#include <functional>

namespace qgegl {
void init();
void shutdown();

QImage applyGraph(const QImage& src,
                  const std::function<void(void*,void*,void*)>& build);

QImage gaussianBlur(const QImage& src, double sigmaX, double sigmaY);
QImage unsharpMask(const QImage& src, double stdDev, double scale, double threshold);

QImage applyOp(const QImage& src,
               const QString& opName,
               const QVector<std::pair<QString, QVariant>>& params,
               const QString& op2Name = QString(),
               const QVector<std::pair<QString, QVariant>>& params2 = {});
}
