#pragma once
#include <QLabel>
#include <QMouseEvent>
#include <QPoint>
#include <QColor>
#include <QPixmap>
#include "imagelabel.h"
// Toda a implementação já está no header.


class ImageLabel : public QLabel {
    Q_OBJECT
public:
    explicit ImageLabel(QWidget* parent = nullptr) : QLabel(parent) {
        setMouseTracking(true);
        setScaledContents(true);
    }

signals:
    void hoveredPixel(int x, int y, QColor color);
    void mousePressed(const QPoint& pos, Qt::MouseButtons buttons);
    void mouseMoved(const QPoint& pos, Qt::MouseButtons buttons);

protected:
    void mousePressEvent(QMouseEvent* event) override {
        const QPoint p = remapPos(event->pos());
        emit mousePressed(p, event->buttons());
    }

    void mouseMoveEvent(QMouseEvent* event) override {
        const QPoint p = remapPos(event->pos());
        emit mouseMoved(p, event->buttons());

#if QT_VERSION >= QT_VERSION_CHECK(6,0,0)
        QPixmap pm = this->pixmap(Qt::ReturnByValue);
#else
        QPixmap pm = this->pixmap() ? *this->pixmap() : QPixmap();
#endif
        if (!pm.isNull() && pm.rect().contains(p)) {
            emit hoveredPixel(p.x(), p.y(), pm.toImage().pixelColor(p));
        } else {
            emit hoveredPixel(-1, -1, QColor());
        }
    }

private:
    QPoint remapPos(const QPoint& widgetPos) const {
#if QT_VERSION >= QT_VERSION_CHECK(6,0,0)
        QPixmap pm = this->pixmap(Qt::ReturnByValue);
#else
        QPixmap pm = this->pixmap() ? *this->pixmap() : QPixmap();
#endif
        if (pm.isNull() || width() == 0 || height() == 0) return widgetPos;

        const qreal sx = pm.devicePixelRatioF() * pm.width()  / qreal(width());
        const qreal sy = pm.devicePixelRatioF() * pm.height() / qreal(height());
        return QPoint(qRound(widgetPos.x() * sx), qRound(widgetPos.y() * sy));
    }
};
