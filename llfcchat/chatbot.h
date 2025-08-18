#ifndef CHATBOT_H
#define CHATBOT_H

#include <QWidget>
#include <QNetworkReply>
#include <QNetworkAccessManager>

namespace Ui {
class ChatBot;
}

class ChatBot : public QWidget
{
    Q_OBJECT

public:
    explicit ChatBot(QWidget *parent = nullptr);
    ~ChatBot();

private slots:
    void on_sendButton_clicked();  // 发送按钮点击槽
    void on_replyFinished(QNetworkReply *reply);  // 处理回复的槽

private:
    void getBotReply(const QString &message);  // 获取机器人回复的函数

    Ui::ChatBot *ui;  // UI指针，负责界面元素的操作
    QNetworkAccessManager *networkManager;  // 网络请求管理器
};

#endif // CHATBOT_H

