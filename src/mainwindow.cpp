#include "mainwindow.h"
#include "imagelabel.h"
#include "qimage_to_mat.h"
#include "engine.h"
#include "easyeda_parser.h"
#include "tool_colorpicker.h"
#include "tool_measure.h"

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
#include <QImageReader>
#include <opencv2/opencv.hpp>

MainWindow::MainWindow(QWidget* parent):QMainWindow(parent){
    resize(1280, 820); setWindowTitle("OpenTwinPCB - Assistente de Segmentação");
    m_imageLabel=new ImageLabel(this); setCentralWidget(m_imageLabel); createToolbar();
    m_progressBar=new QProgressBar(this); m_progressBar->setRange(0,100); statusBar()->addPermanentWidget(m_progressBar);
    statusBar()->showMessage("Pronto. Abra uma imagem para começar.");
    connect(m_imageLabel,&ImageLabel::hoveredPixel,this,&MainWindow::updateStatus);
    connect(m_imageLabel,&ImageLabel::pressedAt,this,&MainWindow::onPressedAt);
    connect(m_imageLabel,&ImageLabel::movedAt,this,&MainWindow::onMovedAt);
    m_pickerDlg=new ColorPickerDialog(this); m_measureDlg=new MeasureDialog(this);
}
void MainWindow::createToolbar(){
    auto tb=addToolBar("Ferramentas");
    tb->addAction("Abrir Imagem...", this,&MainWindow::openImage);
    tb->addSeparator(); tb->addWidget(new QLabel(" Raio do Pincel: "));
    m_brushRadiusSpin=new QSpinBox(this); m_brushRadiusSpin->setRange(1,50); m_brushRadiusSpin->setValue(5);
    tb->addWidget(m_brushRadiusSpin);
    tb->addSeparator();
    tb->addAction("Detectar Trilhas", this,&MainWindow::runSegmentation);
    tb->addSeparator();
    tb->addAction("Conta-gotas", [this]{ if(!m_pickerDlg->isVisible()) m_pickerDlg->show(); });
    tb->addAction("Medir", this,&MainWindow::startMeasureMode);
    tb->addAction("Path", this,&MainWindow::startPathMode);
    tb->addAction("Limpar Path", this,&MainWindow::clearPath);
    tb->addSeparator();
    tb->addAction("Carregar EasyEDA JSON...", this,&MainWindow::loadEasyEDA);
    tb->addAction("Exportar Boardview", this,&MainWindow::exportBoardview);
}
void MainWindow::openImage(){
    QString fn = QFileDialog::getOpenFileName(this,"Abrir Imagem","","Imagens (*.png *.jpg *.bmp *.tif *.tiff)");
    if(fn.isEmpty()) return;
    QImageReader::setAllocationLimit(4096);
    QImageReader r(fn); r.setAutoTransform(true);
    QImage loaded=r.read();
    if(loaded.isNull()){ QMessageBox::warning(this,"Erro","Não foi possível carregar a imagem."); return; }
    m_baseImage = loaded.convertToFormat(QImage::Format_RGB888);
    m_seedMask = QImage(m_baseImage.size(), QImage::Format_Grayscale8); m_seedMask.fill(0);
    m_finalMask = QImage(m_baseImage.size(), QImage::Format_Grayscale8); m_finalMask.fill(0);
    m_extraOverlay = QImage(m_baseImage.size(), QImage::Format_ARGB32_Premultiplied); m_extraOverlay.fill(Qt::transparent);
    updateOverlay(); statusBar()->showMessage("Imagem carregada. (esq=trilha, dir=fundo).");
}
void MainWindow::paintSeed(const QPoint& pos, bool is_fg){
    if(m_seedMask.isNull()||pos.x()<0) return;
    QPainter p(&m_seedMask); p.setRenderHint(QPainter::Antialiasing,true); p.setPen(Qt::NoPen);
    const int v = is_fg?2:1; p.setBrush(QColor(v,v,v));
    p.drawEllipse(pos, m_brushRadiusSpin->value(), m_brushRadiusSpin->value());
    updateOverlay();
}
void MainWindow::onPressedAt(QPoint ip, Qt::MouseButton btn){
    if(m_baseImage.isNull()) return;
    if(m_measureMode){
        if(m_measureA.x()<0) m_measureA=ip; else { m_measureDlg->setPoints(m_measureA, ip); m_measureA=QPoint(-1,-1); }
        return;
    }
    if(m_pathMode){ m_path.add(ip); m_extraOverlay = m_path.overlay(m_baseImage.size()); updateOverlay(); return; }
    paintSeed(ip, btn==Qt::LeftButton);
}
void MainWindow::onMovedAt(QPoint ip, Qt::MouseButtons buttons){
    if(m_baseImage.isNull()) return;
    if(buttons & (Qt::LeftButton|Qt::RightButton)) paintSeed(ip, buttons & Qt::LeftButton);
}
QImage MainWindow::makeOverlayFromMask(const QImage& mask, const QColor& color){
    if(mask.isNull()) return {};
    QImage ov(mask.size(), QImage::Format_ARGB32_Premultiplied); ov.fill(Qt::transparent);
    for(int y=0;y<mask.height();++y){
        const uchar* row = mask.constScanLine(y); QRgb* out = reinterpret_cast<QRgb*>(ov.scanLine(y));
        for(int x=0;x<mask.width();++x) if(row[x]>0) out[x]=qRgba(color.red(),color.green(),color.blue(),120);
    } return ov;
}
void MainWindow::updateOverlay(){
    if(m_baseImage.isNull()) return;
    QImage disp = m_baseImage; QPainter p(&disp);
    if(!m_finalMask.isNull()) p.drawImage(0,0, makeOverlayFromMask(m_finalMask, QColor(120,255,120)));
    if(!m_seedMask.isNull()){
        for(int y=0;y<m_seedMask.height();++y){
            const uchar* line=m_seedMask.constScanLine(y);
            for(int x=0;x<m_seedMask.width();++x){
                if(line[x]==2) p.fillRect(x,y,1,1, QColor(0,0,255,200));
                else if(line[x]==1) p.fillRect(x,y,1,1, QColor(255,0,0,200));
            }
        }
    }
    if(!m_extraOverlay.isNull()) p.drawImage(0,0, m_extraOverlay);
    m_imageLabel->setPixmap(QPixmap::fromImage(disp));
}
void MainWindow::runSegmentation(){
    if(m_baseImage.isNull()) return; statusBar()->showMessage("Processando..."); m_progressBar->setValue(0); QApplication::processEvents();
    cv::Mat bgr = OpenTwin::qimage_to_mat(m_baseImage);              // garante CV_8UC3
    cv::Mat seeds = OpenTwin::qimage_to_mat(m_seedMask);             // 8UC3->usaremos canal 0
    seeds = seeds.channels()>1 ? cv::Mat(seeds.rows,seeds.cols,CV_8UC1,seeds.data,seeds.step).clone() : seeds;
    OpenTwin::EngineParams params; params.min_trace_width_px = 2;
    auto mask = OpenTwin::segment_traces(bgr, seeds, params, [this](int p){ m_progressBar->setValue(p); QApplication::processEvents(); });
    m_finalMask = OpenTwin::mat_to_qimage(mask); updateOverlay();
    m_finalMask.save("mask_export.png"); statusBar()->showMessage("Detecção concluída! 'mask_export.png' salva.", 4000); m_progressBar->setValue(0);
}
void MainWindow::loadEasyEDA(){
    QString fn = QFileDialog::getOpenFileName(this,"Selecionar EasyEDA JSON","","JSON (*.json)");
    if(fn.isEmpty()) return; QString outDir = QFileInfo(fn).absolutePath();
    if(EasyEDA::exportBoardviewFromEasyEDA(fn, outDir+"/boardview.json"))
        statusBar()->showMessage("Boardview JSON preliminar gerado.", 4000);
    else QMessageBox::warning(this,"EasyEDA","Falha ao processar JSON.");
}
void MainWindow::exportBoardview(){
    QMessageBox::information(this,"Exportar Boardview","Use 'Carregar EasyEDA JSON...' para gerar boardview.json preliminar.");
}
void MainWindow::updateStatus(int x,int y,QColor c){
    if(x<0){ statusBar()->showMessage("Pronto."); return; }
    if(m_pickerDlg) m_pickerDlg->updateColor(c);
    statusBar()->showMessage(QString("Posição: (%1,%2) | RGB(%3,%4,%5)").arg(x).arg(y).arg(c.red()).arg(c.green()).arg(c.blue()));
}
void MainWindow::startMeasureMode(){ m_measureMode=true; m_pathMode=false; m_measureA=QPoint(-1,-1); statusBar()->showMessage("Modo Medir: clique 2 pontos."); }
void MainWindow::startPathMode(){ m_pathMode=true; m_measureMode=false; statusBar()->showMessage("Modo Path: clique para adicionar pontos. 'Limpar Path' para reiniciar."); }
void MainWindow::clearPath(){ m_path.clear(); m_extraOverlay = QImage(m_baseImage.size(), QImage::Format_ARGB32_Premultiplied); m_extraOverlay.fill(Qt::transparent); updateOverlay(); }
