# High-Performance In-Memory SQL Engine

A lightweight, network-accessible in-memory SQL database engine built from scratch using C++ and native Windows Sockets (`Winsock`). This project features a custom client-server architecture that parses basic SQL tokens, updates structures in memory, and features automated file persistence.

## 🚀 Features
* **In-Memory Architecture:** Utilizes optimized hash mappings (`std::unordered_map`) for ultra-low latency record storage and retrieval.
* **Custom SQL Parsing Shell:** Interprets commands natively (`CREATE TABLE`, `INSERT INTO`, `SELECT FROM`).
* **Automated Data Persistence:** Implements custom serialization routines to flush live RAM data to the drive (`SAVE;`) and automatically rebuild state on server initialization.
* **Network Protocol Layer:** Operates over TCP socket layers via native Windows network APIs.

## 🛠️ How to Compile and Run (Windows)

### 1. Start the Database Server
Open a Windows terminal and compile the backend engine:
```cmd
g++ -std=c++17 windows_db.cpp -o windows_db.exe -lws2_32
windows_db.exe
