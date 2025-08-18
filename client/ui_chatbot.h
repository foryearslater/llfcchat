/********************************************************************************
** Form generated from reading UI file 'chatbot.ui'
**
** Created by: Qt User Interface Compiler version 5.12.4
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_CHATBOT_H
#define UI_CHATBOT_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QTextEdit>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_ChatBot
{
public:
    QVBoxLayout *verticalLayout;
    QTextEdit *chatArea;
    QLineEdit *userInput;
    QPushButton *sendButton;

    void setupUi(QWidget *ChatBot)
    {
        if (ChatBot->objectName().isEmpty())
            ChatBot->setObjectName(QString::fromUtf8("ChatBot"));
        ChatBot->resize(400, 300);
        verticalLayout = new QVBoxLayout(ChatBot);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        chatArea = new QTextEdit(ChatBot);
        chatArea->setObjectName(QString::fromUtf8("chatArea"));
        chatArea->setReadOnly(true);

        verticalLayout->addWidget(chatArea);

        userInput = new QLineEdit(ChatBot);
        userInput->setObjectName(QString::fromUtf8("userInput"));

        verticalLayout->addWidget(userInput);

        sendButton = new QPushButton(ChatBot);
        sendButton->setObjectName(QString::fromUtf8("sendButton"));

        verticalLayout->addWidget(sendButton);


        retranslateUi(ChatBot);

        QMetaObject::connectSlotsByName(ChatBot);
    } // setupUi

    void retranslateUi(QWidget *ChatBot)
    {
        ChatBot->setWindowTitle(QApplication::translate("ChatBot", "ChatBot", nullptr));
        chatArea->setPlaceholderText(QApplication::translate("ChatBot", "\350\201\212\345\244\251\350\256\260\345\275\225\346\230\276\347\244\272\345\214\272", nullptr));
        userInput->setPlaceholderText(QApplication::translate("ChatBot", "\350\257\267\350\276\223\345\205\245\346\266\210\346\201\257...", nullptr));
        sendButton->setText(QApplication::translate("ChatBot", "\345\217\221\351\200\201", nullptr));
    } // retranslateUi

};

namespace Ui {
    class ChatBot: public Ui_ChatBot {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_CHATBOT_H
