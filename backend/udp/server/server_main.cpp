#include <iostream>
#include <string>
#include "../../common/network_utils.h"
#include "udp_server.h"

int main() {
    if (!startWinsock()) {
        std::cout << "Could not start Winsock\n";
        return 1;
    }

    {
        UdpServer server;
        server.onLog = [](const std::string& text) {
            std::cout << text << std::endl;
        };

        if (!server.start(54000)) {
            std::cout << server.lastError() << "\n";
        } else {
            std::cout << "Press Enter to stop the server." << std::endl;
            std::string unused;
            std::getline(std::cin, unused);
        }
    }

    stopWinsock();
    return 0;
}
