#include "dashboard_window.h"
#include <QFont>
#include <QFrame>
#include <QMetaObject>
#include <QTime>
#include <QTimer>
#include <QVBoxLayout>

DashboardWindow::DashboardWindow() {
    setWindowTitle("ChatSphere Server Dashboard");
    resize(900, 500);

    auto* cards = new QHBoxLayout;
    statusValue = createCard("Server Status", cards);
    clientValue = createCard("Connected Clients", cards);
    messageValue = createCard("Total Messages", cards);
    udpValue = createCard("UDP Datagrams", cards);

    serverButton = new QPushButton("Start Server");
    logView = new QPlainTextEdit;
    logView->setReadOnly(true);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(cards);
    layout->addWidget(serverButton);
    layout->addWidget(new QLabel("Activity Log"));
    layout->addWidget(logView);

    // Server threads report here; pass each line to the window's thread
    server.onLog = [this](const std::string& text) {
        QString message = QString::fromStdString(text);
        QMetaObject::invokeMethod(this, [this, message]() {
            addLog(message);
        }, Qt::QueuedConnection);
    };

    // The UDP server reports from its own thread, so it uses the same pattern
    udpServer.onLog = [this](const std::string& text) {
        QString message = QString::fromStdString(text);
        QMetaObject::invokeMethod(this, [this, message]() {
            addLog(message);
        }, Qt::QueuedConnection);
    };

    connect(serverButton, &QPushButton::clicked, this, [this]() { toggleServer(); });

    // Update the numbers twice a second
    auto* timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this]() { refresh(); });
    timer->start(500);

    refresh();
}

DashboardWindow::~DashboardWindow() {
    udpServer.stop();
    server.stop();
}

// Makes one card and returns the label that shows its value
QLabel* DashboardWindow::createCard(const QString& title, QHBoxLayout* row) {
    auto* card = new QFrame;
    card->setFrameShape(QFrame::StyledPanel);
    QPalette background = card->palette();
    background.setColor(QPalette::Window, QColor(32, 38, 72));
    card->setPalette(background);
    card->setAutoFillBackground(true);

    auto* value = new QLabel;
    QFont font = value->font();
    font.setPointSize(22);
    font.setBold(true);
    value->setFont(font);

    auto* layout = new QVBoxLayout(card);
    layout->addWidget(new QLabel(title));
    layout->addWidget(value);

    row->addWidget(card);
    return value;
}

void DashboardWindow::toggleServer() {
    if (running) {
        udpServer.stop();
        server.stop();
        running = false;
    } else if (!server.start(54000)) {
        addLog(QString::fromStdString(server.lastError()));
    } else if (!udpServer.start(54001)) {
        // UDP failed, so undo the TCP start and stay Offline
        addLog(QString::fromStdString(udpServer.lastError()));
        server.stop();
    } else {
        running = true;
    }
    refresh();
}

// Reads the real values from the servers
void DashboardWindow::refresh() {
    statusValue->setText(running ? "Online" : "Offline");
    QPalette colour = statusValue->palette();
    colour.setColor(QPalette::WindowText,
                    running ? QColor(80, 220, 140) : QColor(255, 100, 110));
    statusValue->setPalette(colour);

    clientValue->setText(QString::number(server.clientCount()));
    messageValue->setText(QString::number(server.messageCount()));
    udpValue->setText(QString::number(udpServer.datagramCount()));
    serverButton->setText(running ? "Stop Server" : "Start Server");
}

void DashboardWindow::addLog(const QString& text) {
    QString time = QTime::currentTime().toString("hh:mm:ss");
    logView->appendPlainText("[" + time + "] " + text);
}