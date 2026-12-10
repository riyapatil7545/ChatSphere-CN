#include "tcp_server.h"
#include "../common/network_utils.h"

// Reads one message (ending in '\n') from a socket
static bool readLine(SOCKET s, std::string& buffer, std::string& line) {
    size_t end;
    while ((end = buffer.find('\n')) == std::string::npos) {
        char chunk[512];
        int received = recv(s, chunk, sizeof(chunk), 0);
        if (received <= 0) return false;
        buffer.append(chunk, received);
    }
    line = buffer.substr(0, end);
    buffer.erase(0, end + 1);
    return true;
}

// Sends one complete message to a socket
static void writeLine(SOCKET s, const std::string& text) {
    std::string data = text + "\n";
    int total = 0;
    int length = static_cast<int>(data.size());
    while (total < length) {
        int sent = send(s, data.c_str() + total, length - total, 0);
        if (sent == SOCKET_ERROR) return;
        total += sent;
    }
}

TcpServer::~TcpServer() {
    stop();
}

bool TcpServer::start(unsigned short port) {
    stop();
    listenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSocket == INVALID_SOCKET) {
        error = socketError("socket");
        return false;
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = htons(port);

    if (bind(listenSocket, (sockaddr*)&address, sizeof(address)) == SOCKET_ERROR) {
        error = socketError("bind");
        stop();
        return false;
    }
    if (listen(listenSocket, SOMAXCONN) == SOCKET_ERROR) {
        error = socketError("listen");
        stop();
        return false;
    }

    messages = 0;
    log("Server started on 127.0.0.1:" + std::to_string(port));
    acceptThread = std::thread(&TcpServer::acceptLoop, this, listenSocket);
    return true;
}

// Keeps accepting new clients until the server stops
void TcpServer::acceptLoop(SOCKET server) {
    while (true) {
        SOCKET client = accept(server, nullptr, nullptr);
        if (client == INVALID_SOCKET) break;
        {
            std::lock_guard<std::mutex> lock(clientsMutex);
            clients[client] = "";  // username not received yet
        }
        clientThreads.emplace_back(&TcpServer::handleClient, this, client);
    }
}

// Runs in a separate thread for each client
void TcpServer::handleClient(SOCKET client) {
    std::string buffer, line, name;

    while (readLine(client, buffer, line)) {
        if (name.empty()) {   // the first line is the username
            name = line.empty() ? "Guest" : line;
            {
                std::lock_guard<std::mutex> lock(clientsMutex);
                if (clients.count(client) == 0) return;  // server stopping
                clients[client] = name;
            }
            log(name + " connected (clients: " + std::to_string(clientCount()) + ")");
            broadcast("*** " + name + " joined the chat", client);
        } else {
            ++messages;
            log("Message " + std::to_string(messages.load()) + " from " + name + ": " + line);
            broadcast(name + ": " + line, client);
        }
    }

    {
        std::lock_guard<std::mutex> lock(clientsMutex);
        if (clients.erase(client) == 0) return;  // stop() already closed it
        closesocket(client);
    }
    if (!name.empty()) {
        log(name + " disconnected (clients: " + std::to_string(clientCount()) + ")");
        broadcast("*** " + name + " left the chat", client);
    }
}

// Forwards a message to everyone except the sender
void TcpServer::broadcast(const std::string& text, SOCKET sender) {
    std::lock_guard<std::mutex> lock(clientsMutex);
    for (const auto& [socket, name] : clients) {
        if (socket != sender && !name.empty()) writeLine(socket, text);
    }
}

void TcpServer::stop() {
    bool wasRunning = acceptThread.joinable();

    if (listenSocket != INVALID_SOCKET) {
        closesocket(listenSocket);
        listenSocket = INVALID_SOCKET;
    }
    if (acceptThread.joinable()) acceptThread.join();
    {
        std::lock_guard<std::mutex> lock(clientsMutex);
        for (const auto& entry : clients) {
            shutdown(entry.first, SD_BOTH);
            closesocket(entry.first);
        }
        clients.clear();
    }
    for (auto& t : clientThreads) t.join();
    clientThreads.clear();

    if (wasRunning) log("Server stopped");
}

int TcpServer::clientCount() {
    std::lock_guard<std::mutex> lock(clientsMutex);
    int count = 0;
    for (const auto& entry : clients) {
        if (!entry.second.empty()) ++count;
    }
    return count;
}

int TcpServer::messageCount() const {
    return messages.load();
}

std::string TcpServer::lastError() const {
    return error;
}

void TcpServer::log(const std::string& text) {
    std::lock_guard<std::mutex> lock(logMutex);
    if (onLog) onLog(text);
}