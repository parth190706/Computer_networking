#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <mutex>
#include <winsock2.h>
using namespace std;

vector<SOCKET> clients;
mutex m;

bool sendAll(SOCKET s, string message) {
    int total = 0;
    int length = message.length();

    while (total < length) {
        int bytes = send(s, message.c_str() + total, length - total, 0);

        if (bytes <= 0) {
            return false;
        }

        total += bytes;
    }

    return true;
}

void broadcast(string message) {
    lock_guard<mutex> lock(m);

    for (int i = 0; i < clients.size(); i++) {
        sendAll(clients[i], message);
    }
}

void removeClient(SOCKET client) {
    {
        lock_guard<mutex> lock(m);

        for (int i = 0; i < clients.size(); i++) {
            if (clients[i] == client) {
                clients.erase(clients.begin() + i);
                break;
            }
        }
    }

    closesocket(client);
    cout << "A client disconnected." << endl;
    broadcast("A client left the chat.\n");
}

void handleClient(SOCKET client) {
    char buffer[1024];
    string pending;

    while (true) {
        int bytes = recv(client, buffer, sizeof(buffer), 0);

        if (bytes <= 0) {
            break;
        }

        pending.append(buffer, bytes);

        size_t pos;

        while ((pos = pending.find('\n')) != string::npos) {
            string message = pending.substr(0, pos);
            pending.erase(0, pos + 1);

            if (message == "exit") {
                removeClient(client);
                return;
            }

            cout << "Client: " << message << endl;
            broadcast("Client: " + message + "\n");
        }
    }

    removeClient(client);
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        cout << "Bind failed." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 0;
    }

    if (listen(serverSocket, 5) == SOCKET_ERROR) {
        cout << "Listen failed." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 0;
    }

    cout << "TCP Chat Server Started..." << endl;
    cout << "Waiting for clients..." << endl;

    while (true) {
        SOCKET client = accept(serverSocket, NULL, NULL);

        if (client == INVALID_SOCKET) {
            continue;
        }

        {
            lock_guard<mutex> lock(m);
            clients.push_back(client);
        }

        cout << "A new client connected." << endl;
        broadcast("A new client joined the chat.\n");

        thread t(handleClient, client);
        t.detach();
    }

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}