#include "easyeda_parser.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
bool EasyEDA::exportBoardviewFromEasyEDA(const QString& in, const QString& out){
    QFile f(in); if(!f.open(QIODevice::ReadOnly)) return false;
    auto doc = QJsonDocument::fromJson(f.readAll()); f.close();
    // Nesta versão só valida e salva um "esqueleto"
    QJsonObject root; root["source"]=in; root["ok"]=doc.isObject();
    QFile g(out); if(!g.open(QIODevice::WriteOnly)) return false;
    g.write(QJsonDocument(root).toJson()); g.close(); return true;
}
