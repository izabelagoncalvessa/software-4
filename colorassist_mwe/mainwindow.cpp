#include "mainwindow.h"
#include "imagelabel.h"
#include "qimage_to_mat.h"
#include "engine.h"

#include <QApplication>
#include <QFileDialog>
#include <QToolBar>
#include <QStatusBar>
#include <QAction>
#include <QMessageBox>
#include <QPixmap>
#include <QPainter>
#include <QSpinBox>
#include <QLabel>
#include <QProgressBar>
#include <QMouseEvent>
#include <QColor>
#include <QPoint>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    resize(1200, 800);
    setWindowTitle("OpenTwinPCB - Assistente de Segmentação");
    m_imageLabel = new ImageLabel(this);
    setCentralWidget(m_imageLabel);
    createToolbar();
    m_progressBar = new QProgressBar(this);
    m_progressBar->setRange(0, 100);
    statusBar()->addPermanentWidget(m_progressBar);
    statusBar()->showMessage("Pronto. Abra uma imagem para começar.");
    connect(m_imageLabel, &ImageLabel::hoveredPixel, this, &MainWindow::updateStatus);
    connect(m_imageLabel, &ImageLabel::mousePressed, this, &MainWindow::handleMousePress);
    connect(m_imageLabel, &ImageLabel::mouseMoved, this, &MainWindow::handleMouseMove);
}

void MainWindow::createToolbar() {
    auto tb = addToolBar("Ferramentas");
    tb->addAction("Abrir...", this, &MainWindow::openImage);
    tb->addSeparator();
    tb->addWidget(new QLabel(" Raio do Pincel: "));
    m_brushRadiusSpin = new QSpinBox(this);
    m_brushRadiusSpin->setRange(1, 50);
    m_brushRadiusSpin->setValue(5);
    tb->addWidget(m_brushRadiusSpin);
    tb->addSeparator();
    tb->addAction("Detectar Trilhas", this, &MainWindow::runSegmentation);
}

void MainWindow::openImage() {
    QString fileName = QFileDialog::getOpenFileName(this, "Abrir Imagem", "", "Imagens (*.png *.jpg *.bmp)");
    if (fileName.isEmpty()) return;
    QImage loadedImage(fileName);
    if (loadedImage.isNull()) {
        QMessageBox::warning(this, "Erro", "Não foi possível carregar a imagem.");
        return;
    }
    m_baseImage = loadedImage.convertToFormat(QImage::Format_RGBA8888);
    m_seedMask = QImage(m_baseImage.size(), QImage::Format_Grayscale8);
    m_seedMask.fill(0);
    m_finalMask = m_seedMask.copy(); // CORREÇÃO
    updateOverlay();
    statusBar()->showMessage("Imagem carregada. Use o mouse para marcar trilhas (botão esquerdo) e fundo (botão direito).");
}

void MainWindow::paintSeed(const QPoint& pos, bool is_fg) {
    if (m_seedMask.isNull()) return;
    QPainter painter(&m_seedMask);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor::fromRgb(is_fg ? 2 : 1, is_fg ? 2 : 1, is_fg ? 2 : 1));
    painter.drawEllipse(pos, m_brushRadiusSpin->value(), m_brushRadiusSpin->value());
    updateOverlay();
}

void MainWindow::handleMousePress(const QPoint& pos, Qt::MouseButtons buttons) {
    if (m_baseImage.isNull()) return;
    bool is_fg = (buttons & Qt::LeftButton);
    paintSeed(pos, is_fg);
}

void MainWindow::handleMouseMove(const QPoint& pos, Qt::MouseButtons buttons) {
    if (m_baseImage.isNull()) return;
    if (buttons & (Qt::LeftButton | Qt::RightButton)) {
        bool is_fg = (buttons & Qt::LeftButton);
        paintSeed(pos, is_fg);
    }
}

void MainWindow::updateOverlay() {
    if (m_baseImage.isNull()) return;
    QImage displayImage = m_baseImage.convertToFormat(QImage::Format_RGBA8888);
    QPainter painter(&displayImage);

    // Overlay verde onde m_finalMask == 255
    if (!m_finalMask.isNull() && m_finalMask.size() == displayImage.size()) {
        QImage overlay(m_finalMask.size(), QImage::Format_ARGB32_Premultiplied);
        overlay.fill(Qt::transparent);
        for (int y = 0; y < m_finalMask.height(); ++y) {
            const uchar* mline = m_finalMask.constScanLine(y);
            QRgb* oline = reinterpret_cast<QRgb*>(overlay.scanLine(y));
            for (int x = 0; x < m_finalMask.width(); ++x) {
                oline[x] = mline[x] ? qRgba(180, 255, 180, 120) : qRgba(0, 0, 0, 0);
            }
        }
        painter.drawImage(0, 0, overlay);
    }

    // Seeds: FG(2)=azul, BG(1)=vermelho
    if (!m_seedMask.isNull()) {
        for (int y = 0; y < m_seedMask.height(); ++y) {
            const uchar* line = m_seedMask.constScanLine(y);
            for (int x = 0; x < m_seedMask.width(); ++x) {
                if (line[x] == 2) painter.fillRect(x, y, 1, 1, QColor(0, 0, 255, 180));
                else if (line[x] == 1) painter.fillRect(x, y, 1, 1, QColor(255, 0, 0, 180));
            }
        }
    }

    m_imageLabel->setPixmap(QPixmap::fromImage(displayImage));
}

void MainWindow::runSegmentation() {
    if (m_baseImage.isNull()) return;
    statusBar()->showMessage("Processando... por favor, aguarde.");
    m_progressBar->setValue(0);
    QApplication::processEvents();

    cv::Mat bgr = OpenTwin::qimage_to_mat(m_baseImage.convertToFormat(QImage::Format_RGB888));
    cv::Mat seeds = OpenTwin::qimage_to_mat(m_seedMask);
    OpenTwin::EngineParams params;
    params.min_trace_width_px = 2;

    m_finalMask = OpenTwin::mat_to_qimage(OpenTwin::segment_traces(bgr, seeds, params, [this](int p){
        m_progressBar->setValue(p);
        QApplication::processEvents();
    }));

    updateOverlay();
    m_finalMask.save("mask_export.png");
    statusBar()->showMessage("Detecção concluída! Máscara salva em 'mask_export.png'.", 5000);
    m_progressBar->setValue(0);
}

void MainWindow::updateStatus(int x, int y, QColor color) {
    if (x < 0) {
         statusBar()->showMessage("Pronto.");
    } else {
        statusBar()->showMessage(QString("Posição: (%1, %2) | Cor: RGB(%3, %4, %5)")
            .arg(x).arg(y).arg(color.red()).arg(color.green()).arg(color.blue()));
    }
}
