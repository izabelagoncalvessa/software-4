#pragma once
#include <QMainWindow>
#include <QImage>
#include <Qt>        // Qt::MouseButtons
class QColor;
class QPoint;

class ImageLabel;
class QSpinBox;
class QProgressBar;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void openImage();
    void runSegmentation();
    void updateStatus(int x, int y, QColor color);
    void handleMousePress(const QPoint& pos, Qt::MouseButtons buttons);
    void handleMouseMove(const QPoint& pos, Qt::MouseButtons buttons);

private:
    void createToolbar();
    void updateOverlay();
    void paintSeed(const QPoint& pos, bool is_fg);

    ImageLabel* m_imageLabel = nullptr;
    QSpinBox* m_brushRadiusSpin = nullptr;
    QProgressBar* m_progressBar = nullptr;

    QImage m_baseImage;
    QImage m_seedMask;   // 0=none, 1=BG, 2=FG
    QImage m_finalMask;  // 0/255
    QImage m_overlay;
};
