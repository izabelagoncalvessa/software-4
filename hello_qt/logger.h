#ifndef LOGGER_H
#define LOGGER_H

#include <QObject>
#include <QString>

// Classe Singleton para gerenciar o log
class Logger : public QObject
{
    Q_OBJECT
public:
    static Logger& instance();
    void setup(const QString& logFile = "opentwinpcb.log");
    
signals:
    void messageLogged(const QString& message);

private:
    Logger() {}
    static void messageHandler(QtMsgType type, const QMessageLogContext &context, const QString &msg);
};

#endif // LOGGER_H