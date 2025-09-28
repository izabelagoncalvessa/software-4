#pragma once
#include <QMainWindow>
#include <QImage>
#include <QColor>
#include <QPoint>
class ImageLabel; class QSpinBox; class QProgressBar;
class ColorPickerDialog; class MeasureDialog;
#include "tool_path.h"
class MainWindow : public QMainWindow {
    Q_OBJECT
public: explicit MainWindow(QWidget* parent=nullptr);
private slots:
    void openImage(); void runSegmentation(); void loadEasyEDA(); void exportBoardview();
    void updateStatus(int x,int y,QColor color);
    void onPressedAt(QPoint imagePos, Qt::MouseButton button);
    void onMovedAt(QPoint imagePos, Qt::MouseButtons buttons);
    void startMeasureMode(); void startPathMode(); void clearPath();
private:
    void createToolbar(); void updateOverlay();
    void paintSeed(const QPoint& pos, bool is_fg);
    QImage makeOverlayFromMask(const QImage& mask, const QColor& color);
    ImageLabel* m_imageLabel=nullptr; QSpinBox* m_brushRadiusSpin=nullptr; QProgressBar* m_progressBar=nullptr;
    QImage m_baseImage, m_seedMask, m_finalMask; QImage m_extraOverlay;
    bool m_pathMode=false, m_measureMode=false; QPoint m_measureA{-1,-1};
    ColorPickerDialog* m_pickerDlg=nullptr; MeasureDialog* m_measureDlg=nullptr; PathTool m_path;
};
