#include <atomic>
#include <iostream>
#include <string>
#include <thread>
#include "common/network_utils.h"
#include "tcp_client.h"

int main() {
    if (!startWinsock()) {
        std::cout << "Could not start Winsock\n";
        return 1;
    }
    {
        TcpClient client;
        std::string name;
        std::cout << "Enter username: ";
        std::getline(std::cin, name);

        if (!client.connectToServer("127.0.0.1", 54000) || !client.sendLine(name)) {
            std::cout << client.lastError() << "\n";
        } else {
            std::cout << "Connected! Type a message, or /quit to leave." << std::endl;
            std::atomic<bool> connected{true};

            // This thread receives while the main thread reads your typing
            std::thread receiver([&]() {
                std::string line;
                while (client.receiveLine(line)) std::cout << line << std::endl;
                connected = false;
                std::cout << "Disconnected. (Press Enter if still open.)" << std::endl;
            });

            std::string text;
            while (connected && std::getline(std::cin, text)) {
                if (text == "/quit") break;
                if (!text.empty() && !client.sendLine(text)) break;
            }
            client.finishSending();
            receiver.join();
        }
    }
    stopWinsock();
    return 0;
}