#pragma once
#include <winsock2.h>
#include <string>

class TcpClient {
public:
    ~TcpClient();
    bool connectToServer(const std::string& ip, unsigned short port);
    bool sendLine(const std::string& text);   // send one message
    bool receiveLine(std::string& line);      // wait for one message
    void disconnect();
    void finishSending();
    std::string lastError() const;

private:
    SOCKET clientSocket = INVALID_SOCKET;
    std::string buffer;   // received data not yet used
    std::string error;
};