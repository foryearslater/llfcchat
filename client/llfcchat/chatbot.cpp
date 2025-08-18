#include "chatbot.h"
#include "ui_chatbot.h"
#include <QJsonArray>
#include <QNetworkRequest>
#include <QNetworkAccessManager>
#include <QUrl>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDateTime>
#include <QCryptographicHash>
#include <QSslSocket>
#include <QDebug>
#include <iostream>
#include <QNetworkAccessManager>
ChatBot::ChatBot(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::ChatBot)
{
    ui->setupUi(this);
    ui->chatArea->setReadOnly(true);

    networkManager = new QNetworkAccessManager(this);
    connect(networkManager, &QNetworkAccessManager::finished, this, &ChatBot::on_replyFinished);
}

ChatBot::~ChatBot()
{
    delete ui;
}

void ChatBot::on_sendButton_clicked()
{
    QString userMessage = ui->userInput->text();
    if (!userMessage.isEmpty()) {
        ui->chatArea->append("用户: " + userMessage);
        getBotReply(userMessage);
    }
    ui->userInput->clear();
}

void ChatBot::getBotReply(const QString &message) {
    QString apiPassword = "CoTGTjLJtuwXIxsZLOou:mfLYKSdgDQEMzVWDpQNv";  // 从控制台获取的APIPassword
    QString url = "https://spark-api-open.xf-yun.com/v1/chat/completions";
    qDebug() << "SSL 可用:" << QSslSocket::supportsSsl()
                 << "\nOpenSSL 版本:" << QSslSocket::sslLibraryVersionString()
                 << "\nQt 构建时使用的 OpenSSL 版本:" << QSslSocket::sslLibraryBuildVersionString();
    QNetworkRequest request;
    request.setUrl(QUrl(url));


    request.setRawHeader("Content-Type", "application/json");
    request.setRawHeader("Authorization", "Bearer " + apiPassword.toUtf8());


    QJsonObject requestBody{
        {"model", "4.0Ultra"},
        {"user", "d615e27c"},
        {"messages", QJsonArray{
            QJsonObject{
                {"role", "user"},
                {"content", message}
            }
        }},
        {"temperature", 0.5},
        {"max_tokens", 2048},
        {"stream", false}
    };

    QByteArray postData = QJsonDocument(requestBody).toJson();


    qDebug() << "====== Request ======";
    qDebug() << "URL:" << url;
    qDebug() << "Headers:" << request.rawHeaderList();
    qDebug() << "Body:" << postData;


    bool sslSupported = QSslSocket::supportsSsl();
    qDebug() << "SSL Supported: " << sslSupported;
    if (!sslSupported) {
        qDebug() << "[错误] SSL 不受支持！请检查 OpenSSL 是否正确安装并配置。";
        qDebug() << "Qt 使用的 SSL 后端：" << QSslSocket::sslLibraryBuildVersionString();
    }


    networkManager->post(request, postData);
}

void ChatBot::on_replyFinished(QNetworkReply *reply) {
    QVariant statusCodeVar = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute);
    int statusCode = statusCodeVar.toInt();
    QByteArray response = reply->readAll();

    qDebug() << "\n====== Response ======";
    qDebug() << "Status Code:" << statusCode;
    qDebug() << "Body:" << response;


    if (reply->error() != QNetworkReply::NoError || statusCode != 200) {
        QString errorMsg = "请求失败: ";
        if (statusCode == 401) {
            errorMsg += "认证失败（检查APIPassword）";
        } else if (statusCode == 404) {
            errorMsg += "接口地址错误";
        } else {
            errorMsg += reply->errorString();
        }
        ui->chatArea->append("[错误] " + errorMsg);


        qDebug() << "[错误] 请求失败:" << reply->errorString();
        qDebug() << "[错误] 状态码: " << statusCode;
        reply->deleteLater();
        return;
    }


    QJsonDocument doc = QJsonDocument::fromJson(response);
    if (!doc.isObject()) {
        ui->chatArea->append("[错误] 无效的响应格式");
        reply->deleteLater();
        return;
    }

    QJsonObject obj = doc.object();
    if (obj.contains("error")) {
        QJsonObject error = obj["error"].toObject();
        ui->chatArea->append(QString("[错误] %1 (代码: %2)")
            .arg(error["message"].toString())
            .arg(error["code"].toInt()));


        qDebug() << "[错误] API 错误: " << error["message"].toString()
                 << "(代码: " << error["code"].toInt() << ")";
    } else if (obj.contains("choices")) {
        QJsonArray choices = obj["choices"].toArray();
        if (!choices.isEmpty()) {
            QString content = choices[0].toObject()
                ["message"].toObject()
                ["content"].toString();

            ui->chatArea->append("机器人: " + content);
        }
    } else {
        ui->chatArea->append("[错误] 未知响应结构");


        qDebug() << "[错误] 未知响应结构: " << response;
    }

    reply->deleteLater();
}
