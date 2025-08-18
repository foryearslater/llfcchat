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
#include <QWidget>
#include <QPixmap>
#include <QMessageBox>
#include <QScreen>
#include <QGuiApplication>
#include <QFileDialog>
#include <QMessageBox>
#include <QStandardPaths>
#include <QSqlError>
#include "anotationtoolbar.h"
#include "ScreenshotWidget.h"
#include <QDesktopServices>
#include <windows.h>
#include <io.h>
#include <QThread>
#include <QString>
#include <string>
#include <iostream>
QString ChatPage::g_fileName = "";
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
    connect(ui->screen, &QPushButton::clicked, this, &ChatPage::onScreenshotAction);
    connect(ui->send, &QPushButton::clicked, this, &ChatPage::on_send_btn_clicked);
    connect(ui->receive, &QPushButton::clicked, this, &ChatPage::on_file_revi_btn_clicked);
    connect(ui->send, &QPushButton::clicked, this, &ChatPage::on_file_send_btn_clicked);
    connect(ui->hisbtn, &QPushButton::clicked, this, &ChatPage::showHistory);
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setMouseTracking(true);

    QScreen *screen = QGuiApplication::primaryScreen();
    this->screen = screen->grabWindow(0);
    resize(screen->size());
   initDatabase();
}

QPixmap scaleImage(const QPixmap &original, int maxWidth, int maxHeight)
{
    int originalWidth = original.width();
    int originalHeight = original.height();

    double widthRatio = static_cast<double>(maxWidth) / originalWidth;
    double heightRatio = static_cast<double>(maxHeight) / originalHeight;
    double scaleFactor = qMin(widthRatio, heightRatio);

    int targetWidth = qRound(originalWidth * scaleFactor);
    int targetHeight = qRound(originalHeight * scaleFactor);

    return original.scaled(
        targetWidth,
        targetHeight,
        Qt::KeepAspectRatio,
        Qt::SmoothTransformation
    );
}
ChatPage::~ChatPage()
{
    delete ui;
}

void ChatPage::SetUserInfo(std::shared_ptr<UserInfo> user_info)
{
    _user_info = user_info;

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
        qDebug() << "Test for info : " <<msg->_msg_content << "!!!!!\n";
        QString Str = msg->_msg_content;
        std::string s = Str.toStdString();
        if(s[0]=='[') {

            size_t pos = s.find(']');

            if (pos != std::string::npos && pos + 1 < s.size()) {
                std::string filename = s.substr(pos + 1);
                g_fileName = QString::fromStdString(filename);
                std::cout << "提取文件名: " << filename << std::endl;  // 输出: 1.txt
            } else {
                std::cerr << "无效格式" << std::endl;
            }
        }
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
        QString Str = msg->_msg_content;
        std::string s = Str.toStdString();
        if(s[0]=='[') {

            size_t pos = s.find(']');

            if (pos != std::string::npos && pos + 1 < s.size()) {
                std::string filename = s.substr(pos + 1);
                g_fileName = QString::fromStdString(filename);
                std::cout << "提取文件名: " << filename << std::endl;  // 输出: 1.txt


            } else {
                std::cerr << "无效格式" << std::endl;
            }
        }
        pChatItem->setUserName(friend_info->_name);
        pChatItem->setUserIcon(QPixmap(friend_info->_icon));
        QWidget* pBubble = new TextBubble(role, msg->_msg_content);
        qDebug() << "Test for info : " <<msg->_msg_content << "!!!!!\n";
        pChatItem->setWidget(pBubble);
        ui->chat_data_list->appendChatItem(pChatItem);
    }
}

void ChatPage::on_file_send_btn_clicked()
{

    QString localFilePath = QFileDialog::getOpenFileName(
        this,
        tr("选择要发送的文件"),
        QDir::homePath(),
        tr("所有文件 (*.*)")
    );
    if (localFilePath.isEmpty()) {
        QMessageBox::warning(this, "警告", "未选择文件");
        return;
    }


    QFileInfo fileInfo(localFilePath);
    g_fileName = fileInfo.fileName();

    // 3. 配置共享路径参数
    const QString remotePath = "\\\\192.168.9.104\\filesystem";
    const QString remoteFilePath = remotePath + "\\" + g_fileName;
    const QString username = "86178";
    const QString password = "chenziye0926";


    QProcess netUseProcess;
    QStringList netUseArgs;
    netUseArgs << "/c"
              << "net" << "use" << remotePath
              << "/user:" + username << password
              << "/persistent:no"
              << "/y"; // 强制覆盖现有连接
    netUseProcess.start("cmd", netUseArgs);
    if (!netUseProcess.waitForFinished(5000)) {
        QMessageBox::critical(this, "错误", "共享文件夹连接超时");
        return;
    }
    if (netUseProcess.exitCode() != 0) {
        QString error = QString::fromLocal8Bit(netUseProcess.readAllStandardError());
        QMessageBox::critical(this, "连接错误", "网络连接失败：\n" + error);
        return;
    }


    QFile sourceFile(localFilePath);
    if (!sourceFile.exists()) {
        QMessageBox::critical(this, "错误", "本地文件不存在");
        return;
    }


    QFile destFile(remoteFilePath);
    if (destFile.exists()) {
        QMessageBox::StandardButton reply;
        reply = QMessageBox::question(this, "文件存在",
                    "目标文件已存在，是否覆盖？",
                    QMessageBox::Yes | QMessageBox::No);
        if (reply == QMessageBox::No) return;
    }


    if (!sourceFile.copy(remoteFilePath)) {
        QMessageBox::critical(this, "错误",
            QString("文件复制失败：%1").arg(sourceFile.errorString()));
        return;
    }


    auto self_info = UserMgr::GetInstance()->GetUserInfo();
    auto fileMsg = std::make_shared<TextChatData>(
        QUuid::createUuid().toString(),
        QString("[发送文件]%1").arg(g_fileName),
        self_info->_uid,
        _user_info->_uid
    );
    QString  file_ms = QString("[发送文件]%1").arg(g_fileName);
    ui->chatEdit->append(file_ms);
    this->on_send_btn_clicked();
    //AppendChatMsg(fileMsg);


    QProcess::execute("cmd", QStringList() << "/c" << "net use" << remotePath << "/delete");
}

void ChatPage::on_file_revi_btn_clicked() {
     // 步骤1：检查文件名
    if (g_fileName.isEmpty()) {
        QMessageBox::warning(this, "提示", "没有待接收的文件");
        return;
    }


    QString saveDir = QFileDialog::getExistingDirectory(
        this, "选择保存位置", QStandardPaths::writableLocation(QStandardPaths::DownloadLocation),
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks
    );
    if (saveDir.isEmpty()) {
        QMessageBox::information(this, "提示", "已取消保存操作");
        return;
    }


//    QDir dir(saveDir);
//    QFileInfoList files = dir.entryInfoList(QDir::Files | QDir::NoDotAndDotDot, QDir::Time);
//    if (!files.isEmpty()) {
//        QString latestFile = files.first().fileName();
//        QMessageBox::information(this, "最新文件", QString("检测到最新文件：\n%1").arg(latestFile));
//    }


    const QString remotePath = "\\\\192.168.9.104\\filesystem";
    const QString remoteFilePath = QDir::toNativeSeparators(remotePath + QDir::separator() + g_fileName);
    const QString localFilePath = QDir::toNativeSeparators(saveDir + QDir::separator() + g_fileName);
    const QString username = "86178";
    const QString password = "chenziye0926";


    QDir localDir(saveDir);
    if (!localDir.exists() && !localDir.mkpath(".")) {
        QMessageBox::critical(this, "错误", QString("无法创建目录：\n%1").arg(saveDir));
        return;
    }


    bool networkMapped = false;
    for (int retry = 0; retry < 3; ++retry) {
        QProcess netUseProcess;
        QStringList netUseArgs;
        netUseArgs << "/c" << "net" << "use" << remotePath
                  << "/user:" + username << password << "/persistent:no" << "/y";
        netUseProcess.start("cmd", netUseArgs);
        if (netUseProcess.waitForFinished(5000) && netUseProcess.exitCode() == 0) {
            networkMapped = true;
            break;
        }
        QThread::msleep(1000);
    }
    if (!networkMapped) {
        QMessageBox::critical(this, "连接失败", "无法连接共享文件夹");
        return;
    }


    QFile srcFile(remoteFilePath);
    QFile destFile(localFilePath);

    if (!srcFile.open(QIODevice::ReadOnly) || !destFile.open(QIODevice::WriteOnly)) {
        QMessageBox::critical(this, "错误", "文件打开失败");
        return;
    }

    const qint64 bufferSize = 1024 * 1024; // 1MB
    char buffer[bufferSize];
    qint64 totalBytes = srcFile.size();
    qint64 bytesCopied = 0;

    while (!srcFile.atEnd()) {
        qint64 readBytes = srcFile.read(buffer, bufferSize);
        destFile.write(buffer, readBytes);
        bytesCopied += readBytes;

        qDebug() << "进度：" << (bytesCopied * 100 / totalBytes) << "%";
    }

    srcFile.close();
    destFile.close();


    if (!_recentFiles.contains(localFilePath)) {
        _recentFiles.prepend(localFilePath);
        if (_recentFiles.size() > 5) _recentFiles.removeLast();
    }


    QDesktopServices::openUrl(QUrl::fromLocalFile(saveDir));
    QMessageBox::information(this, "完成",
        QString("文件已保存到：\n%1\n大小：%2 MB")
            .arg(localFilePath)
            .arg(QFileInfo(localFilePath).size()/1024.0/1024.0, 0, 'f', 2));
}
void ChatPage::paintEvent(QPaintEvent *event)
{
    QStyleOption opt;
    opt.init(this);
    QPainter p(this);
    style()->drawPrimitive(QStyle::PE_Widget, &opt, &p, this);
}

void ChatPage::onScreenshotAction()
{
    ScreenshotWidget *selector = new ScreenshotWidget();
    connect(selector, &ScreenshotWidget::screenshotCaptured, this, [this](const QPixmap &img) {
        AnnotationToolbar *annotator = new AnnotationToolbar(img);
        connect(annotator, &AnnotationToolbar::annotationFinished, this, [this](const QPixmap &result) {

            QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss");
            QString defaultPath = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation)
                                 + "/Screenshot_" + timestamp + ".png";


            QString fileName = QFileDialog::getSaveFileName(
                this,
                tr("保存截图"),
                defaultPath,
                tr("PNG图像 (*.png);;JPEG图像 (*.jpg *.jpeg)")
            );

            if (!fileName.isEmpty()) {

                QString suffix = QFileInfo(fileName).suffix().toLower();
                if (suffix != "png" && suffix != "jpg" && suffix != "jpeg") {
                    fileName += ".png";
                    suffix = "png";
                }


                const int MAX_WIDTH = 1920;   // 最大宽度
                const int MAX_HEIGHT = 1080;  // 最大高度
                const int JPEG_QUALITY = 90;  // JPEG保存质量


                QSize originalSize = result.size();
                double widthRatio = static_cast<double>(MAX_WIDTH) / originalSize.width();
                double heightRatio = static_cast<double>(MAX_HEIGHT) / originalSize.height();
                double scaleFactor = qMin(qMin(widthRatio, heightRatio), 1.0); // 只缩小不放大


                QSize targetSize(
                    qRound(originalSize.width() * scaleFactor),
                    qRound(originalSize.height() * scaleFactor)
                );
                QPixmap scaledImage = result.scaled(
                    targetSize,
                    Qt::KeepAspectRatio,
                    Qt::SmoothTransformation
                );


                if (scaledImage.isNull()) {
                    QMessageBox::critical(
                        this,
                        tr("错误"),
                        tr("图片缩放失败，请检查原始图片有效性")
                    );
                    return;
                }


                QFileInfo fileInfo(fileName);
                QDir().mkpath(fileInfo.absolutePath());


                bool saveResult = false;
                if (suffix == "jpg" || suffix == "jpeg") {
                    saveResult = scaledImage.save(fileName, "JPEG", JPEG_QUALITY);
                } else {
                    saveResult = scaledImage.save(fileName, "PNG");
                }


                if (saveResult) {
                    QMessageBox::information(
                        this,
                        tr("保存成功"),
                        tr("文件信息：\n"
                           "路径：%1\n"
                           "原始尺寸：%2x%3\n"
                           "保存尺寸：%4x%5")
                            .arg(fileName)
                            .arg(originalSize.width())
                            .arg(originalSize.height())
                            .arg(scaledImage.width())
                            .arg(scaledImage.height())
                    );
                } else {
                    QMessageBox::critical(
                        this,
                        tr("错误"),
                        tr("保存失败，可能原因：\n"
                           "1. 文件路径不可写\n"
                           "2. 磁盘空间不足\n"
                           "3. 文件被其他程序占用")
                    );
                }
            }
        });
        annotator->show();
    });
    selector->showFullScreen();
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
            saveMessage(user_info->_name, msgList[i].content);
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
            saveMessage(_user_info->_name, msgList[i].content);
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

void ChatPage::initDatabase()
{
    qDebug() << "可用驱动：" << QSqlDatabase::drivers();

    if (!QSqlDatabase::isDriverAvailable("QODBC")) {
        QMessageBox::critical(this, "驱动错误", "QODBC驱动未加载");
        return;
    }

    _db = QSqlDatabase::addDatabase("QODBC", "llfc_connection");

    // 方式2：直接连接字符串
    QString dsn = "DRIVER={MySQL ODBC 8.0 ANSI Driver};"
                  "SERVER=127.0.0.1;"
                  "PORT=3308;"
                  "DATABASE=llfcmysql;"
                  "USER=root;"
                  "PASSWORD=123456;"
                  "OPTION=3;"
                   "CHARSET=utf8mb4;";00
            ;
    _db.setDatabaseName(dsn);
    if (!_db.open()) {
            qDebug() << "数据库连接失败: " << _db.lastError().text();
            QMessageBox::critical(this, "数据库连接失败", "数据库连接失败: " + _db.lastError().text());
            return;
        }
    else{
          qDebug() << "数据库连接: ";
           qDebug() << "数据库连接: ";
            qDebug() << "数据库连接: ";
             qDebug() << "数据库连接: ";
              qDebug() << "数据库连接: ";
    }
}

void ChatPage::saveMessage(const QString& sender, const QString& message)
{
    QSqlQuery query(_db);
    query.prepare("INSERT INTO chat (name, word) VALUES (:name, :word)");
    query.bindValue(":name", sender);
    query.bindValue(":word", message);

    if (!query.exec()) {
        qDebug() << "连接失败: " ;
         qDebug() << "连接失败: " ;
          qDebug() << "连接失败: " ;
           qDebug() << "连接失败: " ;
            qDebug() << "连接失败: " ;
    }
}
void ChatPage::showHistory()
{

    auto self_info = UserMgr::GetInstance()->GetUserInfo();
    if (!self_info || !_user_info) {
        QMessageBox::warning(this, "错误", "用户信息未加载");
        return;
    }
    QString self_name = self_info->_name;
    QString other_name = _user_info->_name;

    QDialog *historyDialog = new QDialog(this);
    QVBoxLayout *layout = new QVBoxLayout;
    QTextEdit *textEdit = new QTextEdit;


    if (!_db.isValid() || !_db.isOpen()) {
        qDebug() << "数据库未连接或无效";
        QMessageBox::critical(this, "错误", "数据库未连接");
        return;
    }
    QSqlQuery query(_db);
    query.prepare(
        "SELECT name, word "
        "FROM chat "
        "WHERE name = ? OR name = ? "
    );
    query.addBindValue(self_name);
    query.addBindValue(other_name);

    if (!query.exec()) {
        qDebug() << "查询失败：" << query.lastError().text();
        QMessageBox::critical(this, "错误", "加载历史记录失败");
        return;
    }
    while (query.next()) {
        QString name = query.value("name").toString();
        QString word = query.value("word").toString();
        QString record = QString("%1: %2").arg(name, word);
        textEdit->setTextColor(name == self_name ? QColor(Qt::blue) : QColor(Qt::darkGreen));
        textEdit->append(record);
    }

     layout->addWidget(textEdit);
     historyDialog->setLayout(layout);
     historyDialog->resize(600, 500);
     historyDialog->setWindowTitle("聊天记录 - " + other_name);
     historyDialog->exec();
}
