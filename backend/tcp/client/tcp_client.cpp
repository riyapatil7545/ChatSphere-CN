#include "tcp_client.h"
#include "../../common/network_utils.h"
#include <ws2tcpip.h>

TcpClient::~TcpClient() {
    disconnect();
}

bool TcpClient::connectToServer(const std::string& ip, unsigned short port) {
    disconnect();

    // 1. Create a TCP socket
    clientSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (clientSocket == INVALID_SOCKET) {
        error = socketError("socket");
        return false;
    }

    // 2. Fill in the server's address
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    if (inet_pton(AF_INET, ip.c_str(), &address.sin_addr) != 1) {
        error = "Invalid IP address";
        disconnect();
        return false;
    }

    // 3. Connect to the server
    if (connect(clientSocket, (sockaddr*)&address, sizeof(address)) == SOCKET_ERROR) {
        error = socketError("connect");
        disconnect();
        return false;
    }
    return true;
}

bool TcpClient::sendLine(const std::string& text) {
    // TCP is a stream of bytes, so '\n' marks the end of each message
    std::string data = text + "\n";
    int total = 0;
    int length = static_cast<int>(data.size());

    while (total < length) {   // send() may send only part of the data
        int sent = send(clientSocket, data.c_str() + total, length - total, 0);
        if (sent == SOCKET_ERROR) {
            error = socketError("send");
            return false;
        }
        total += sent;
    }
    return true;
}

bool TcpClient::receiveLine(std::string& line) {
    size_t end;
    // Keep reading until we have a complete message
    while ((end = buffer.find('\n')) == std::string::npos) {
        char chunk[512];
        int received = recv(clientSocket, chunk, sizeof(chunk), 0);
        if (received <= 0) {
            error = "Connection closed";
            return false;
        }
        buffer.append(chunk, received);
    }
    line = buffer.substr(0, end);
    buffer.erase(0, end + 1);
    return true;
}

void TcpClient::disconnect() {
    if (clientSocket != INVALID_SOCKET) {
        closesocket(clientSocket);
        clientSocket = INVALID_SOCKET;
    }
    buffer.clear();
}

std::string TcpClient::lastError() const {
    return error;
}
void TcpClient::finishSending() {
    if (clientSocket != INVALID_SOCKET) shutdown(clientSocket, SD_SEND);
}