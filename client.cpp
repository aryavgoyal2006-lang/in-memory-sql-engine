#include <iostream>
#include <string>
#include <cstring>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "Ws2_32.lib")

int main() {
    WSADATA wsaData;
    SOCKET ConnectSocket = INVALID_SOCKET;
    struct sockaddr_in clientService;
    char buffer[1024] = {0};

    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) return 1;

    std::cout << "🌐 Connecting to SQL Engine...\n";

    while(true) {
        std::string query;
        std::cout << "SQL> ";
        std::getline(std::cin, query);

        if (query == "exit") break;
        if (query.empty()) continue;

        // Reconnect for the command
        ConnectSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        clientService.sin_family = AF_INET;
        clientService.sin_addr.s_addr = inet_addr("127.0.0.1");
        clientService.sin_port = htons(8080);

        if (connect(ConnectSocket, (SOCKADDR*)&clientService, sizeof(clientService)) == SOCKET_ERROR) {
            std::cerr << "Could not connect to database server. Is it running?\n";
            break;
        }

        send(ConnectSocket, query.c_str(), (int)query.length(), 0);
        
        std::memset(buffer, 0, sizeof(buffer));
        int bytes_received = recv(ConnectSocket, buffer, 1024, 0);
        if (bytes_received > 0) {
            std::cout << buffer << std::endl;
        }
        closesocket(ConnectSocket);
    }

    WSACleanup();
    return 0;
}