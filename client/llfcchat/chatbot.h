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
    void on_sendButton_clicked();
    void on_replyFinished(QNetworkReply *reply);

private:
    void getBotReply(const QString &message);

    Ui::ChatBot *ui;
    QNetworkAccessManager *networkManager;
};

#endif // CHATBOT_H

