#include "mainwindow.h"
#include "imagelabel.h"
#include "qimage_to_mat.h"

#include <QAction>
#include <QClipboard>
#include <QFileDialog>
#include <QImage>
#include <QLabel>
#include <QMenuBar>
#include <QScrollArea>
#include <QSpinBox>
#include <QStatusBar>
#include <QToolBar>
#include <QVBoxLayout>
#include <QGuiApplication>

#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    // Área central = ScrollArea + ImageLabel
    QWidget* central = new QWidget(this);
    QVBoxLayout* vbox = new QVBoxLayout(central);

    imageLabel = new ImageLabel(central);
    imageLabel->setAlignment(Qt::AlignCenter);
    imageLabel->setStyleSheet("background:#222;color:#ddd");

    scroll = new QScrollArea(central);
    scroll->setWidgetResizable(false); // queremos que o label tenha o tamanho do pixmap
    scroll->setBackgroundRole(QPalette::Dark);
    scroll->setWidget(imageLabel);

    vbox->addWidget(scroll);
    setCentralWidget(central);

    // Menu
    actOpen = new QAction(tr("&Abrir imagem..."), this);
    actOpen->setShortcut(QKeySequence::Open);
    connect(actOpen, &QAction::triggered, this, &MainWindow::openImage);
    QMenu* menuFile = menuBar()->addMenu(tr("&Arquivo"));
    menuFile->addAction(actOpen);

    // Toolbar (Zoom e Kernel)
    QToolBar* tb = addToolBar("Ferramentas");
    actZoomIn  = tb->addAction("Zoom +");
    actZoomOut = tb->addAction("Zoom −");
    actFit     = tb->addAction("Ajustar (Fit)");
    connect(actZoomIn,  &QAction::triggered, this, &MainWindow::zoomIn);
    connect(actZoomOut, &QAction::triggered, this, &MainWindow::zoomOut);
    connect(actFit,     &QAction::triggered, this, &MainWindow::fitToWindow);

    tb->addSeparator();
    tb->addWidget(new QLabel(" Kernel k×k: ", tb));
    spnKernel = new QSpinBox(tb);
    spnKernel->setRange(1, 51);
    spnKernel->setSingleStep(2);
    spnKernel->setValue(3);
    spnKernel->setToolTip("Tamanho ímpar (ex.: 3,5,7...)");
    tb->addWidget(spnKernel);

    // Status
    statusBar()->showMessage("Pronto. Arquivo > Abrir imagem...");

    // Sinais do ImageLabel
    connect(imageLabel, &ImageLabel::mousePressed, this, &MainWindow::onMousePressed);
    connect(imageLabel, &ImageLabel::mouseMoved,   this, &MainWindow::onMouseMoved);
}

void MainWindow::openImage() {
    QString filter = "Imagens (*.png *.jpg *.jpeg *.bmp *.tif *.tiff *.gif)";
    QString file = QFileDialog::getOpenFileName(this, "Abrir imagem",
                    currentPath.isEmpty()? QDir::homePath():currentPath, filter);
    if (file.isEmpty()) return;
    currentPath = QFileInfo(file).absolutePath();

    QImage qimg(file);
    if (qimg.isNull()) {
        statusBar()->showMessage("Falha ao carregar: " + file);
        return;
    }
    imageLabel->setOriginalPixmap(QPixmap::fromImage(qimg));

    // Exemplo: processamento OpenCV sem imgcodecs
    cv::Mat bgr = qimageToMat(qimg, /*clone*/true);
    if (!bgr.empty()) {
        cv::Mat tmp;
        cv::GaussianBlur(bgr, tmp, cv::Size(3,3), 0);
        (void)tmp; // placeholder
    }

    // Ajuste inicial: fit
    fitToWindow();
    statusBar()->showMessage("Carregado: " + file);
}

void MainWindow::zoomIn()  { imageLabel->setZoom(imageLabel->zoom() * 1.25); }
void MainWindow::zoomOut() { imageLabel->setZoom(imageLabel->zoom() / 1.25); }

void MainWindow::fitToWindow() {
    const QPixmap px = imageLabel->getOriginalPixmap();
    if (px.isNull()) return;
    const QSize vw = scroll->viewport()->size();
    const QSize im = px.size();
    const double fx = double(vw.width())  / double(im.width());
    const double fy = double(vw.height()) / double(im.height());
    imageLabel->setZoom(std::min(fx, fy));
}

void MainWindow::onMousePressed(const QPoint& pos, const QColor& color) {
    updateStatus(pos, color);

    // média no kernel k×k e copia HEX pro clipboard
    const int k = spnKernel->value();
    const QColor avg = averageInKernel(pos, k);
    const QString hex = avg.name().toUpper();
    QGuiApplication::clipboard()->setText(hex);
    statusBar()->showMessage(
        QString("x=%1 y=%2  |  R=%3 G=%4 B=%5  (#%6)  |  avg%7=%8")
        .arg(pos.x()).arg(pos.y())
        .arg(color.red()).arg(color.green()).arg(color.blue())
        .arg(color.name().remove(0,1).toUpper())
        .arg(QString(" %1x%1").arg(k))
        .arg(hex)
    );
}

void MainWindow::onMouseMoved(const QPoint& pos, const QColor& color) {
    updateStatus(pos, color);
}

void MainWindow::updateStatus(const QPoint& pos, const QColor& color) {
    statusBar()->showMessage(
        QString("x=%1 y=%2  |  R=%3 G=%4 B=%5  (#%6)")
        .arg(pos.x()).arg(pos.y())
        .arg(color.red()).arg(color.green()).arg(color.blue())
        .arg(color.name().remove(0,1).toUpper())
    );
}

QColor MainWindow::averageInKernel(const QPoint& c, int k) const {
    if (k < 1) k = 1;
    if ((k % 2) == 0) k += 1; // força ímpar
    const QPixmap px = imageLabel->getOriginalPixmap();
    if (px.isNull()) return QColor();

    const QImage img = px.toImage().convertToFormat(QImage::Format_ARGB32);
    const QRect bounds = img.rect();
    const int r = k/2;

    int x0 = std::max(bounds.left(),   c.x() - r);
    int y0 = std::max(bounds.top,      c.y() - r);
    int x1 = std::min(bounds.right(),  c.x() + r);
    int y1 = std::min(bounds.bottom(), c.y() + r);

    qint64 rs=0, gs=0, bs=0, cnt=0;
    for (int y = y0; y <= y1; ++y) {
        const QRgb* line = reinterpret_cast<const QRgb*>(img.constScanLine(y));
        for (int x = x0; x <= x1; ++x) {
            const QRgb p = line[x];
            rs += qRed(p);
            gs += qGreen(p);
            bs += qBlue(p);
            ++cnt;
        }
    }
    if (cnt == 0) return QColor();
    return QColor(int(rs/cnt), int(gs/cnt), int(bs/cnt));
}
