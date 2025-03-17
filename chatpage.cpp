#include "chatpage.h"
#include "ui_chatpage.h"
#include <QStyleOption>
#include <QPainter>
#include "ChatItemBase.h"
#include "TextBubble.h"
#include "PictureBubble.h"
#include "applyfrienditem.h"
#include "usermgr.h"
#include <QJsonArray>
#include <QJsonObject>
#include "tcpmgr.h"
#include <QUuid>
#include <QMessageBox>
#include <QProcess>
#include <QFileDialog>

ChatPage::ChatPage(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::ChatPage)
{
    ui->setupUi(this);

    // 设置按钮样式
    ui->receive_btn->SetState("normal", "hover", "press");
    ui->send_btn->SetState("normal", "hover", "press");

    // 设置图标样式
    ui->emo_lb->SetState("normal", "hover", "press", "normal", "hover", "press");
    ui->file_lb->SetState("normal", "hover", "press", "normal", "hover", "press");

    // 连接信号与槽
    connect(ui->screen, &QPushButton::clicked, this, &ChatPage::on_ScreenshotButton_clicked);
    connect(ui->send, &QPushButton::clicked, this, &ChatPage::on_send_btn_clicked);
    connect(ui->receive, &QPushButton::clicked, this, &ChatPage::on_receive_btn_clicked);
    connect(ui->send, &QPushButton::clicked, this, &ChatPage::on_file_send_btn_clicked);
}

ChatPage::~ChatPage()
{
    delete ui;
}

void ChatPage::SetUserInfo(std::shared_ptr<UserInfo> user_info)
{
    _user_info = user_info;
    // 设置 UI 界面
    ui->title_lb->setText(_user_info->_name);
    ui->chat_data_list->removeAllItem();
    for (auto &msg : user_info->_chat_msgs) {
        AppendChatMsg(msg);
    }
}

void ChatPage::AppendChatMsg(std::shared_ptr<TextChatData> msg)
{
    auto self_info = UserMgr::GetInstance()->GetUserInfo();
    ChatRole role;

    if (msg->_from_uid == self_info->_uid) {
        role = ChatRole::Self;
        ChatItemBase* pChatItem = new ChatItemBase(role);
        pChatItem->setUserName(self_info->_name);
        pChatItem->setUserIcon(QPixmap(self_info->_icon));
        QWidget* pBubble = new TextBubble(role, msg->_msg_content);
        pChatItem->setWidget(pBubble);
        ui->chat_data_list->appendChatItem(pChatItem);
    }
    else {
        role = ChatRole::Other;
        ChatItemBase* pChatItem = new ChatItemBase(role);
        auto friend_info = UserMgr::GetInstance()->GetFriendById(msg->_from_uid);
        if (friend_info == nullptr) {
            return;
        }
        pChatItem->setUserName(friend_info->_name);
        pChatItem->setUserIcon(QPixmap(friend_info->_icon));
        QWidget* pBubble = new TextBubble(role, msg->_msg_content);
        pChatItem->setWidget(pBubble);
        ui->chat_data_list->appendChatItem(pChatItem);
    }
}

void ChatPage::on_file_send_btn_clicked()
{
    // 目标文件路径（需共享的文件所在位置）
    QString filePath = "C:\\Users\\26459\\Desktop\\Simulink.txt";
    // 要共享的目录（一般共享文件夹，而非单个文件）
    QString sharePath = "C:\\Users\\26459\\Desktop";
    // 共享名称
    QString shareName = "ShenKe";

    // 构造 PowerShell 命令，通过 New-SmbShare 分享指定目录
    QString psCmd = "New-SmbShare -Name " + shareName +
                    " -Path '" + sharePath +
                    "' -FullAccess \"Everyone\"";

    // 启动 PowerShell 运行该命令
    QProcess psProcess;
    psProcess.start("powershell", QStringList() << "-Command" << psCmd);
    psProcess.waitForFinished();
    QString psOutput = psProcess.readAllStandardOutput();
    qDebug() << "PowerShell output:" << psOutput;

    // 弹出提示框告知用户分享已启动
    QMessageBox::information(this, "文件分享", "已在 PowerShell 中分享文件夹：\n" + sharePath);
}

void ChatPage::on_file_revi_btn_clicked()
{
    // 定义远程共享文件夹地址
    QString remoteShare = "\\\\192.168.140.165\\ShenKe";
    // 本地目标目录，用于接收文件
    QString localFolder = "C:\\Users\\26459\\Desktop";
    // 要接收的文件名
    QString fileName = "Simulink.txt";

    // 构造 robocopy 命令
    QString robocopyCmd = "robocopy " + remoteShare + " " + localFolder +
                           " " + fileName +
                           " /USER:1942477812@qq.com /PASSWORD:cls040109";

    // 使用 QProcess 执行 cmd 命令行中的 robocopy 命令
    QProcess robocopyProcess;
    robocopyProcess.start("cmd", QStringList() << "/c" << robocopyCmd);
    robocopyProcess.waitForFinished();
    QString robocopyOutput = robocopyProcess.readAllStandardOutput();
    qDebug() << "robocopy output:" << robocopyOutput;

    // 弹出提示框告知用户文件接收完成
    QMessageBox::information(this, "文件接收", "文件已成功接收至：\n" + localFolder);
}

void ChatPage::paintEvent(QPaintEvent *event)
{
    QStyleOption opt;
    opt.init(this);
    QPainter p(this);
    style()->drawPrimitive(QStyle::PE_Widget, &opt, &p, this);
}

void ChatPage::on_ScreenshotButton_clicked()
{
    bool isSelecting = true;
    QPoint startPos;
    QRect selectionRect;

    this->setCursor(Qt::CrossCursor);

    connect(this, &ChatPage::mousePressEvent, [&](QMouseEvent *event){
        if (isSelecting) {
            startPos = event->pos();
            selectionRect = QRect(startPos, QSize());
        }
    });

    connect(this, &ChatPage::mouseMoveEvent, [&](QMouseEvent *event){
        if (isSelecting) {
            selectionRect = QRect(startPos, event->pos()).normalized();
            update();
        }
    });

    connect(this, &ChatPage::mouseReleaseEvent, [&](QMouseEvent *event){
        if (isSelecting) {
            isSelecting = false;
            update();

            QPixmap screenshot = this->grab(selectionRect);
            QString fileName = QFileDialog::getSaveFileName(this, tr("Save Screenshot"), "", tr("Images (*.png *.xpm *.jpg)"));
            if (!fileName.isEmpty()) {
                screenshot.save(fileName);
            }

            this->setCursor(Qt::ArrowCursor);
        }
    });
}

void ChatPage::on_send_btn_clicked()
{
    if (_user_info == nullptr) {
        qDebug() << "friend_info is empty";
        return;
    }

    auto user_info = UserMgr::GetInstance()->GetUserInfo();
    auto pTextEdit = ui->chatEdit;
    ChatRole role = ChatRole::Self;
    QString userName = user_info->_name;
    QString userIcon = user_info->_icon;

    const QVector<MsgInfo>& msgList = pTextEdit->getMsgList();
    QJsonObject textObj;
    QJsonArray textArray;
    int txt_size = 0;

    for (int i = 0; i < msgList.size(); ++i)
    {
        if (msgList[i].content.length() > 1024) {
            continue;
        }

        QString type = msgList[i].msgFlag;
        ChatItemBase *pChatItem = new ChatItemBase(role);
        pChatItem->setUserName(userName);
        pChatItem->setUserIcon(QPixmap(userIcon));
        QWidget *pBubble = nullptr;

        if (type == "text")
        {
            QUuid uuid = QUuid::createUuid();
            QString uuidString = uuid.toString();

            pBubble = new TextBubble(role, msgList[i].content);
            if (txt_size + msgList[i].content.length() > 1024) {
                textObj["fromuid"] = user_info->_uid;
                textObj["touid"] = _user_info->_uid;
                textObj["text_array"] = textArray;
                QJsonDocument doc(textObj);
                QByteArray jsonData = doc.toJson(QJsonDocument::Compact);
                emit TcpMgr::GetInstance()->sig_send_data(ReqId::ID_TEXT_CHAT_MSG_REQ, jsonData);

                txt_size = 0;
                textArray = QJsonArray();
                textObj = QJsonObject();
            }

            txt_size += msgList[i].content.length();
            QJsonObject obj;
            QByteArray utf8Message = msgList[i].content.toUtf8();
            obj["content"] = QString::fromUtf8(utf8Message);
            obj["msgid"] = uuidString;
            textArray.append(obj);

            auto txt_msg = std::make_shared<TextChatData>(uuidString, obj["content"].toString(),
                user_info->_uid, _user_info->_uid);
            emit sig_append_send_chat_msg(txt_msg);
        }
        else if (type == "image")
        {
            pBubble = new PictureBubble(QPixmap(msgList[i].content), role);
        }
        else if (type == "file")
        {
            // Handle file type
        }

        if (pBubble != nullptr)
        {
            pChatItem->setWidget(pBubble);
            ui->chat_data_list->appendChatItem(pChatItem);
        }
    }

    textObj["text_array"] = textArray;
    textObj["fromuid"] = user_info->_uid;
    textObj["touid"] = _user_info->_uid;
    QJsonDocument doc(textObj);
    QByteArray jsonData = doc.toJson(QJsonDocument::Compact);
    emit TcpMgr::GetInstance()->sig_send_data(ReqId::ID_TEXT_CHAT_MSG_REQ, jsonData);
}

void ChatPage::on_receive_btn_clicked()
{
    auto pTextEdit = ui->chatEdit;
    ChatRole role = ChatRole::Other;
    QString userName = _user_info->_name;
    QString userIcon = _user_info->_icon;

    const QVector<MsgInfo>& msgList = pTextEdit->getMsgList();
    for (int i = 0; i < msgList.size(); ++i)
    {
        QString type = msgList[i].msgFlag;
        ChatItemBase *pChatItem = new ChatItemBase(role);
        pChatItem->setUserName(userName);
        pChatItem->setUserIcon(QPixmap(userIcon));
        QWidget *pBubble = nullptr;

        if (type == "text")
        {
            pBubble = new TextBubble(role, msgList[i].content);
        }
        else if (type == "image")
        {
            pBubble = new PictureBubble(QPixmap(msgList[i].content), role);
        }
        else if (type == "file")
        {
            // Handle file type
        }

        if (pBubble != nullptr)
        {
            pChatItem->setWidget(pBubble);
            ui->chat_data_list->appendChatItem(pChatItem);
        }
    }
}

void ChatPage::clearItems()
{
    ui->chat_data_list->removeAllItem();
}
