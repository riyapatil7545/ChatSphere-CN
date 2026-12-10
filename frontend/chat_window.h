#pragma once
#include "../backend/tcp/client/tcp_client.h"  // keep first (Winsock)
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QWidget>
#include <thread>

class ChatWindow : public QWidget {
public:
    ChatWindow();
    ~ChatWindow() override;

private:
    void joinChat();
    void leaveChat();
    void sendMessage();
    void closeConnection();
    void setConnected(bool connected);
    void addLine(const QString& text);

    TcpClient client;
    std::thread receiver;   // waits for incoming messages
    int session = 0;        // ignores notices from old connections

    QLineEdit* nameInput;
    QLineEdit* messageInput;
    QPushButton* connectButton;
    QPushButton* sendButton;
    QLabel* statusLabel;
    QPlainTextEdit* history;
};