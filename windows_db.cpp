#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>
#include <fstream>
#include <cstring>
#include <sstream>

// NATIVE WINDOWS NETWORKING LIBRARIES
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>

// Tell the compiler to link the Windows networking library file
#pragma comment(lib, "Ws2_32.lib")

// ==========================================================
// DATABASE ENGINE CORE
// ==========================================================
std::unordered_map<std::string, std::vector<std::string>> database;

std::vector<std::string> tokenize(const std::string &command)
{
    std::vector<std::string> tokens;
    std::stringstream ss(command);
    std::string token;
    while (ss >> token)
    {
        if (!token.empty() && token.back() == ';')
        {
            token.pop_back();
        }
        tokens.push_back(token);
    }
    return tokens;
}

std::string execute_sql(const std::string &raw_request)
{
    std::vector<std::string> tokens = tokenize(raw_request);
    if (tokens.empty())
        return "ERROR: Empty query\n";

    std::string action = tokens[0];

    if (action == "CREATE")
    {
        if (tokens.size() < 3 || tokens[1] != "TABLE")
        {
            return "ERROR: Syntax error. Try: CREATE TABLE table_name;\n";
        }
        std::string table_name = tokens[2];
        if (database.find(table_name) != database.end())
        {
            return "ERROR: Table '" + table_name + "' already exists\n";
        }
        database[table_name] = std::vector<std::string>();
        return "SUCCESS: Table '" + table_name + "' created.\n";
    }
    else if (action == "INSERT")
    {
        if (tokens.size() < 5 || tokens[1] != "INTO" || tokens[3] != "VALUES")
        {
            return "ERROR: Syntax error. Try: INSERT INTO table_name VALUES value;\n";
        }
        std::string table_name = tokens[2];
        std::string value = tokens[4];
        if (database.find(table_name) == database.end())
        {
            return "ERROR: Table '" + table_name + "' does not exist\n";
        }
        database[table_name].push_back(value);
        return "SUCCESS: 1 row inserted.\n";
    }
    else if (action == "SELECT")
    {
        if (tokens.size() < 3 || tokens[1] != "FROM")
        {
            return "ERROR: Syntax error. Try: SELECT FROM table_name;\n";
        }
        std::string table_name = tokens[2];
        if (database.find(table_name) == database.end())
        {
            return "ERROR: Table '" + table_name + "' does not exist\n";
        }
        std::vector<std::string> &rows = database[table_name];
        if (rows.empty())
            return "(empty set)\n";

        std::string response = "--- " + table_name + " ---\n";
        for (const auto &row : rows)
        {
            response += "| " + row + " |\n";
        }
        response += "----------------\n";
        return response;
    }
    // 4. SAVE;
    else if (action == "SAVE")
    {
        std::ofstream file("database_dump.txt");
        if (!file.is_open())
        {
            return "ERROR: Could not write backup file to disk.\n";
        }

        // Write data in format: table_name row_value
        for (const auto &pair : database)
        {
            std::string table_name = pair.first;
            for (const auto &row : pair.second)
            {
                file << table_name << " " << row << "\n";
            }
        }
        file.close();
        return "SUCCESS: Database state flushed and persisted to disk.\n";
    }
    return "ERROR: Unknown command '" + action + "'\n";
}

// ==========================================================
// WINDOWS MAIN NETWORK LAYER
// ==========================================================
int main()
{
    WSADATA wsaData;
    SOCKET ListenSocket = INVALID_SOCKET;
    SOCKET ClientSocket = INVALID_SOCKET;
    struct sockaddr_in address;
    char buffer[1024] = {0};

    // Initialize Winsock (Required on Windows before using networks)
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        std::cerr << "Winsock initialization failed\n";
        return 1;
    }

    // Create Socket
    ListenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (ListenSocket == INVALID_SOCKET)
    {
        std::cerr << "Socket creation failed: " << WSAGetLastError() << "\n";
        WSACleanup();
        return 1;
    }

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(8080); // Run on port 8080

    // Bind Socket
    if (bind(ListenSocket, (struct sockaddr *)&address, sizeof(address)) == SOCKET_ERROR)
    {
        std::cerr << "Bind failed: " << WSAGetLastError() << "\n";
        closesocket(ListenSocket);
        WSACleanup();
        return 1;
    }

    // Listen
    if (listen(ListenSocket, SOMAXCONN) == SOCKET_ERROR)
    {
        std::cerr << "Listen failed: " << WSAGetLastError() << "\n";
        closesocket(ListenSocket);
        WSACleanup();
        return 1;
    }

    std::cout << "🚀 Windows Native In-Memory SQL Engine running on port 8080...\n";

    while (true)
    {
        ClientSocket = accept(ListenSocket, NULL, NULL);
        if (ClientSocket == INVALID_SOCKET)
        {
            std::cerr << "Accept failed\n";
            continue;
        }

        std::cout << "🔌 A client has connected!\n";

        // Load existing data from disk on startup
        std::ifstream file("database_dump.txt");
        if (file.is_open())
        {
            std::string t_name, r_value;
            int loaded_rows = 0;
            while (file >> t_name >> r_value)
            {
                database[t_name].push_back(r_value);
                loaded_rows++;
            }
            file.close();
            std::cout << "📂 Loaded " << loaded_rows << " records from database_dump.txt automatically!\n";
        }

        while (true)
        {
            std::memset(buffer, 0, sizeof(buffer));
            int bytes_read = recv(ClientSocket, buffer, 1024, 0);

            if (bytes_read <= 0)
            {
                std::cout << "❌ Client disconnected.\n";
                closesocket(ClientSocket);
                break;
            }

            std::string raw_request(buffer);
            while (!raw_request.empty() && (raw_request.back() == '\n' || raw_request.back() == '\r'))
            {
                raw_request.pop_back();
            }

            std::string response = execute_sql(raw_request);
            send(ClientSocket, response.c_str(), (int)response.length(), 0);
        }
    }

    closesocket(ListenSocket);
    WSACleanup();
    return 0;
}