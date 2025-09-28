#pragma once
#include <QLabel>
#include <QColor>
#include <QPixmap>
#include <QPoint>
#include <QMouseEvent>

class ImageLabel : public QLabel {
    Q_OBJECT
public:
    explicit ImageLabel(QWidget* parent = nullptr);
    void setOriginalPixmap(const QPixmap &pixmap);
    QPixmap getOriginalPixmap() const;

    // Zoom API
    void setZoom(double z);     // z > 0
    double zoom() const { return zoomFactor; }

signals:
    void mousePressed(const QPoint& pos, const QColor& color);
    void mouseMoved(const QPoint& pos, const QColor& color);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    QPoint getPixelCoordinate(const QPoint& widgetPos) const;
    void refreshScaled();

    QPixmap originalPixmap;
    double  zoomFactor = 1.0;  // 1.0 = tamanho original
};
