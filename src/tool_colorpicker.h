#pragma once
#include <QObject>
#include <QDialog>
#include <QLabel>
class ColorPickerDialog : public QDialog{
    Q_OBJECT
public:
    explicit ColorPickerDialog(QWidget* parent=nullptr):QDialog(parent){
        setWindowTitle("Color Picker - Info");
        m_hex=new QLabel(this); m_rgb=new QLabel(this);
        auto lay=new QVBoxLayout(this); lay->addWidget(m_rgb); lay->addWidget(m_hex);
        resize(220,90);
    }
public slots:
    void updateColor(const QColor& c){
        if(!isVisible()) show();
        m_rgb->setText(QString("RGB: %1,%2,%3").arg(c.red()).arg(c.green()).arg(c.blue()));
        m_hex->setText(QString("HEX: #%1").arg(c.rgb()&0xFFFFFF,6,16,QLatin1Char('0')).toUpper());
    }
private:
    QLabel *m_hex,*m_rgb;
};
