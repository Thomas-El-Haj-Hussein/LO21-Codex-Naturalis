#include "json.h"
#include "game.h"
#include <QCoreApplication>
#include <QApplication>
#include <QFile>
#include <QDir>
#include <QJsonDocument>
#include <QJsonParseError>
#include <stdexcept>
#include <iostream>

using namespace Json;

JsonHandler* JsonHandler::instance = nullptr;

JsonHandler* JsonHandler::getInstance() {
    if(instance == nullptr){
        instance = new JsonHandler();
    }
    return instance;
}

QString JsonHandler::GetAssetsDirectory() {
    const QString startingPath = QDir::currentPath();
    QDir directory(startingPath);
    QString assetsPath = directory.filePath("assets");
    QFileInfo fileInfo(assetsPath);
    if(fileInfo.exists()){
        if(fileInfo.isDir()){
            return assetsPath;
        }
    }
    else{
        QDir parentDir = directory.filePath("..");
        assetsPath = parentDir.filePath("assets");
        return assetsPath;
    }
    throw "Error";
}

void JsonHandler::WriteCard(const Core::Card& c, const QString& name, const QString& pile){
    const QString path = QDir(GetAssetsDirectory()).filePath(QStringLiteral("%1/%2.json").arg(pile, name));
    QFile file(path);
    file.open(QIODevice::WriteOnly | QIODevice::Truncate);
    QJsonObject json = c.toJson();
    if(dynamic_cast<const Core::GoldenCard*>(&c)){
        json["type"] = "golden";
    }
    else if(dynamic_cast<const Core::RessourceCard*>(&c)){
        json["type"] = "ressource";
    }
    else if(dynamic_cast<const Core::ObjectiveCard*>(&c)){
        json["type"] = "objective";
    }
    else{
        json["type"] = "card";
    }
    const QByteArray data = QJsonDocument(json).toJson(QJsonDocument::Indented);
    file.write(data);
    file.close();
}

Core::Card* JsonHandler::ReadCard(const QString& name, const QString& pile) {
    const QString path = QDir(GetAssetsDirectory()).filePath(QStringLiteral("%1/%2.json").arg(pile, name));
    QFile file(path);
    file.open(QIODevice::ReadOnly);
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    const QJsonObject json = document.object();
    const QString type = json.value("type").toString("card");

    if (type == "objective") return new Core::ObjectiveCard(Core::ObjectiveCard::fromJson(json));
    if (type == "golden") return new Core::GoldenCard(Core::GoldenCard::fromJson(json));
    if (type == "ressource") return new Core::RessourceCard(Core::RessourceCard::fromJson(json));
    throw "Error";
}


void JsonHandler::WriteGame(const Core::Game& g, const string& location){
    QDir appDir = QApplication::applicationDirPath();
        if(appDir.exists("saves")){
            
        }
        else{
            appDir.mkdir("saves");
        }

        appDir.cd("saves");
        QFile file(appDir.absolutePath().append("/").append(QString::fromStdString(location).append(".json"))); // May not work on every devices

        file.open(QIODevice::WriteOnly | QIODevice::Truncate);
        QJsonObject json = g.toJson();

        const QByteArray data = QJsonDocument(json).toJson(QJsonDocument::Indented);
        file.write(data);
        file.close();
}

Core::Game* Json::JsonHandler::ReadGame(const QString& location){
    QDir appDir = QApplication::applicationDirPath();
        if(!appDir.exists("saves")){
           return nullptr; 
        }

        appDir.cd("saves");
        QFile file(appDir.absolutePath().append("/").append(location).append(".json"));
        file.open(QIODevice::ReadOnly);

        const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
        const QJsonObject json = document.object();

        // Bellow the fun arrives

        return new Core::Game(Core::Game::fromJson(json));
}

Core::Game* Json::JsonHandler::ReadGameFromFile(const QString& path){
    QFile file(path);
    if(!file.open(QIODevice::ReadOnly)){
        return nullptr;
    }

    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    if(!document.isObject()){
        return nullptr;
    }

    return new Core::Game(Core::Game::fromJson(document.object()));
}