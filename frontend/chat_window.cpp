#include "chat_window.h"
#include <QHBoxLayout>
#include <QMetaObject>
#include <QTime>
#include <QVBoxLayout>

ChatWindow::ChatWindow() {
    setWindowTitle("ChatSphere Client");
    resize(500, 550);

    // Create the widgets
    nameInput = new QLineEdit;
    nameInput->setPlaceholderText("Enter username");
    connectButton = new QPushButton("Connect");
    statusLabel = new QLabel;
    history = new QPlainTextEdit;
    history->setReadOnly(true);
    messageInput = new QLineEdit;
    messageInput->setPlaceholderText("Type a message");
    sendButton = new QPushButton("Send");

    // Arrange them
    auto* top = new QHBoxLayout;
    top->addWidget(nameInput);
    top->addWidget(connectButton);

    auto* bottom = new QHBoxLayout;
    bottom->addWidget(messageInput);
    bottom->addWidget(sendButton);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(top);
    layout->addWidget(statusLabel);
    layout->addWidget(history);
    layout->addLayout(bottom);

    // Say what happens on clicks and the Enter key
    connect(connectButton, &QPushButton::clicked, this, [this]() {
        if (receiver.joinable()) leaveChat();
        else joinChat();
    });
    connect(nameInput, &QLineEdit::returnPressed, this, [this]() { joinChat(); });
    connect(sendButton, &QPushButton::clicked, this, [this]() { sendMessage(); });
    connect(messageInput, &QLineEdit::returnPressed, this, [this]() { sendMessage(); });

    setConnected(false);
}

ChatWindow::~ChatWindow() {
    closeConnection();
}

void ChatWindow::joinChat() {
    QString name = nameInput->text().trimmed();
    if (name.isEmpty()) {
        statusLabel->setText("Please enter a username");
        return;
    }
    if (!client.connectToServer("127.0.0.1", 54000) ||
        !client.sendLine(name.toStdString())) {
        statusLabel->setText(QString::fromStdString(client.lastError()));
        return;
    }
    setConnected(true);
    addLine("Connected as " + name);

    int id = ++session;
    receiver = std::thread([this, id]() {
        std::string line;
        while (client.receiveLine(line)) {
            QString message = QString::fromStdString(line);
            // Only the main thread may change the window, so hand it over
            QMetaObject::invokeMethod(this, [this, message]() {
                addLine(message);
            }, Qt::QueuedConnection);
        }
        QMetaObject::invokeMethod(this, [this, id]() {
            if (id == session) leaveChat();   // the server closed
        }, Qt::QueuedConnection);
    });
}

void ChatWindow::leaveChat() {
    closeConnection();
    setConnected(false);
    addLine("Disconnected");
}

void ChatWindow::closeConnection() {
    if (!receiver.joinable()) return;
    ++session;
    client.finishSending();
    receiver.join();
    client.disconnect();
}

void ChatWindow::sendMessage() {
    QString text = messageInput->text().trimmed();
    if (text.isEmpty() || !receiver.joinable()) return;

    if (client.sendLine(text.toStdString())) {
        addLine("You: " + text);
        messageInput->clear();
    } else {
        addLine("Message could not be sent");
    }
}

void ChatWindow::setConnected(bool connected) {
    nameInput->setEnabled(!connected);
    messageInput->setEnabled(connected);
    sendButton->setEnabled(connected);
    connectButton->setText(connected ? "Disconnect" : "Connect");
    statusLabel->setText(connected ? "Online" : "Offline");
}

void ChatWindow::addLine(const QString& text) {
    QString time = QTime::currentTime().toString("hh:mm");
    history->appendPlainText("[" + time + "] " + text);
}