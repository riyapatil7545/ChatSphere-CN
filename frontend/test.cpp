#include <winsock2.h>
#include <iostream>

int main() {
    WSADATA data;

    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) {
        std::cout << "Winsock failed to start\n";
        return 1;
    }

    std::cout << "Compiler and Winsock are working!\n";

    WSACleanup();
    return 0;
}