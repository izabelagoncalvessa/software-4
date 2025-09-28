#pragma once
#include <QLabel>
#include <QWheelEvent>
class ImageLabel : public QLabel {
    Q_OBJECT
public:
    explicit ImageLabel(QWidget* parent=nullptr): QLabel(parent){ setBackgroundRole(QPalette::Base); setScaledContents(false); setMouseTracking(true);}
    void setPixmap(const QPixmap &pm){ m_pix = pm; QLabel::setPixmap(pm); }
    QPixmap pixmapSafe() const { return m_pix; }
signals:
    void hoveredPixel(int x,int y,QColor c);
    void pressedAt(QPoint imagePos, Qt::MouseButton button);
    void movedAt(QPoint imagePos, Qt::MouseButtons buttons);
protected:
    void mouseMoveEvent(QMouseEvent* e) override {
        if (m_pix.isNull()) { emit hoveredPixel(-1,-1,{}); return; }
        QPoint p = e->pos(); if(!contentsRect().contains(p)){ emit hoveredPixel(-1,-1,{}); return; }
        auto img = m_pix.toImage();
        if (p.x()>=0 && p.y()>=0 && p.x()<img.width() && p.y()<img.height())
            emit hoveredPixel(p.x(), p.y(), img.pixelColor(p));
        emit movedAt(QPoint(p.x(),p.y()), e->buttons());
        QLabel::mouseMoveEvent(e);
    }
    void mousePressEvent(QMouseEvent* e) override {
        emit pressedAt(QPoint(e->pos().x(), e->pos().y()), e->button());
        QLabel::mousePressEvent(e);
    }
private:
    QPixmap m_pix;
};
