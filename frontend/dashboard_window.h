#pragma once
#include "../backend/tcp/tcp_server.h"   // keep first (Winsock)
#include "../backend/udp/server/udp_server.h"
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QWidget>

class DashboardWindow : public QWidget {
public:
    DashboardWindow();
    ~DashboardWindow() override;

private:
    QLabel* createCard(const QString& title, QHBoxLayout* row);
    void toggleServer();
    void refresh();
    void addLog(const QString& text);

    TcpServer server;
    UdpServer udpServer;
    bool running = false;

    QLabel* statusValue;
    QLabel* clientValue;
    QLabel* messageValue;
    QLabel* udpValue;
    QPushButton* serverButton;
    QPlainTextEdit* logView;
};