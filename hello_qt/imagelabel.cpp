#include "imagelabel.h"
#include <QImage>
#include <QResizeEvent>
#include <QPixmap>
#include <algorithm>

ImageLabel::ImageLabel(QWidget* parent) : QLabel(parent) {
    setMouseTracking(true);
    setAlignment(Qt::AlignCenter);
}

void ImageLabel::setOriginalPixmap(const QPixmap& pixmap) {
    originalPixmap = pixmap;
    zoomFactor = 1.0;
    refreshScaled();
}

QPixmap ImageLabel::getOriginalPixmap() const {
    return originalPixmap;
}

void ImageLabel::setZoom(double z) {
    if (originalPixmap.isNull()) return;
    zoomFactor = std::max(0.05, z);
    refreshScaled();
}

void ImageLabel::resizeEvent(QResizeEvent *event) {
    QLabel::resizeEvent(event);
    // não faz fit automático; quem controla é o MainWindow
}

void ImageLabel::refreshScaled() {
    if (!originalPixmap.isNull()) {
        // Escala pelo zoomFactor; ScrollArea cuida das barras
        const QSize target = (originalPixmap.size() * zoomFactor);
        setPixmap(originalPixmap.scaled(target, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        // Ajusta o tamanho do label para o tamanho do pixmap escalado
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        QPixmap p = this->pixmap(Qt::ReturnByValue);
        setMinimumSize(p.size());
#else
        if (const QPixmap* p = this->pixmap()) setMinimumSize(p->size());
#endif
    } else {
        clear();
        setMinimumSize(QSize(0,0));
    }
}

// Converte coordenada do mouse (no label) -> pixel no original
QPoint ImageLabel::getPixelCoordinate(const QPoint& widgetPos) const {
    if (originalPixmap.isNull())
        return QPoint(-1, -1);

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    QPixmap scaled = this->pixmap(Qt::ReturnByValue);
    if (scaled.isNull())
        return QPoint(-1, -1);
    const QSize imgSize = scaled.size();
#else
    const QPixmap* scaledPtr = this->pixmap();
    if (!scaledPtr || scaledPtr->isNull())
        return QPoint(-1, -1);
    const QPixmap& scaled = *scaledPtr;
    const QSize imgSize = scaled.size();
#endif

    const QSize labSize = size();
    const int xoff = (labSize.width()  - imgSize.width())  / 2;
    const int yoff = (labSize.height() - imgSize.height()) / 2;

    QPoint p = widgetPos - QPoint(xoff, yoff);
    if (p.x() < 0 || p.y() < 0 || p.x() >= imgSize.width() || p.y() >= imgSize.height())
        return QPoint(-1, -1);

    const double scaleX = double(originalPixmap.width())  / double(imgSize.width());
    const double scaleY = double(originalPixmap.height()) / double(imgSize.height());
    const int x = int(p.x() * scaleX);
    const int y = int(p.y() * scaleY);
    if (x >= 0 && x < originalPixmap.width() && y >= 0 && y < originalPixmap.height())
        return QPoint(x, y);
    return QPoint(-1, -1);
}

void ImageLabel::mousePressEvent(QMouseEvent *event) {
    if (!originalPixmap.isNull()) {
        const QPoint pixelPos = getPixelCoordinate(event->pos());
        if (pixelPos.x() != -1) {
            const QColor color = originalPixmap.toImage().pixelColor(pixelPos);
            emit mousePressed(pixelPos, color);
        }
    }
    QLabel::mousePressEvent(event);
}

void ImageLabel::mouseMoveEvent(QMouseEvent *event) {
    if (!originalPixmap.isNull()) {
        const QPoint pixelPos = getPixelCoordinate(event->pos());
        if (pixelPos.x() != -1) {
            const QColor color = originalPixmap.toImage().pixelColor(pixelPos);
            emit mouseMoved(pixelPos, color);
        }
    }
    QLabel::mouseMoveEvent(event);
}
