#pragma once
#include <QMainWindow>

class ImageLabel;
class QScrollArea;
class QAction;
class QSpinBox;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
private slots:
    void openImage();
    void onMousePressed(const QPoint& pos, const QColor& color);
    void onMouseMoved(const QPoint& pos, const QColor& color);
    void zoomIn();
    void zoomOut();
    void fitToWindow();

private:
    void updateStatus(const QPoint& pos, const QColor& color);
    QColor averageInKernel(const QPoint& center, int k) const;

    ImageLabel*  imageLabel = nullptr;
    QScrollArea* scroll     = nullptr;

    QAction* actOpen  = nullptr;
    QAction* actZoomIn  = nullptr;
    QAction* actZoomOut = nullptr;
    QAction* actFit     = nullptr;
    QSpinBox* spnKernel = nullptr;

    QString currentPath;
};
