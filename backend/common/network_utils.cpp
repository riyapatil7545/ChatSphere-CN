#include "network_utils.h"

bool startWinsock() {
    WSADATA data;
    return WSAStartup(MAKEWORD(2, 2), &data) == 0;
}

void stopWinsock() {
    WSACleanup();
}

std::string socketError(const std::string& action) {
    return action + " failed (error " + std::to_string(WSAGetLastError()) + ")";
}