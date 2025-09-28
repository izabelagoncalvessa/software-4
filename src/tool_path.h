#pragma once
#include <QObject>
#include <QVector>
#include <QPoint>
#include <QImage>
#include <QPainter>
class PathTool {
public:
    void clear(){ pts.clear(); }
    void add(const QPoint& p){ pts.push_back(p); }
    bool empty() const { return pts.isEmpty(); }
    QImage overlay(const QSize& s) const{
        QImage ov(s, QImage::Format_ARGB32_Premultiplied); ov.fill(Qt::transparent);
        if(pts.size()<2) return ov;
        QPainter p(&ov); p.setRenderHint(QPainter::Antialiasing,true);
        QPen pen(QColor(255,255,0,200), 2); p.setPen(pen);
        for(int i=1;i<pts.size();++i) p.drawLine(pts[i-1], pts[i]);
        return ov;
    }
    QVector<QPoint> pts;
};
