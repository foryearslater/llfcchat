#ifndef CHATPAGE_H
#define CHATPAGE_H

#include <QWidget>
#include "userdata.h"
#include <QMap>
#include <QSqlDatabase>
#include <QSqlQuery>
namespace Ui {
class ChatPage;
}

class ChatPage : public QWidget
{
    Q_OBJECT
public:
    explicit ChatPage(QWidget *parent = nullptr);
    ~ChatPage();
    void SetUserInfo(std::shared_ptr<UserInfo> user_info);
    void AppendChatMsg(std::shared_ptr<TextChatData> msg);
    QPixmap getScreenshot() const;
protected:
    void paintEvent(QPaintEvent *event) override;
private slots:
    void on_send_btn_clicked();
    void onScreenshotAction();
    void on_receive_btn_clicked();
    void on_file_send_btn_clicked();
    void on_file_revi_btn_clicked();
private:
    static QString g_fileName; // 全局文件名
    QList<QString> _recentFiles;
    QPoint startPos;
    QPoint endPos;
    QPixmap screen;
    bool selecting = false;
    void clearItems();
    void initDatabase();
    void saveMessage(const QString& sender, const QString& message);
    void loadHistory();
    void showHistory(); // 新增显示历史方法
    Ui::ChatPage *ui;
    QSqlDatabase _db;
    std::shared_ptr<UserInfo> _user_info;
    QMap<QString, QWidget*>  _bubble_map;

signals:
    void sig_append_send_chat_msg(std::shared_ptr<TextChatData> msg);
    void screenshotTaken(const QPixmap &pixmap);
    void cancelled();
};

#endif // CHATPAGE_H
