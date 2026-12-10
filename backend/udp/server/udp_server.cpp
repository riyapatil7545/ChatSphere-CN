#include "udp_server.h"
#include "../../common/network_utils.h"
#include <ws2tcpip.h>

UdpServer::~UdpServer() {
    stop();
}

bool UdpServer::start(unsigned short port) {
    stop();

    // 1. Create a UDP socket (SOCK_DGRAM instead of TCP's SOCK_STREAM)
    udpSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (udpSocket == INVALID_SOCKET) {
        error = socketError("socket");
        return false;
    }

    // 2. Choose the address: 127.0.0.1 and our port
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = htons(port);

    // 3. Bind. There is no listen() or accept() in UDP
    if (bind(udpSocket, (sockaddr*)&address, sizeof(address)) == SOCKET_ERROR) {
        error = socketError("bind");
        stop();
        return false;
    }

    datagrams = 0;
    if (onLog) onLog("UDP server started on 127.0.0.1:" + std::to_string(port));
    receiveThread = std::thread(&UdpServer::receiveLoop, this, udpSocket);
    return true;
}

// Waits for datagrams until the socket is closed
void UdpServer::receiveLoop(SOCKET s) {
    char buffer[1024];

    while (true) {
        sockaddr_in sender{};
        int senderSize = sizeof(sender);

        // Waits here; also tells us who sent the datagram
        int received = recvfrom(s, buffer, sizeof(buffer), 0,
                                (sockaddr*)&sender, &senderSize);
        if (received == SOCKET_ERROR) {
            // Windows can report this when an earlier reply found no listener
            if (WSAGetLastError() == WSAECONNRESET) continue;
            break;   // socket closed by stop()
        }

        std::string text(buffer, received);
        ++datagrams;

        char ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &sender.sin_addr, ip, sizeof(ip));
        if (onLog) {
            onLog("UDP datagram " + std::to_string(datagrams.load()) + " from " +
                  ip + ":" + std::to_string(ntohs(sender.sin_port)) + " - " + text);
        }

        // UDP does not acknowledge anything, so we send our own reply
        std::string reply = "ACK: " + text;
        sendto(s, reply.c_str(), static_cast<int>(reply.size()), 0,
               (sockaddr*)&sender, senderSize);
    }
}

void UdpServer::stop() {
    bool wasRunning = receiveThread.joinable();

    if (udpSocket != INVALID_SOCKET) {
        closesocket(udpSocket);   // makes recvfrom() fail, so the thread ends
        udpSocket = INVALID_SOCKET;
    }
    if (receiveThread.joinable()) receiveThread.join();

    if (wasRunning && onLog) onLog("UDP server stopped");
}

int UdpServer::datagramCount() const {
    return datagrams.load();
}

std::string UdpServer::lastError() const {
    return error;
}