#pragma once
#include <winsock2.h>
#include <atomic>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

class TcpServer {
public:
    std::function<void(const std::string&)> onLog;  // where log lines go

    ~TcpServer();
    bool start(unsigned short port);
    void stop();
    int clientCount();
    int messageCount() const;
    std::string lastError() const;

private:
    void acceptLoop(SOCKET server);
    void handleClient(SOCKET client);
    void broadcast(const std::string& text, SOCKET sender);
    void log(const std::string& text);

    SOCKET listenSocket = INVALID_SOCKET;
    std::string error;
    std::thread acceptThread;
    std::vector<std::thread> clientThreads;
    std::map<SOCKET, std::string> clients;  // socket -> username
    std::mutex clientsMutex;                // protects the client list
    std::mutex logMutex;                    // stops log lines mixing
    std::atomic<int> messages{0};
};