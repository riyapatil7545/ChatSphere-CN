#pragma once

#include <winsock2.h>
#include <atomic>
#include <functional>
#include <string>
#include <thread>

class UdpServer {
public:
    std::function<void(const std::string&)> onLog;

    ~UdpServer();
    bool start(unsigned short port);
    void stop();
    int datagramCount() const;
    std::string lastError() const;

private:
    void receiveLoop(SOCKET socket);

    SOCKET udpSocket = INVALID_SOCKET;
    std::string error;
    std::thread receiveThread;
    std::atomic<int> datagrams{0};
};
