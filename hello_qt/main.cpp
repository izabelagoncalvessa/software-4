#include <QApplication>
#include "mainwindow.h"
#include "logger.h" // Inclui nosso novo logger

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // Inicia o sistema de log antes de qualquer outra coisa
    Logger::instance().setup();

    MainWindow window;
    window.show();
    return app.exec();
}