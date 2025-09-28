#pragma once
#include <QObject>
#include <QDialog>
#include <QLabel>
#include <QPointF>
class MeasureDialog : public QDialog{
    Q_OBJECT
public:
    explicit MeasureDialog(QWidget* p=nullptr):QDialog(p){ setWindowTitle("Medidas"); 
        d=new QLabel(this); a=new QLabel(this); auto l=new QVBoxLayout(this); l->addWidget(d); l->addWidget(a); resize(240,90);}
    void setPoints(QPointF a0, QPointF a1){
        double dx=a1.x()-a0.x(), dy=a1.y()-a0.y();
        double dist = std::hypot(dx,dy);
        double ang = std::atan2(dy,dx)*180.0/M_PI; if(ang<0) ang+=360.0;
        d->setText(QString("Distância: %1 px").arg(dist,0,'f',1));
        a->setText(QString("Ângulo: %1°").arg(ang,0,'f',2));
        if(!isVisible()) show();
    }
private: QLabel *d,*a;
};
