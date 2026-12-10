#include <iostream>
#include <string>
#include <ws2tcpip.h>
#include "../../common/network_utils.h"

int main() {
    if (!startWinsock()) {
        std::cout << "Could not start Winsock\n";
        return 1;
    }

    // 1. Create a UDP socket (no connect() needed)
    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == INVALID_SOCKET) {
        std::cout << socketError("socket") << "\n";
        stopWinsock();
        return 1;
    }

    // 2. Don't wait forever if no reply comes (UDP delivery is not guaranteed)
    DWORD timeoutMs = 3000;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeoutMs, sizeof(timeoutMs));

    // 3. The server's address
    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(54001);
    inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);

    // 4. Send one datagram
    std::string message = "Hello";
    if (sendto(s, message.c_str(), static_cast<int>(message.size()), 0,
               (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        std::cout << socketError("sendto") << "\n";
    } else {
        std::cout << "Sent: " << message << std::endl;

        // 5. Wait for the server's reply
        char buffer[1024];
        int received = recvfrom(s, buffer, sizeof(buffer), 0, nullptr, nullptr);
        if (received == SOCKET_ERROR) {
            if (WSAGetLastError() == WSAETIMEDOUT)
                std::cout << "No reply within 3 seconds (is the UDP server running?)\n";
            else
                std::cout << socketError("recvfrom") << "\n";
        } else {
            std::cout << "Reply: " << std::string(buffer, received) << std::endl;
        }
    }

    closesocket(s);
    stopWinsock();
    return 0;
}