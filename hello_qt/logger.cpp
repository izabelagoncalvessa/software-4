#include "logger.h"
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QDebug>
#include <iostream>

// Função estática que será nosso manipulador de mensagens
void Logger::messageHandler(QtMsgType type, const QMessageLogContext &context, const QString &msg)
{
    QString formattedMsg;
    QTextStream stream(&formattedMsg);
    stream << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz ");

    switch (type) {
        case QtDebugMsg:    stream << "[DEBUG] "; break;
        case QtInfoMsg:     stream << "[INFO] "; break;
        case QtWarningMsg:  stream << "[WARNING] "; break;
        case QtCriticalMsg: stream << "[CRITICAL] "; break;
        case QtFatalMsg:    stream << "[FATAL] "; break;
    }
    
    stream << msg;

    // Emite o sinal para a UI
    emit Logger::instance().messageLogged(formattedMsg);

    // Também imprime no console padrão
    std::cout << formattedMsg.toStdString() << std::endl;
}

Logger& Logger::instance()
{
    static Logger loggerInstance;
    return loggerInstance;
}

void Logger::setup(const QString& logFile)
{
    // Redireciona a saída do qDebug, qInfo, etc. para nosso manipulador
    qInstallMessageHandler(messageHandler);

    // (Opcional) Redirecionar para um arquivo - por enquanto, o console e a UI bastam.
    qInfo() << "Sistema de Log inicializado.";
}